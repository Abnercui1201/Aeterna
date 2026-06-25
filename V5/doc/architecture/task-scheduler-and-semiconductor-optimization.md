# Aeterna V5 — 任务调度引擎与半导体极速优化

> 本文是全景架构的核心补充：**可配置任务扫描周期+优先级系统** + **超高速半导体设备专项优化**。
> 所有实时性设计以此文档为准。

---

## 第一章：任务调度引擎（Task Scheduler）

### 1.1 设计目标

```
倍福 TwinCAT 的任务调度能力（V5 对标）：
  - 每个任务可独立配置周期（50μs ~ 1s）
  - 每个任务可独立配置优先级（0~99）
  - 每个任务可绑定到指定 CPU 核
  - 任务间可通过符号共享数据

V5 目标：
  - TaskConfig JSON 配置每个任务的周期/优先级/核心亲和
  - 扫描周期从 50μs（高速）到 1s（低速）全覆盖
  - 优先级严格分层，高优先级抢占低优先级
  - IOMap 共享内存作为任务间数据通道
```

### 1.2 任务模型

```cpp
/// 任务优先级（数值越大优先级越高）
enum class TaskPriority : int {
    Idle       = 0,    // 空闲（日志/统计）
    Background = 10,   // 后台（配置监控/网络）
    Low        = 20,   // 低（UI渲染 60Hz）
    Normal     = 40,   // 中（视觉处理/配方）
    High       = 60,   // 高（逻辑扫描/流程执行）
    RealTime   = 80,   // 实时（运动规划）
    HardRT     = 95,   // 硬实时（EtherCAT主站/扫描引擎核心）
    Emergency  = 99,   // 紧急（急停/看门狗/安全）
};

/// 单个任务配置
struct TaskConfig {
    QString name;                    // "MotionPlanner"
    QString description;             // "运动轨迹规划"
    int period_us;                   // 周期（微秒），50μs~1000000μs
    TaskPriority priority;           // 优先级
    int coreAffinity;                // 绑定CPU核（-1=不绑定）
    bool enabled;                    // 是否启用
    int watchdog_ms;                 // 看门狗超时（0=不检查）
    QString ioMapAccess;             // IOMap访问模式："read"/"write"/"readwrite"
};

/// 任务统计（运行时收集）
struct TaskStats {
    int64_t totalExecutions = 0;     // 总执行次数
    double lastExecTime_us = 0;      // 最近一次执行耗时
    double avgExecTime_us = 0;       // 平均耗时（滑动窗口）
    double maxExecTime_us = 0;       // 最大耗时
    double minExecTime_us = 1e9;     // 最小耗时
    int overrunCount = 0;            // 超时次数（执行时间 > 周期）
    double jitter_us = 0;            // 抖动（实际周期与目标周期的偏差）
};

/// 任务接口（所有周期性任务实现此接口）
class ITask {
public:
    virtual ~ITask() = default;
    virtual const TaskConfig& config() const = 0;
    virtual TaskStats stats() const = 0;
    virtual void execute(int64_t tickCount) = 0;  // 每个周期调用
    virtual void onOverrun(double execTime_us) {}  // 超时回调
};
```

### 1.3 标准任务清单

| 任务名 | 周期 | 优先级 | 核心 | IOMap | 说明 |
|--------|------|--------|------|-------|------|
| **EtherCatMaster** | 125μs | HardRT(95) | 核0 | RW | EtherCAT 周期帧收发 |
| **MotionPlanner** | 250μs | RealTime(80) | 核1 | RW | S曲线插补+前馈补偿 |
| **ScanEngine** | 1ms | High(60) | 核2 | RW | 工站扫描循环（Input→Logic→Output） |
| **ScopeSampler** | 1ms | High(55) | 核2 | R | 示波器采样（嵌入ScanEngine） |
| **FlowExecutor** | 1ms | High(58) | 核2 | RW | 流程图节点推进 |
| **StateMachine** | 1ms | High(59) | 核2 | RW | PackML状态机推进 |
| **AlarmChecker** | 1ms | High(57) | 核2 | R | 报警条件检测 |
| **VisionProcessor** | 5ms | Normal(40) | 核3 | R | 图像处理+结果输出 |
| **ConfigWatcher** | 100ms | Background(10) | 核-1 | - | JSON配置文件热监控 |
| **StateSnapshot** | 10s | Idle(5) | 核-1 | R | 状态持久化快照 |
| **UiRenderer** | 16ms | Low(20) | 核-1 | R | Qt UI 刷新 60Hz |
| **Logger** | 100ms | Idle(0) | 核-1 | R | 日志落盘 |
| **NetworkCom** | 50ms | Background(15) | 核-1 | R | OPC UA/MQTT/HTTP |
| **Watchdog** | 10ms | Emergency(99) | 核0 | R | 全局看门狗（急停检测） |

### 1.4 调度引擎实现

```
TaskScheduler 调度逻辑：

  1. 启动时按 coreAffinity 分组任务
  2. 每个核创建一个专用线程
  3. 线程内按 priority 排序（高优先级先执行）
  4. 使用高精度定时器（Windows: timeBeginPeriod(1) + QueryPerformanceCounter）

  核0 线程（最高优先级核）：
    循环 {
      当前时间 = QueryPerformanceCounter()
      
      for each task in 核0任务列表（按priority降序）:
        if (当前时间 - task.lastRun >= task.period) {
          task.execute(tickCount)
          task.lastRun = 当前时间
          task.stats.update(执行耗时)
          if (执行耗时 > task.period) {
            task.onOverrun(执行耗时)  // 超时告警
          }
        }
      
      // 如果还有空闲时间，让出CPU给低优先级核
      剩余时间 = 下一个任务到期时间 - 当前时间
      if (剩余时间 > 100μs) {
        Sleep(剩余时间 - 50μs)  // 预留50μs安全余量
      }
    }

  核1 线程（运动规划核）：
    同上，但只运行 MotionPlanner

  核2 线程（逻辑核）：
    同上，运行 ScanEngine + FlowExecutor + StateMachine + AlarmChecker + ScopeSampler

  核-1（不绑核的线程池）：
    UiRenderer / Logger / NetworkCom / ConfigWatcher / StateSnapshot
    使用普通 QThread + QTimer
```

### 1.5 任务配置文件

```json
{
  "tasks": [
    {
      "name": "EtherCatMaster",
      "description": "EtherCAT周期帧收发",
      "period_us": 125,
      "priority": 95,
      "coreAffinity": 0,
      "enabled": true,
      "watchdog_ms": 1,
      "ioMapAccess": "readwrite"
    },
    {
      "name": "MotionPlanner",
      "description": "运动轨迹规划（S曲线+多轴插补）",
      "period_us": 250,
      "priority": 80,
      "coreAffinity": 1,
      "enabled": true,
      "watchdog_ms": 1,
      "ioMapAccess": "readwrite"
    },
    {
      "name": "ScanEngine",
      "description": "工站扫描循环",
      "period_us": 1000,
      "priority": 60,
      "coreAffinity": 2,
      "enabled": true,
      "watchdog_ms": 5,
      "ioMapAccess": "readwrite"
    },
    {
      "name": "FlowExecutor",
      "description": "流程图执行",
      "period_us": 1000,
      "priority": 58,
      "coreAffinity": 2,
      "enabled": true,
      "watchdog_ms": 5,
      "ioMapAccess": "readwrite",
      "dependsOn": "ScanEngine"
    },
    {
      "name": "VisionProcessor",
      "description": "视觉图像处理",
      "period_us": 5000,
      "priority": 40,
      "coreAffinity": 3,
      "enabled": true,
      "watchdog_ms": 20,
      "ioMapAccess": "read"
    },
    {
      "name": "UiRenderer",
      "description": "Qt UI刷新",
      "period_us": 16000,
      "priority": 20,
      "coreAffinity": -1,
      "enabled": true,
      "watchdog_ms": 100,
      "ioMapAccess": "read"
    }
  ],

  "defaults": {
    "timeBeginPeriod": 1,
    "highPrecisionTimer": true,
    "cpuGovernance": "performance"
  }
}
```

---

## 第二章：超高速半导体设备专项优化

### 2.1 半导体设备性能要求

```
典型半导体设备的极速要求：

┌────────────────┬───────────────┬───────────────────────────────┐
│ 设备类型       │ 吞吐量目标    │ 关键动作时间预算               │
├────────────────┼───────────────┼───────────────────────────────┤
│ 固晶机(Die     │ 12K~20K UPH  │ 单次贴装 < 180ms              │
│ Bonder)        │ (每小时片数)  │ 取料 < 40ms                   │
│                │               │ 对位 < 30ms                   │
│                │               │ 贴装 < 50ms                   │
│                │               │ 检测 < 30ms                   │
├────────────────┼───────────────┼───────────────────────────────┤
│ SMT贴片机      │ 50K~100K CPH │ 单次贴片 < 36ms               │
├────────────────┼───────────────┼───────────────────────────────┤
│ 引线键合       │ 30~60 wires/s│ 单线 < 20ms                   │
│ (Wire Bonder)  │               │                               │
├────────────────┼───────────────┼───────────────────────────────┤
│ 高速分选机     │ 12K~20K UPH  │ 取放周期 < 180ms              │
├────────────────┼───────────────┼───────────────────────────────┤
│ 晶圆探针测试   │ 15K~30K dots │ 接触 < 30ms                   │
│ (Prober)       │ /h           │                               │
└────────────────┴───────────────┴───────────────────────────────┘

固晶机 20K UPH 分解：
  3600s / 20000 = 0.18s = 180ms/颗
  这180ms内必须完成：
    XY定位 → Z下降 → 取料 → Z上升 → XY移动 → 视觉对位 → XY补偿 → Z下降 → 柔性着地 → Z上升
    = 约10个运动段 + 3~4个IO操作 + 1~2次视觉处理
    每个运动段平均只有 10~15ms 的预算！
```

### 2.2 优化清单（14项关键优化）

#### 优化1：运动指令预队列（Motion FIFO）

```
问题：
  传统模式每个运动段：发送→等待到位→发送下一个
  PC 检查到位状态的延迟（~1ms）白白浪费在200次/秒场景中

解决：
  预先计算整条运动轨迹，一次性批量下发到控制卡/驱动器 FIFO
  硬件连续执行，PC 不需要每次介入

  class MotionPlanner : public ITask {
      void execute(int64_t tick) override {
          // 检查 FIFO 是否需要补充
          for (auto& axis : m_axes) {
              if (axis.fifoRemaining() < m_fifoThreshold) {
                  // 预计算下 N 个运动点并补充到 FIFO
                  auto nextPoints = planNextSegment(axis);
                  axis.submitMoveQueue(nextPoints);
              }
          }
      }
  };

收益：
  运动段间延迟从 ~1ms 降到 ~0ms（硬件连续执行）
  10个运动段节省：9 × 1ms = 9ms（占180ms的5%）
```

#### 优化2：运动与IO并行（Pipeline）

```
问题：
  传统模式：运动到位 → 检查到位 → 开真空 → 等真空稳定 → 下一段运动
  串行等待浪费时间

解决：
  多工站流水线并行：

  时间轴 ──────────────────────────────────────────→
  
  工站1(取料)：  [运动到取料位][下降][取料][上升][运动到对位]
  工站2(对位)：               [等待]  [拍照][计算偏移]
  工站3(贴装)：                           [运动到贴装位][下降][着地][上升]
  
  三个工站并行执行，而不是串行！
  
  ScanEngine 每个周期同时推进所有工站：
    void onExecuteScan() {
        for (auto& station : m_stations) {
            station.advance();  // 各自独立推进状态机
        }
    }

收益：
  理论吞吐量提升 = min(工站数 × 最慢工站时间) / 总串行时间
```

#### 优化3：硬件触发器（零延迟IO）

```
问题：
  运动到位后需要触发IO（如：到位→拍照/到位→开胶阀）
  传统：PC检测到位 → 发IO命令 → DLL调用 → 实际输出
  延迟：~1-2ms（扫描周期+DLL调用）

解决：
  利用控制卡/驱动器的硬件触发器功能

  正运动 API：
    ZAux_Direct_MoveOp(handle, axis, ionum, value)
    // 运动到位时自动触发指定IO输出，纳秒级精度

  V5 抽象：
    axis.bindOutputOnArrive(doBank, doBit, value);
    // 底层：如果驱动支持硬件触发器 → 注册到硬件
    //       如果不支持 → 软件模拟（ScanEngine检查到位后输出）

收益：
  触发延迟从 ~1ms 降到 < 1μs（1000倍提升）
```

#### 优化4：PSO 位置同步输出

```
问题：
  点胶/激光加工需要沿运动轨迹等间距触发输出
  传统：PC定时触发 → 速度变化导致间距不均匀

解决：
  PSO (Position Synchronized Output)
  硬件基于编码器位置精确触发，等间距，不受速度波动影响

  正运动 PCIE464M 支持：
    - 1D PSO：沿直线轨迹等间距触发
    - 2D PSO：沿平面轨迹触发
    - 3D PSO：沿空间轨迹触发

  V5 抽象：
    class PsoChannel {
        void configure(AxisRef axis, double interval_mm);
        void enable();  // 硬件开始按位置触发
        void disable();
    };

收益：
  触发精度从 ~1mm 提升到 ~1μm（1000倍）
```

#### 优化5：柔性着地极速模式（SoftLand Turbo）

```
问题：
  传统柔性着地：微步进 → 检测力 → 判断接触
  每步 ~1ms × 多步 = ~10-20ms

解决：
  分两阶段极速着地：

  阶段1：快速接近（2ms）
    以 100mm/s 快速移动到表面上方 0.1mm
    → 纯运动，无需检测

  阶段2：高速力检测着陆（1ms）
    以 5mm/s 微速下降
    同时以 10kHz 采样力传感器（ADC）
    连续检测 10 个采样点（1ms内）
    检测到力突变 → 立即停止
    
  总时间：~3ms（传统 ~15ms）

  实现：
    ScanEngine 1ms周期 → 采1次力 → 可能错过接触
    专用 ForceSenseTask 100μs周期 → 采10次/ms → 精确检测
    
    {
      "name": "ForceSenseTask",
      "period_us": 100,
      "priority": 90,
      "coreAffinity": 1,
      "ioMapAccess": "read"
    }
```

#### 优化6：视觉飞拍（Vision on the Fly）

```
问题：
  传统：运动到位 → 停止 → 等稳定 → 拍照 → 处理 → 下一段运动
  停止+稳定+加速时间浪费 ~10-20ms

解决：
  运动过程中触发拍照（不停！）

  硬件配合：
    1. 运动到预定位置时，PSO 触发相机曝光（硬件级精度）
    2. 相机在运动中曝光（短曝光时间，如 100μs）
    3. 图像传输与运动并行
    4. 运动继续到下一个位置（不停顿）
    5. 视觉处理器在后台处理图像

  时序：
    运动 ──────────────────────────────→
         ↑ 拍照1    ↑ 拍照2    ↑ 拍照3
         (PSO触发)  (PSO触发)  (PSO触发)
    
    视觉处理：  [处理1][处理2][处理3]（并行于运动）

  V5 配置：
    {
      "name": "VisionOnTheFly",
      "trigger": "PSO",
      "axis": "CameraAxis",
      "positions": [10.0, 50.0, 90.0],
      "exposure_us": 100,
      "processingMode": "async"
    }

收益：
  节省每点 ~15ms（停止+稳定+加速）
  晶圆检测1000点 = 节省15秒/片
```

#### 优化7：IOMap cache 预取

```
问题：
  IOMap 虽然是连续内存，但CPU可能未预取到cache
  首次访问时 cache miss → ~100ns 延迟/字段

解决：
  每个扫描周期开始时，主动预取 IOMap 到 cache

  void ScanEngine::execute(int64_t tick) {
      // 预取 IOMap InputArea 到 L1 cache
      prefetchToCache(m_ioMap->inputArea, m_ioMap->inputAreaSize);
      
      // 然后正常读取（全部命中 cache）
      for (auto& station : m_stations) {
          station.advance();
      }
  }

  // 预取实现（x86）
  inline void prefetchToCache(const void* addr, size_t size) {
      const char* p = static_cast<const char*>(addr);
      for (size_t i = 0; i < size; i += 64) {  // 64 = cache line size
          _mm_prefetch(p + i, _MM_HINT_T0);    // 预取到所有级别cache
      }
  }

收益：
  消除首次访问的 cache miss 延迟
  32轴 × 64字节 = 2KB IOMap → 32个cache line
  节省：32 × 100ns = 3.2μs/周期
```

#### 优化8：内存池预分配

```
问题：
  运行时的 new/malloc 会导致：
    - 堆碎片化
    - 分配延迟不确定（~1-10μs）
    - 可能触发系统页错误（~1ms+）

解决：
  所有运行时数据结构在启动时预分配

  class MemoryPool {
  public:
      // 启动时预分配
      void initialize(size_t totalSize) {
          m_pool = aligned_alloc(64, totalSize);  // 64字节对齐
          m_current = m_pool;
          m_end = m_pool + totalSize;
      }
      
      // 运行时分配（O(1)，无锁，无系统调用）
      void* alloc(size_t size) {
          size = alignUp(size, 64);  // 对齐到cache line
          void* ptr = m_current;
          m_current += size;
          assert(m_current < m_end);
          return ptr;
      }
  };

  // 运行期间不再 alloc，只在预分配的内存上操作
  → 所有数据结构在启动时创建，运行时零分配

收益：
  消除运行时内存分配延迟
  消除堆碎片化导致的性能衰减
```

#### 优化9：批量DLL调用优化

```
问题：
  雷赛/汇川 DLL 每次 dmc_get_position() 调用约 1-5μs
  8轴 × 2字段 × 1kHz = 16000次调用/秒 → 16-80ms/秒 → 1.6-8% CPU

解决：
  方案A：IOMap 批量交换（已在架构中）
    每周期 exchangeInput() 一次性读取所有轴
    → 固定 8-16 次 DLL 调用/周期（不随操作数增长）

  方案B：如果厂商支持批量API（正运动/固高）
    1次调用读取所有轴状态
    
  方案C：内存映射直接读取
    如果控制卡支持内存映射寄存器（如 PCIe BAR）
    直接读虚拟地址，零DLL调用
    
    // 汇川 IMC 如果暴露了寄存器映射地址
    volatile double* axisPosReg = (volatile double*)m_mappedMemory;
    ioMap->axisInput[0].actualPos = axisPosReg[0];  // 直接内存读，~1ns

收益：
  从16000次/秒降到 0~16次/秒
```

#### 优化10：多工站并行流水线

```
问题：
  多工站设备（如4工位固晶机）如果串行执行，吞吐量受限

解决：
  每个工站独立状态机，ScanEngine 每周期并行推进所有工站

  4工位固晶机并行时序：

  时间 ──────────────────────────────────────────→
  
  工位1: [取料][对位][贴装]  [取料][对位][贴装]  ...
  工位2:    [取料][对位][贴装]  [取料][对位][贴装]...
  工位3:       [取料][对位][贴装]  [取料][对位]...
  工位4:          [取料][对位][贴装]  [取料][对位]...
  
  每180ms出4颗产品 → 等效45ms/颗 → 80K UPH!

  V5 实现：
    ScanEngine.onExecuteScan() {
        for (auto& station : m_stations) {
            station.advance();  // 并行推进，互不阻塞
        }
    }
    
    工站间通过 IOMap 的 DO/DI 通信（如：工位1完成→置DO→工位2读DI开始）
```

#### 优化11：运动轨迹预计算

```
问题：
  每次运动的加减速曲线在运行时计算，消耗CPU

解决：
  在 MotionPlanner 核预计算整条轨迹的离散点

  class MotionPlanner {
      void execute(int64_t tick) {
          // 检查 FlowExecutor 是否请求了新运动
          auto* cmd = m_commandQueue.peek();
          if (cmd) {
              // 预计算整条 S 曲线轨迹
              auto trajectory = computeSCurve(
                  cmd->startPos, cmd->endPos,
                  cmd->maxVel, cmd->maxAcc, cmd->maxJerk
              );
              // 输出离散点到 IOMap（供 Driver 在每个 EtherCAT 周期读取）
              writeTrajectoryToIOMap(trajectory);
              m_commandQueue.pop();
          }
      }
  };

收益：
  运行时只做"查表输出"，计算成本前置
```

#### 优化12：零拷贝视觉数据通道

```
问题：
  视觉图像数据量大（4K相机 = 3840×2160×3 = 25MB/帧）
  如果从相机SDK拷贝到处理函数再拷贝到结果，浪费~5-10ms

解决：
  共享内存零拷贝

  // 相机驱动直接写入预分配的共享内存
  class CameraDriver {
      void capture(uint8_t* sharedBuffer) {
          sdk_capture_direct(sharedBuffer);  // 直接写入，无中间拷贝
      }
  };
  
  // 视觉处理器直接从共享内存读取
  class VisionProcessor {
      void execute(int64_t tick) {
          auto* img = m_sharedImageBuffer;  // 零拷贝
          auto result = processImage(img);
          m_ioMap->visionResult = result;
      }
  };
```

#### 优化13：急停极速响应

```
问题：
  急停信号如果通过 ScanEngine 1ms周期检测，最坏延迟1ms

解决：
  独立的 Watchdog 任务，10ms周期但 Emergency 优先级（99）

  class WatchdogTask : public ITask {
      void execute(int64_t tick) {
          // 检查急停 DI
          if (m_ioMap->readDI(ESTOP_BANK, ESTOP_BIT)) {
              // 立即执行急停（不等其他任务）
              emergencyStop();
              return;
          }
          
          // 检查各任务超时
          for (auto& task : m_allTasks) {
              if (task.stats().overrunCount > MAX_OVERRUNS) {
                  emergencyStop();
              }
          }
      }
      
      void emergencyStop() {
          // 1. 立即写入 IOMap 急停命令
          m_ioMap->globalCommand = CMD_EMERGENCY_STOP;
          // 2. 所有轴立即停止（硬件级）
          for (int i = 0; i < axisCount; i++) {
              m_ioMap->axisOutput[i].controlWord |= CMD_STOP_IMMEDIATE;
          }
          // 3. 通知所有核（IPI中断）
          notifyAllCores(CORE_EVENT_EMERGENCY);
      }
  };
```

#### 优化14：CPU 性能模式锁定

```
问题：
  Windows 默认 CPU 频率调节策略可能导致降频
  降频时扫描周期可能超时

解决：
  启动时锁定 CPU 为最高性能模式

  // Windows 注册表或 powercfg
  // powercfg /setactive 8c5e7fda-e8bf-4a96-9a85-a6e23a8c635c (高性能)
  // powercfg /setactive e9a42b02-d5df-448d-aa00-03f14749eb61 (极致性能)

  V5 启动时自动设置：
    void SystemInitializer::lockCpuPerformance() {
        system("powercfg /setactive e9a42b02-d5df-448d-aa00-03f14749eb61");
        // 设置 timeBeginPeriod(1) 获得最高时钟精度
        timeBeginPeriod(1);
    }
```

---

## 第三章：时间预算分析

### 3.1 固晶机 20K UPH 时间预算

```
目标：180ms/颗（3600s / 20000）

┌──────────────────────────────────────────────────────────┐
│ 动作              │ 传统(ms) │ V5优化(ms) │ 节省(ms)    │
├───────────────────┼──────────┼────────────┼─────────────┤
│ XY运动到取料位    │ 15       │ 12         │ 3（预队列） │
│ Z下降到取料高度   │ 20       │ 15         │ 5（S曲线）  │
│ 取料(真空+等待)   │ 15       │ 8          │ 7（触发器） │
│ Z上升             │ 15       │ 10         │ 5（S曲线）  │
│ XY运动到对位      │ 20       │ 12         │ 8（预队列） │
│ 视觉对位(飞拍)    │ 25       │ 5          │ 20（飞拍）  │
│ XY运动到贴装位    │ 20       │ 12         │ 8（预队列） │
│ Z下降(柔性着地)   │ 30       │ 8          │ 22（Turbo）│
│ 贴装(关真空)      │ 10       │ 3          │ 7（触发器） │
│ Z上升             │ 10       │ 5          │ 5（S曲线）  │
├───────────────────┼──────────┼────────────┼─────────────┤
│ 总计              │ 180      │ 90         │ 90          │
└──────────────────────────────────────────────────────────┘

V5 优化后：90ms/颗 → 40K UPH（理论值）
考虑机械限制实际可达：25K~30K UPH
```

### 3.2 扫描周期内时间预算（1ms = 1000μs）

```
1ms 扫描周期内的时间分配：

┌─────────────────────────────────────────────┐
│ Phase 1: Input Exchange        ~30μs       │
│   8轴位置+状态: 16次DLL调用 × ~2μs = 32μs  │
│   (正运动批量API: 1次调用 × ~5μs = 5μs)    │
├─────────────────────────────────────────────┤
│ Phase 2: Scope Sampling         ~5μs       │
│   8通道读IOMap × ~0.6ns = 5μs              │
├─────────────────────────────────────────────┤
│ Phase 3: Logic Scan            ~200μs      │
│   4工站 × 状态机推进 ≈ 50μs/工站           │
│   FlowExecutor节点推进 ≈ 20μs              │
│   报警检测 ≈ 10μs                          │
│   IOMap cache预取 ≈ 3μs                    │
├─────────────────────────────────────────────┤
│ Phase 4: Output Exchange       ~20μs       │
│   脏标记检查+写入                            │
├─────────────────────────────────────────────┤
│ 空闲余量                       ~745μs      │
│   → 可用于更多工站或更短周期                 │
└─────────────────────────────────────────────┘
  总计：~255μs / 1000μs = 25.5% 负载
  余量充裕，可支持缩短到 500μs 周期（2kHz）
```

---

## 第四章：V5 极速优化优先级

| 优先级 | 优化项 | 预期收益 | 实现难度 | 依赖 |
|--------|--------|---------|---------|------|
| **P0** | IOMap批量交换 | DLL调用减少90% | 中 | IOMap框架 |
| **P0** | 内存池预分配 | 零运行时分配 | 低 | 无 |
| **P0** | CPU性能锁定 | 消除降频抖动 | 低 | 无 |
| **P0** | 多工站并行流水线 | 吞吐量×N | 中 | ScanEngine |
| **P1** | 运动指令预队列 | 段间延迟→0 | 高 | 厂商支持FIFO |
| **P1** | 硬件触发器 | IO延迟→0 | 中 | 厂商支持(正运动支持) |
| **P1** | IOMap cache预取 | 消除cache miss | 低 | 无 |
| **P1** | S曲线运动规划 | 加减速时间-25% | 高 | MotionPlanner核 |
| **P2** | 视觉飞拍 | 每点-15ms | 高 | PSO+相机SDK |
| **P2** | 柔性着地Turbo | 着地-12ms | 中 | 高速ADC采样 |
| **P2** | 零拷贝视觉 | 图像传输-5ms | 中 | 共享内存 |
| **P2** | PSO位置同步输出 | 点胶精度×1000 | 高 | 厂商支持PSO |
| **P3** | 运动轨迹预计算 | 运行时计算→0 | 中 | MotionPlanner核 |
| **P3** | 批量DLL/内存映射 | DLL调用→0 | 高 | 厂商支持 |

---

## 第五章：完整任务调度配置模板

```json
{
  "scheduler": {
    "timeBeginPeriod": 1,
    "cpuPerformance": "ultimate",
    "coreCount": 4,
    "memoryPoolSizeMB": 64
  },

  "tasks": [
    {
      "name": "Watchdog",
      "description": "全局看门狗+急停检测",
      "period_us": 10000,
      "priority": 99,
      "coreAffinity": 0,
      "watchdog_ms": 0
    },
    {
      "name": "EtherCatMaster",
      "description": "EtherCAT周期帧收发",
      "period_us": 125,
      "priority": 95,
      "coreAffinity": 0,
      "watchdog_ms": 1
    },
    {
      "name": "MotionPlanner",
      "description": "S曲线轨迹规划+多轴插补",
      "period_us": 250,
      "priority": 80,
      "coreAffinity": 1,
      "watchdog_ms": 1
    },
    {
      "name": "ForceSenseTask",
      "description": "高速力传感器采样(柔性着地用)",
      "period_us": 100,
      "priority": 90,
      "coreAffinity": 1,
      "watchdog_ms": 0,
      "enabled": false
    },
    {
      "name": "ScanEngine",
      "description": "工站扫描循环(Input→Logic→Output)",
      "period_us": 1000,
      "priority": 60,
      "coreAffinity": 2,
      "watchdog_ms": 5
    },
    {
      "name": "FlowExecutor",
      "description": "流程图节点推进",
      "period_us": 1000,
      "priority": 58,
      "coreAffinity": 2,
      "watchdog_ms": 5,
      "dependsOn": "ScanEngine"
    },
    {
      "name": "StateMachine",
      "description": "PackML状态机推进",
      "period_us": 1000,
      "priority": 59,
      "coreAffinity": 2,
      "watchdog_ms": 5,
      "dependsOn": "ScanEngine"
    },
    {
      "name": "AlarmChecker",
      "description": "报警条件检测",
      "period_us": 1000,
      "priority": 57,
      "coreAffinity": 2,
      "watchdog_ms": 5
    },
    {
      "name": "ScopeSampler",
      "description": "示波器多通道采样",
      "period_us": 1000,
      "priority": 55,
      "coreAffinity": 2,
      "watchdog_ms": 2
    },
    {
      "name": "VisionProcessor",
      "description": "图像处理+结果判定",
      "period_us": 5000,
      "priority": 40,
      "coreAffinity": 3,
      "watchdog_ms": 20
    },
    {
      "name": "UiRenderer",
      "description": "Qt主线程60Hz刷新",
      "period_us": 16000,
      "priority": 20,
      "coreAffinity": -1,
      "watchdog_ms": 100
    },
    {
      "name": "NetworkCom",
      "description": "OPC UA/MQTT通信",
      "period_us": 50000,
      "priority": 15,
      "coreAffinity": -1,
      "watchdog_ms": 200
    },
    {
      "name": "ConfigWatcher",
      "description": "JSON配置文件热监控",
      "period_us": 100000,
      "priority": 10,
      "coreAffinity": -1,
      "watchdog_ms": 0
    },
    {
      "name": "StateSnapshot",
      "description": "状态持久化快照",
      "period_us": 10000000,
      "priority": 5,
      "coreAffinity": -1,
      "watchdog_ms": 0
    },
    {
      "name": "Logger",
      "description": "日志异步落盘",
      "period_us": 100000,
      "priority": 0,
      "coreAffinity": -1,
      "watchdog_ms": 0
    }
  ]
}
```

---

## 第六章：TaskScheduler 类设计

```cpp
/// 任务调度引擎
class TaskScheduler : public QObject {
    Q_OBJECT
public:
    static TaskScheduler& instance();

    // 初始化（从JSON加载任务配置）
    bool initialize(const QString& configFile);
    
    // 注册任务
    void registerTask(ITask* task);
    void unregisterTask(const QString& name);
    
    // 生命周期
    bool startAll();
    void stopAll();
    bool isRunning() const;

    // 查询
    ITask* task(const QString& name) const;
    QList<ITask*> tasks() const;
    QList<ITask*> tasksOnCore(int core) const;
    TaskStats stats(const QString& taskName) const;

signals:
    void taskOverrun(const QString& taskName, double execTime_us);
    void taskCrashed(const QString& taskName, const QString& error);

private:
    TaskScheduler();
    ~TaskScheduler();

    // 每个CPU核一个专用线程
    struct CoreThread {
        int coreId;
        QThread* thread;
        QList<ITask*> tasks;       // 按priority降序排列
        std::atomic<bool> running;
    };
    
    QMap<int, CoreThread*> m_coreThreads;
    QList<ITask*> m_allTasks;
    std::atomic<bool> m_running{false};

    void runCore(CoreThread* core);
    void executeTask(ITask* task, int64_t tick);
};

// 核心运行循环（每个CPU核的线程）
void TaskScheduler::runCore(CoreThread* core) {
    // 设置CPU亲和性（绑定到指定核）
    setThreadAffinity(core->coreId);
    
    // 设置优先级（提升线程优先级）
    setThreadPriority(ThreadPriority::TimeCritical);
    
    int64_t tick = 0;
    auto nextWake = SteadyClock::now();
    
    while (core->running) {
        auto now = SteadyClock::now();
        bool anyExecuted = false;
        
        for (auto* task : core->tasks) {
            if (!task->config().enabled) continue;
            
            auto elapsed = duration_cast<microseconds>(now - task->lastRunTime);
            if (elapsed >= microseconds(task->config().period_us)) {
                executeTask(task, tick);
                task->lastRunTime = now;
                anyExecuted = true;
            }
        }
        
        tick++;
        
        // 精确等待到下一个最近的到期时间
        if (!anyExecuted || allTasksFarFromDeadline(core)) {
            auto nextDeadline = findNextDeadline(core);
            auto waitUs = duration_cast<microseconds>(nextDeadline - now);
            if (waitUs > 100) {
                preciseSleep(waitUs - 50);  // 预留50μs安全余量
            }
        }
    }
}
```

---

## 第七章：性能监控面板

```
┌─ 任务调度监控面板 ────────────────────────────────────────────────┐
│                                                                  │
│  CPU 核心负载                                                     │
│  核0: ████████░░  82%  (EtherCAT + Watchdog)                    │
│  核1: ██████░░░░  61%  (MotionPlanner + ForceSense)             │
│  核2: ███░░░░░░░  28%  (ScanEngine + Flow + Alarm + Scope)     │
│  核3: █░░░░░░░░░   8%  (VisionProcessor)                        │
│                                                                  │
│  任务详情                                                         │
│  ┌──────────────┬──────┬─────┬───────┬───────┬───────┬───────┐ │
│  │ 任务名       │ 周期 │ 核  │ 优先级│ 平均μs│ 最大μs│ 超时次│ │
│  ├──────────────┼──────┼─────┼───────┼───────┼───────┼───────┤ │
│  │ EtherCat     │ 125  │  0  │  95   │  18   │  32   │   0   │ │
│  │ MotionPlan   │ 250  │  1  │  80   │  45   │  120  │   0   │ │
│  │ ScanEngine   │ 1000 │  2  │  60   │ 210   │  285  │   0   │ │
│  │ FlowExec     │ 1000 │  2  │  58   │  35   │  52   │   0   │ │
│  │ StateMachine │ 1000 │  2  │  59   │  12   │  18   │   0   │ │
│  │ AlarmCheck   │ 1000 │  2  │  57   │   8   │  15   │   0   │ │
│  │ ScopeSampler │ 1000 │  2  │  55   │   5   │   8   │   0   │ │
│  │ VisionProc   │ 5000 │  3  │  40   │ 850   │ 2100  │   2   │ │
│  │ UiRenderer   │ 16ms │ -1  │  20   │ 3200  │ 8500  │   0   │ │
│  └──────────────┴──────┴─────┴───────┴───────┴───────┴───────┘ │
│                                                                  │
│  抖动统计（最近1000周期）                                          │
│  ScanEngine 抖动: avg=2μs  max=15μs  p99=8μs                    │
│  EtherCat   抖动: avg=0μs  max=3μs   p99=1μs                    │
│                                                                  │
│  [图表] 周期耗时趋势（最近60秒）                                  │
└──────────────────────────────────────────────────────────────────┘
```

---

## 第八章：总结

```
V5 任务调度 + 半导体极速优化的核心价值：

可配置任务调度：
  - 每个任务独立周期（50μs ~ 10s）
  - 每个任务独立优先级（0~99）
  - 每个任务独立CPU核心绑定
  - JSON 配置，运行时可调整

半导体极速优化（14项）：
  运动层：预队列FIFO + 硬件触发器 + PSO + S曲线
  感知层：视觉飞拍 + 零拷贝图像 + 高速力采样
  系统层：IOMap cache预取 + 内存池 + CPU锁定 + 批量DLL
  并行层：多工站流水线 + 运动/视觉并行

性能目标：
  固晶机：传统180ms/颗 → V5优化90ms/颗 → 理论40K UPH
  扫描周期：1ms内只用25% → 可缩短到500μs（2kHz）
  核间延迟：共享内存 <1μs
  急停响应：<10μs（Watchdog独立核+Emergency优先级）
```
