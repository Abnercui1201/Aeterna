# Aeterna 工位流程引擎 v2 — 低延迟架构设计

> 基于 [Building Low Latency Applications with C++] 最佳实践
> 严格遵循 [DESIGN_PHILOSOPHY.md] 全部 10 条原则

---

## 目录

1. [设计哲学·逐条对齐分析](#1-设计哲学逐条对齐分析)
2. [线程模型与 CPU 亲和性](#2-线程模型与-cpu-亲和性)
3. [数据通道：从 QVariant→Lock-Free Ring Buffer](#3-数据通道从-qvariantlock-free-ring-buffer)
4. [内存策略：Pre-Allocation & Pool](#4-内存策略pre-allocation--pool)
5. [事件驱动架构](#5-事件驱动架构)
6. [层级 PackML 状态机 (优化版)](#6-层级-packml-状态机-优化版)
7. [工位三阶段流程模型](#7-工位三阶段流程模型)
8. [告警传播协议](#8-告警传播协议)
9. [确定性启停序列](#9-确定性启停序列)
10. [总体架构图](#10-总体架构图)
11. [完整类清单](#11-完整类清单)
12. [在线修改流程：零重启全流程](#12-在线修改流程零重启全流程)
13. [配方系统：JSON 存储 + 动态参数表 + 统一接口](#13-配方系统json-存储--动态参数表--统一接口)
14. [报警系统：四等级 + 独立界面](#14-报警系统四等级--独立界面)

---

## 1. 设计哲学·完整审计（12条逐条检验）

> 此审计诚实检查 v2 架构中对齐和不符之处。
> ✅ 对齐  ⚠️ 需修正  ❌ 违反

### 1.1 稳定性优先

| 检查点 | 结论 | 说明 |
|--------|------|------|
| Fail-Safe by Design | ✅ | Ring Buffer 序列号保证数据完整性 |
| Predictable over Clever | ✅ | SPSC 队列替代 QMap+QMutex |
| No Silent Failures | ✅ | 每帧校验 buffer 完整性 |
| Tested Before Deployed | ✅ | 预分配 + 编译期大小检查 |

### 1.2 性能卓越

| 检查点 | 结论 | 说明 |
|--------|------|------|
| Real-Time Responsiveness | ✅ | 硬件轮询线程 1kHz |
| Resource Efficiency | ✅ | 预分配 · 运行期零 malloc |
| Scalable Architecture | ✅ | Station 执行器按核数扩展 |
| Measure, Don't Guess | ⚠️ | RDTSC 测量框架保留但默认编译关闭 |

### 1.3 操作性根本

| 检查点 | 结论 | 说明 |
|--------|------|------|
| Clear Feedback | ✅ | StateSnapshot 每 100ms 推 UI |
| Intuitive Controls | ✅ | 单步+断点+状态指示灯 |
| Recovery over Restart | ✅ | SUSPENDED 热更新 |
| Documentation as Code | ✅ | JSON 可读可 Git |

### 1.4 物理第一性原理

| 检查点 | 结论 | 说明 |
|--------|------|------|
| Physics over Convenience | ✅ | 运动时间由物理决定，不加超时 |
| First Principles Reasoning | ✅ | 脉冲计算基于分辨率×导程 |
| No Arbitrary Magic Numbers | ✅ | 参数全部来自 StationDef 配置 |
| Respect Hardware Limits | ✅ | 板卡自行保护，软件不下发超限指令 |

### 1.5 Zero-Downtime

| 检查点 | 结论 | 说明 |
|--------|------|------|
| Hot Software Restart | ✅ | LTDMC.dll 独立保持 ECI 通信 |
| 崩溃恢复 re-attach | ✅ | 重启读取当前位置恢复 |

### 1.6 Online Modification

| 检查点 | 结论 | 说明 |
|--------|------|------|
| Hot Param Modification | ✅ | 调试参数即时写入 FixedParamTable |
| Hot-Pluggable Logic | ✅ | SUSPENDED → hotReloadFlow() |

### 1.7 Graceful Degradation

| 检查点 | 结论 | 说明 |
|--------|------|------|
| 总线断开切仿真 | ✅ | isBusReady()=false → SimulationPlugin |
| 不崩溃不丢状态 | ✅ | 告警通知操作员 |

### 1.8 Hardware Transparency

| 检查点 | 结论 | 说明 |
|--------|------|------|
| 硬件状态直达 UI | ✅ | Ring Buffer 直通，无中间层 |

### 1.9 UI Never Freezes

| 检查点 | 结论 | 说明 |
|--------|------|------|
| 独立 UI 线程 | ✅ | Core 0 独占 |
| lock-free 读取 | ✅ | Ring Buffer 消费者不要锁 |
| 固定帧率 | ✅ | 100ms 定时器刷新 |

### 1.10 Thread Lock Management

| 检查点 | 结论 | 说明 |
|--------|------|------|
| Lock Minimization | ✅ | 零 QMutex，SPSC + atomic |
| No Nested Locks | ✅ | 架构级禁止 |
| Lock Scope RAII | ✅ | 无手动 lock/unlock |
| Skill-Level Safety | ✅ | Ring Buffer 封装复杂性 |

### 1.11 化繁为简 🆕

| 检查点 | 结论 | 说明 |
|--------|------|------|
| 底层逻辑正确 | ✅ | PackML 状态机直接翻译 PLC ST |
| Simple Syntax | ⚠️ | `alignas(64)`、`memory_order` 对初级开发不友好 |
| Simple Pointer Usage | ✅ | 无 shared_ptr，用 raw ptr + 明确生命周期 |
| Minimum Viable Abstraction | ❌ | **CoreEventDispatcher 重复造轮子** Qt 已有信号槽 |
| Obvious > Clever | ⚠️ | SPSCRingBuffer 模板 `&` 位运算可改用 `%` |

### 1.12 解耦 🆕

| 检查点 | 结论 | 说明 |
|--------|------|------|
| 模块独立测试 | ✅ | FlowExecutor 可脱离 UI 测试 · 状态机可脱离硬件测试 |
| 功能独立替换 | ✅ | 修改 AlarmPanelWidget 不影响 FlowExecutor |
| 接口驱动 | ✅ | IMotionEngine 抽象接口 · IStepHandler 插件接口 |
| 单向依赖 | ⚠️ | StationDataContext 同时持有 IMotionEngine 和 StationRuntime 引用 |
| 数据通道解耦 | ✅ | SPSCRingBuffer + AtomicChannelTable 生产者消费者完全解耦 |

**⚠️ StationDataContext 的双向耦合分析：**

```
FlowExecutor → StationDataContext → IMotionEngine (✅ 单向)
                                  → StationRuntime (✅ 单向)
                                  → FixedParamTable (✅ 单向)

风险: StationDataContext 是"万能上下文"，聚合了太多引用。
      如果某个 Station 不需要 IO，它依然持有 IO 接口。
      如果未来新增"视觉检测"模块，需要重新改 StationDataContext。
```

**修正：** 保持当前设计，但在 `StationDataContext` 中使用可选指针：

```cpp
struct StationDataContext {
    IMotionEngine* engine = nullptr;      // 必须有
    FixedParamTable* params = nullptr;    // 必须有
    IOController* io = nullptr;           // 可选：只有用到 IO 的工位才赋值
    VisionController* vision = nullptr;   // 可选：为未来扩展预留
    // ...
};
```

可选指针使得不相关的模块不会被强制依赖，满足"功能独立替换"。

---

## 2. 审计发现问题与修正

### 问题1 ❌ CoreEventDispatcher — 违反了 "最小抽象" 和 "化繁为简"

```
v2 当前设计:
  CoreEventDispatcher
    └── std::array<Handler, 16> m_handlers
    └── dispatch(CoreEvent evt, data) → m_handlers[index](data)

问题: Qt 的 Signal/Slot + QueuedConnection 已经提供了线程安全的事件分发。
      用 enum + function + array 重写一套 = 重复造轮子 = 违反 "Do not wrap a wrapper"
```

**修正：** 删除 `CoreEventDispatcher`，直接使用 Qt 信号槽：

```cpp
// Motion completion: HardwarePollingThread → Station Executor
// 直接用 Qt::QueuedConnection，无需额外的 dispatcher
connect(m_pollingThread, &HardwarePollingThread::motionCompleted,
        m_flowExecutor, &FlowExecutor::onMotionCompleted,
        Qt::QueuedConnection);

connect(m_pollingThread, &HardwarePollingThread::alarmDetected,
        &AlarmManager::instance(), &AlarmManager::raise,
        Qt::QueuedConnection);
```

### 问题2 ⚠️ SPSCRingBuffer 过度模板化 — 违反 "Simple Syntax"

```
v2 当前:
  template <typename T, size_t Capacity = 1024>
  class SPSCRingBuffer {
      static_assert((Capacity & (Capacity - 1)) == 0);
      m_buffer[(w + 1) & (Capacity - 1)];  // 位运算取模
      std::memory_order_release            // 新手看不懂
  };
```

**修正：** 固定容量，用 `%` 代替 `&`（1kHz 场景下除法开销可忽略）：

```cpp
// 固定容量 256，满足所有数据通道需求
template <typename T>
class SPSCRingBuffer {
    static constexpr size_t N = 256;
    T m_buffer[N];
    std::atomic<size_t> m_writeIdx{0};
    std::atomic<size_t> m_readIdx{0};

public:
    bool write(const T& item) {
        size_t w = m_writeIdx.load();
        size_t next = (w + 1) % N;
        if (next == m_readIdx.load()) return false;  // 满
        m_buffer[w] = item;
        m_writeIdx.store(next);
        return true;
    }
};
```

### 问题3 ⚠️ AtomicChannelTable union — 违反 "Simple Syntax"

```
v2 当前:
  union {
      double pos3d[3];
      double pos6d[6];
      int64_t intVal;
      double dblVal;
      bool boolVal;
      uint8_t raw[128];
  } data;
```

**修正：** 统一用 `double data[32]`，类型层面由 `ChannelDataType` 枚举控制：

```cpp
struct ChannelSlot {
    char name[48];
    ChannelMode mode;
    uint8_t dataType;     // 枚举控制类型
    double data[32];      // 统一存储，足够容纳所有类型
    std::atomic<uint8_t> request{0};
    std::atomic<uint8_t> ack{0};
    std::atomic<uint64_t> sequence{0};
    std::atomic<uint64_t> timestamp{0};

    // 类型安全的读写方法（inline，零开销）
    void writePos3D(double x, double y, double z) {
        data[0] = x; data[1] = y; data[2] = z;
        sequence.fetch_add(1);
        request.store(1);
    }
    void readPos3D(double& x, double& y, double& z) const {
        x = data[0]; y = data[1]; z = data[2];
    }
};
```

### 问题4 ⚠️ RDTSC / alignas(64) / memory_order — 编译期可选

```
修正:
  #ifdef AETERNA_LOW_LATENCY
      alignas(64) T m_buffer[N];
      m_writeIdx.store(next, std::memory_order_release);
  #else
      T m_buffer[N];
      m_writeIdx.store(next);
  #endif
```

默认 Release 构建不启用，按需开启。消除新手阅读障碍。

---

## 3. 修正后类清单（精简版）

| 层 | 类 | 职责 | 简化说明 |
|----|-----|------|----------|
| **Master** | `SystemStateManager` | 全局 PackML | 不变 |
| **Master** | `AlarmManager` | 告警触发/确认/清除 | 不变 |
| **Station** | `StationStateManager` | 工位 PackML | 不变 |
| **Station** | `StationManualController` | 手动控制 | 不变 |
| **Station** | `FlowExecutor` | 流程执行 (单步/断点/连续) | 不变 |
| **Station** | `StationHomingBuilder` | 回零流程生成 | 不变 |
| **Hardware** | `HardwarePollingThread` | 1kHz 轴状态采集 | 不变 |
| **Hardware** | `IMotionEngine` | 运动控制接口 | 不变 |
| **Data** | `SPSCRingBuffer<T>` | Lock-Free 环形缓冲 | **固定容量 256 · `%` 取模 · 移除 memory_order** |
| **Data** | `FixedParamTable<N>` | 固定大小参数表 | 不变 |
| **Data** | `AtomicChannelTable` | 工位间通信 | **union→double[32]** |
| **Config** | `StationDef/StationGroupDef` | 配置结构体 | 不变 |
| **Graph** | `FlowGraphData/FlowNode` | 有向图 | 不变 |
| **Graph** | `FlowCompiler` | 拓扑排序+验证 | 不变 |
| **UI** | `FlowEditorView` | 流程编辑器 | 不变 |
| **UI** | `AlarmPanelWidget` | 报警界面 | 不变 |
| **UI** | `RecipeManager` | 配方 JSON 读写+参数表 | 不变 |
| **删除** | ~~`CoreEventDispatcher`~~ | ~~事件分发~~ | **Qt 信号槽替代** |
| **删除** | ~~`AuxThread`~~ | ~~异步日志/示波器~~ | **合并到各自模块** |

---

## 4. 修正后总体架构图

```mermaid
graph TB
    subgraph "Core 0: UI Thread (16ms)"
        UI["Qt MainWindow<br/>FlowEditorView<br/>AlarmPanelWidget<br/>StationConfigDialog"]
    end

    subgraph "Core 1: Hardware Polling Thread (1ms)"
        HWP["HardwarePollingThread<br/>─ 轮询 AxisState × N<br/>─ 写入 Ring Buffer<br/>─ emit Signal→Qt::QueuedConnection"]
    end

    subgraph "Core 2: State Machine Thread (10ms)"
        SMT["SystemStateManager<br/>StationStateManager"]
    end

    subgraph "Core 3-N: Station Executor Threads"
        FE["FlowExecutor per Station<br/>─ sendCommand<br/>─ cv.wait_for<br/>StationDataContext"]
    end

    subgraph "Shared Memory (Simple Lock-Free)"
        RB["SPSCRingBuffer<br/>AxisState / AlarmInfo / StateSnapshot"]
        ACT["AtomicChannelTable<br/>double data[32] per channel"]
        FPT["FixedParamTable per Station"]
    end

    subgraph "Hardware"
        DLL["IMotionEngine · LTDMC.dll"]
    end

    UI -.-> RB
    HWP --> RB
    SMT -.-> RB
    FE --> DLL
    FE -.-> ACT

    HWP -- "Qt Signal(Queued)" --> SMT
    HWP -- "Qt Signal(Queued)" --> FE

    style HWP fill:#e74c3c,color:#fff
    style RB fill:#2ecc71,color:#fff
    style ACT fill:#3498db,color:#fff
```

---

## 5. 总结：v2 经审计后的最终形态

| 坚持的 | 简化的 | 删除的 |
|--------|--------|--------|
| PackML 层级状态机 | SPSCRingBuffer 模板参数 | CoreEventDispatcher |
| Station 三阶段模型 | AtomicChannelTable union | RDTSC 测量框架(Release) |
| Lock-Free Ring Buffer | `alignas(64)` 条件编译 | AuxThread 独立线程 |
| 预分配内存策略 | `memory_order` 条件编译 | |
| 配方 JSON + 动态参数表 | `&` 取模 → `%` 取模 | |
| 告警四等级独立界面 | CPU Affinity 可选 | |
| Qt 信号槽跨线程通信 | StationDataContext 可选指针 | |
| Ring Buffer 生产者消费者解耦 | | |

**核心理念：能用 Qt 自带的不自己写，能简单的不用复杂的，能固定的不参数化。**

---

## 2. 线程模型与 CPU 亲和性

### 2.1 线程布局

```
CPU 核心分配 (假设 8 核):

Core 0: [UI Thread]
  → Qt Event Loop
  → OpenGL/QPainter 渲染
  → 用户输入处理
  → 频率: ~60fps (16ms)

Core 1: [Hardware Polling Thread]
  → IMotionEngine 状态轮询 (1kHz = 1ms 周期)
  → AxisState 写入 Ring Buffer
  → 紧急停机检测 (急停信号: 子微秒级)
  → spin-wait 或 condition_variable

Core 2: [State Machine Thread]
  → SystemStateManager::evaluate() (100Hz)
  → StationStateManager::evaluate() × N
  → 告警分发
  → 指令仲裁 (coordinate station commands)

Core 3: [Station Executor - 取料工位]
  → FlowExecutor (+ StationDataContext)
  → 运动命令发送 + 完成轮询
  → 状态输出发布

Core 4: [Station Executor - 放料工位]
Core 5: [Station Executor - 检测工位]
Core 6: [Station Executor - 备用工位]
Core 7: [Auxiliary Thread]
  → 日志写入 (异步)
  → 示波器数据采集
  → JSON 序列化 (文件I/O)
```

### 2.2 线程实现

```cpp
// HardwarePollingThread
class HardwarePollingThread {
public:
    void run() {
        // Pinning
        setCpuAffinity(1);
        setRealtimePriority(SCHED_FIFO, 80);

        while (m_running) {
            auto t0 = rdtsc();

            // 批量读取所有轴状态
            for (int i = 0; i < m_axisCount; i++) {
                m_stateRingBuffer[i].write(m_engine->getAxisState(i));
            }

            // 读取急停/安全 IO
            m_emergencyStopState = m_engine->getDI(m_eStopPort);
            if (!m_emergencyStopState) {
                m_alarmRingBuffer.write(AlarmInfo{4001, CRITICAL, "急停触发"});
            }

            auto t1 = rdtsc();
            m_lastPollLatencyNs = (t1 - t0) * m_tscToNs;
            m_pollCount++;

            // 精确 1ms 周期
            std::this_thread::sleep_until(m_nextWakeTime);
            m_nextWakeTime += std::chrono::microseconds(1000);
        }
    }

private:
    SPSCRingBuffer<AxisState>* m_stateRingBuffer;  // N 个 Ring Buffer
    SPSCRingBuffer<AlarmInfo>* m_alarmRingBuffer;
    std::chrono::steady_clock::time_point m_nextWakeTime;
};
```

---

## 3. 数据通道：从 QVariant → Lock-Free Ring Buffer

### 3.1 v1 vs v2 对比

```
v1 (旧):
  StationRuntimeManager
    ├── QMap<QString, QVariant> m_parameters     ← QMap 分配 + QVariant 装箱
    ├── QMap<QString, QVariant> m_statusOutputs  ← 每次写入 new QVariant
    ├── QMap<QString, SignalChannel*> m_channels  ← QMutex 保护
    └── QThread::msleep(10)                       ← 忙等浪费

v2 (新):
  StationRuntimeManager
    ├── FixedParamTable[N_PARAMS]                 ← 固定大小数组，索引访问 O(1)
    ├── SPSCRingBuffer<StateSnapshot>[N_STATIONS] ← Lock-Free 单生产者单消费者
    ├── AtomicChannelTable                       ← atomic_store/load 直接读写
    └── std::condition_variable::wait_for()       ← 高效等待
```

### 3.2 SPSC Ring Buffer 实现

```cpp
template <typename T, size_t Capacity = 1024>
class SPSCRingBuffer {
    static_assert((Capacity & (Capacity - 1)) == 0, "Capacity must be power of 2");

    alignas(64) T m_buffer[Capacity];       // cache-line aligned
    alignas(64) std::atomic<size_t> m_writeIdx{0};  // 独立 cache line
    alignas(64) std::atomic<size_t> m_readIdx{0};   // 独立 cache line
    std::atomic<uint64_t> m_sequence{0};

public:
    // 生产者: HardwarePollingThread 调用
    bool write(const T& item) {
        size_t w = m_writeIdx.load(std::memory_order_relaxed);
        size_t next = (w + 1) & (Capacity - 1);
        if (next == m_readIdx.load(std::memory_order_acquire))
            return false;  // 满

        m_buffer[w] = item;
        m_writeIdx.store(next, std::memory_order_release);
        return true;
    }

    // 消费者: UI Thread / StateMachine Thread 调用
    bool read(T& item) {
        size_t r = m_readIdx.load(std::memory_order_relaxed);
        if (r == m_writeIdx.load(std::memory_order_acquire))
            return false;  // 空

        item = m_buffer[r];
        m_readIdx.store((r + 1) & (Capacity - 1), std::memory_order_release);
        return true;
    }

    // 消费者: 读取最新（跳过旧数据）
    T readLatest() {
        T latest{};
        size_t r = m_readIdx.load(std::memory_order_relaxed);
        size_t w = m_writeIdx.load(std::memory_order_acquire);
        if (r == w) return latest;
        while (r != w) {
            latest = m_buffer[r];
            r = (r + 1) & (Capacity - 1);
        }
        m_readIdx.store(r, std::memory_order_release);
        return latest;
    }
};
```

### 3.3 固定大小参数表 (替代 QMap)

```cpp
// 每个 Station 最多 64 个参数，编译期确定大小
template <size_t MaxParams = 64>
class FixedParamTable {
    alignas(64) ParamSlot m_slots[MaxParams];
    std::atomic<uint32_t> m_version{0};  // 参数表版本号

public:
    struct ParamSlot {
        char name[32];          // 固定长度字符串
        ParamDataType type;     // 枚举
        double value;           // 直接存储 double
        char unit[8];
        std::atomic<bool> dirty{false};
    };

    void set(int index, double value) {
        m_slots[index].value = value;
        m_slots[index].dirty.store(true);
        m_version.fetch_add(1);
    }

    double get(int index) const {
        return m_slots[index].value;  // 无锁读取
    }
};
```

### 3.4 AtomicChannelTable

```cpp
// 替代 SignalChannel 的 QVariant + QMutex 模型
class AtomicChannelTable {
    alignas(64) ChannelSlot m_slots[256];
    static constexpr size_t MAX_CHANNELS = 256;

public:
    struct ChannelSlot {
        alignas(64) char name[48];
        ChannelMode mode;           // Passthrough/DoubleHandshake/Queue/RR
        uint8_t dataType;

        // 握手状态
        std::atomic<uint8_t> request{0};
        std::atomic<uint8_t> ack{0};

        // 数据存储 (union 避免 QVariant 分配)
        union {
            double pos3d[3];
            double pos6d[6];
            double offset[3];
            int64_t intVal;
            double dblVal;
            bool boolVal;
            uint8_t raw[128];    // 兜底
        } data;

        std::atomic<uint64_t> timestamp{0};
        std::atomic<uint64_t> sequence{0};

        // Producer 写
        void writePos3D(double x, double y, double z) {
            data.pos3d[0] = x; data.pos3d[1] = y; data.pos3d[2] = z;
            sequence.fetch_add(1);
            timestamp.store(rdtsc());
            request.store(1);  // 触发双握手
        }

        // Consumer 读
        bool readPos3D(double& x, double& y, double& z) {
            if (request.load() != 1) return false;
            x = data.pos3d[0]; y = data.pos3d[1]; z = data.pos3d[2];
            ack.store(1);  // 确认
            return true;
        }
    };

    ChannelSlot* find(const char* name);  // hash lookup O(1)
};
```

---

## 4. 内存策略：Pre-Allocation & Pool

### 4.1 启动时分配

```
Aeterna::initialize():
  ┌───────────────────────────────────────────────────┐
  │ 1. 分配 Ring Buffer:                               │
  │    SPSCRingBuffer<AxisState>     × N_AXES          │
  │    SPSCRingBuffer<AlarmInfo>     × 1               │
  │    SPSCRingBuffer<StateSnapshot>  × N_STATIONS     │
  │                                                    │
  │ 2. 分配参数表:                                      │
  │    FixedParamTable               × N_STATIONS      │
  │    RecipeTable                   × N_STATIONS      │
  │                                                    │
  │ 3. 分配 AtomicChannelTable       × 1               │
  │                                                    │
  │ 4. 分配 FlowNode 执行池                             │
  │    (每个工位 256 个 execution context)              │
  │                                                    │
  │ ★ 此后不再调用 malloc/new ★                         │
  └───────────────────────────────────────────────────┘
```

### 4.2 策略

| 策略 | 实现 |
|------|------|
| **零堆分配** | 所有运动命令、状态对象启动时预分配 |
| **Cache Line 对齐** | `alignas(64)` 消除 false sharing |
| **对象池** | FlowNode 执行上下文集用 Free List 管理 |
| **固定大小** | 放弃 `QVector`/`QMap`/`QVariant`，全部固定大小 struct |

---

## 5. 事件驱动架构

### 5.1 从轮询到事件

```
v1 (轮询，浪费 CPU):
  while (m_running) {
      if (m_engine->getAxisState(0).isMoving) { ... }
      QThread::msleep(10);  // ← 浪费 10ms
  }

v2 (条件变量 + 事件，精确唤醒):
  // 生产者 (HardwarePollingThread)
  void onMotionComplete(int axis) {
      m_motionDoneFlags[axis].store(true);
      m_condVar.notify_one();  // 唤醒等待者
  }

  // 消费者 (FlowExecutor)
  void waitMotion(int axis, int timeoutMs) {
      std::unique_lock lock(m_waitMutex);
      m_condVar.wait_for(lock,
          std::chrono::milliseconds(timeoutMs),
          [&] { return m_motionDoneFlags[axis].load(); });
  }
```

### 5.2 事件类型

```cpp
enum class CoreEvent : uint32_t {
    MOTION_COMPLETE     = 0x01,   // 轴运动完成
    ALL_MOTIONS_COMPLETE= 0x02,   // 全部轴停止
    ALARM_RECEIVED      = 0x03,   // 告警触发
    ALARM_CLEARED       = 0x04,   // 告警清除
    STATE_CHANGED       = 0x05,   // 状态机转移
    SIGNAL_UPDATED      = 0x06,   // 通道数据更新
    TIMER_EXPIRED       = 0x07,   // 定时器到期
    SHUTDOWN_REQUEST    = 0x0F,   // 关闭请求
};

// 事件分发器（在 StateMachine Thread 中运行）
class CoreEventDispatcher {
    using Handler = std::function<void(const EventData&)>;
    std::array<Handler, 16> m_handlers;  // 固定索引，O(1) 分发

public:
    void dispatch(CoreEvent evt, const EventData& data) {
        m_handlers[static_cast<uint32_t>(evt)](data);
    }
};
```

---

## 6. 层级 PackML 状态机 (优化版)

### 6.1 无锁状态转移

```cpp
class SystemStateManager {
    // 使用 std::atomic 替代 QMutex
    alignas(64) std::atomic<MachineState> m_state{MachineState::STOPPED};
    alignas(64) std::atomic<int> m_statusCode{0};

    // 条件标志（独立 cache line）
    alignas(64) std::atomic<bool> m_bAutoRun{false};
    alignas(64) std::atomic<bool> m_bAlarm{false};
    alignas(64) std::atomic<bool> m_bDnInit{false};
    alignas(64) std::atomic<bool> m_bAutoCon{false};
    alignas(64) std::atomic<bool> m_bImStop{false};

public:
    void setAlarm(bool alarm, const QString& msg) {
        m_bAlarm.store(alarm);
        if (alarm) {
            m_alarmRingBuffer.write(AlarmInfo{...msg...});
        }
        // evaluate() 在 StateMachineThread 中调用，无需锁
    }

    MachineState currentState() const {
        return m_state.load(std::memory_order_acquire);
    }
};
```

### 6.2 Station 状态机 (与 Master 一致)

状态枚举和转移逻辑与 v1 相同，区别在于：
- 状态变量改为 `std::atomic`
- `evaluate()` 在 StateMachineThread 中协程式调用
- 告警通知通过 Ring Buffer 而非 Signal/Slot

### 6.3 核心不变的原则

```
  Master 决定 何时 → bAutoCon
  Station 决定 怎样 → FlowGraph 执行
  Station 告警 → 写入 Ring Buffer → Master 异步评估
  SUSPENDED → hotReload → UNSUSPENDING → 新流程生效
  EXECUTE ↔ SINGLE_STEP 模式切换
```

---

## 7. 工位三阶段流程模型

### 7.1 阶段一：手动控制 (IDLE 状态)

直接操作 IMotionEngine，不经过 FlowGraph。

```cpp
class StationManualController {
    // 安全校验: 只在 IDLE 状态响应
    bool canOperate() const {
        return m_stationState->load() == StationState::IDLE;
    }

    void jogPositive(int axis, double vel) {
        if (!canOperate()) return;
        m_engine->moveJog(axis, +1, vel);  // 不阻塞
    }
};
```

### 7.2 阶段二：初始化回零 (HOMING 状态)

自动生成或用户自定义。

### 7.3 阶段三：自动运行 (EXECUTE 状态)

三种模式 + FlowGraph 执行，使用条件变量替代轮询：

```cpp
class FlowExecutor {
    void executeNode(const FlowNode& node) {
        m_engine->moveAbs(axis, target, vel);

        if (node.executionPolicy == ExecutionPolicy::Sync) {
            // 条件变量等待运动自然完成
            waitMotion(axis);
        }
        // Async: 不等待，继续

        afterNodeComplete();
    }

private:
    std::condition_variable m_cv;
    std::mutex m_cvMutex;
    std::atomic<bool>* m_motionDoneFlags;
};
```

---

## 8. 告警传播协议

### 8.1 告警路径 (Ring Buffer)

```
  HardwarePollingThread (Core 1):
    AxisState.isAlarm → m_alarmRingBuffer.write(AlarmInfo{...})

  StateMachineThread (Core 2):
    m_alarmRingBuffer.read(alarm)
      → classifyAlarm()
      → 更新 m_bAlarm 原子变量
      → evaluate()

  同步属性:
    - WARNING: 仅写入日志 Ring Buffer
    - STATION: 对应 StationStateManager evaluate() → HOLDING
    - CRITICAL: 所有 Station SM evaluate() → HOLDING + Master evaluate()
```

### 8.2 告警码表 (不变)

同 v1，MOTION/IO/COMMUNICATION/SAFETY/SYSTEM 分类。

---

## 9. 确定性启停序列

### 9.1 启动序列

```
 1. CoreEventDispatcher::init()
 2. MemoryPool::init()              ← 预分配所有 Ring Buffer
 3. PluginManager::loadAll()        ← 加载 DLL
 4. IMotionEngine::initialize()     ← 初始化板卡
 5. HardwarePollingThread::start()  ← 绑定 Core 1
 6. StateMachineThread::start()     ← 绑定 Core 2
 7. Station Executor Threads::start() ← 绑定 Core 3-N
 8. UI Thread: 显示主界面
 9. SystemStateManager: 从 STOPPED → IDLE (自动检测 Dn_Init)
```

### 9.2 停止序列 (最多 3s)

```
 1. SystemStateManager::requestShutdown()
    → STATION alarm → HOLDING → HELD

 2. 等待所有 Station HELD (由运动参数自然完成)
    → 紧急情况可操作员手动 ABORT

 3. stopAllStationExecutors()

 4. StateMachineThread::stop()
 5. HardwarePollingThread::stop()
 6. IMotionEngine::release()     ← 关闭板卡通信

 7. 写入关闭日志
 8. 进程退出
```

### 9.3 崩溃恢复序列

```
 Aeterna.exe 崩溃:
   → LTDMC.dll 仍在板卡内存中保持 ECI 通信
   → 伺服保持当前位置或按板卡安全策略处理

 Aeterna.exe 重启:
   → PluginManager::loadAll()
   → IMotionEngine::isBusReady()
   → YES: 读取所有轴当前位置 → 恢复状态
   → NO: 告警 → 仿真模式

   → 读取上次的 station_group.json
   → 恢复所有工位参数和流程
   → 操作员确认后进入 IDLE
```

---

## 10. 总体架构图

```mermaid
graph TB
    subgraph "Core 0: UI Thread (16ms)"
        UI["Qt MainWindow<br/>FlowEditorView<br/>StateIndicator<br/>QPainter Rendering"]
    end

    subgraph "Core 1: Hardware Polling Thread (1ms)"
        HWP["HardwarePollingThread<br/>─ RDTSC 测量<br/>─ 轮询 AxisState × N<br/>─ 写入 Ring Buffer<br/>─ 急停检测子微秒"]
    end

    subgraph "Core 2: State Machine Thread (10ms)"
        SMT["SystemStateManager<br/>StationStateManager × N<br/>CoreEventDispatcher<br/>AlarmClassifier"]
    end

    subgraph "Core 3-N: Station Executor Threads"
        FE1["FlowExecutor 取料<br/>─ sendCommand<br/>─ cv.wait_for<br/>StationDataContext"]
        FE2["FlowExecutor 放料"]
        FE3["FlowExecutor 检测"]
    end

    subgraph "Core 7: Auxiliary Thread"
        AUX["Logger (async)<br/>File I/O<br/>Scope Data"]
    end

    subgraph "Shared Memory (Lock-Free)"
        RB1["SPSCRingBuffer<br/>AxisState[16]"]
        RB2["SPSCRingBuffer<br/>AlarmInfo[32]"]
        RB3["SPSCRingBuffer<br/>StateSnapshot[8]"]
        ACT["AtomicChannelTable<br/>256 channels"]
        FPT["FixedParamTable × N"]
    end

    subgraph "Hardware Layer"
        DLL["IMotionEngine<br/>LTDMC.dll<br/>ECI EtherCAT"]
        AXES["伺服驱动器 × N"]
        IO_M["I/O 模块"]
    end

    UI -.-> RB3
    HWP --> RB1
    HWP --> RB2
    SMT -.-> RB2
    SMT -.-> RB1
    FE1 --> DLL
    FE2 --> DLL
    FE3 --> DLL
    FE1 -.-> ACT
    FE2 -.-> ACT
    FE3 -.-> ACT
    DLL --> AXES
    DLL --> IO_M

    style HWP fill:#e74c3c,color:#fff
    style SMT fill:#f39c12,color:#000
    style RB1 fill:#2ecc71,color:#fff
    style RB2 fill:#2ecc71,color:#fff
    style RB3 fill:#2ecc71,color:#fff
    style ACT fill:#3498db,color:#fff
```

---

## 11. 完整类清单

| 层 | 类 | 线程 | 职责 |
|----|-----|------|------|
| **Master** | `SystemStateManager` | Core 2 | 全局 PackML · Lock-Free |
| **Master** | `AlarmClassifier` | Core 2 | 告警分级 (W/S/C) |
| **Master** | `CoreEventDispatcher` | Core 2 | 事件分发 O(1) |
| **Station** | `StationStateManager` | Core 2 | 工位 PackML |
| **Station** | `StationDataContext` | Core 3-N | 工位运行时上下文 (固定大小) |
| **Station** | `StationManualController` | Core 3-N | 手动控制 |
| **Station** | `StationHomingBuilder` | Core 7 | 回零流程生成 |
| **Station** | `FlowExecutor` | Core 3-N | 流程执行 (cv.wait_for) |
| **Hardware** | `HardwarePollingThread` | Core 1 | 1kHz 轴状态采集 |
| **Hardware** | `IMotionEngine` (interface) | Any | 运动控制接口 |
| **Data** | `SPSCRingBuffer<T>` | Shared | Lock-Free 环形缓冲区 |
| **Data** | `FixedParamTable<N>` | Shared | 固定大小参数表 |
| **Data** | `AtomicChannelTable` | Shared | 工位间通信 (无锁) |
| **Config** | `StationDef/StationGroupDef` | Any | 配置结构体 |
| **Graph** | `FlowGraphData/FlowNode` | Any | 有向图 |
| **Graph** | `FlowCompiler` | Core 7 | 拓扑排序 + 验证 |
| **UI** | `FlowEditorView` | Core 0 | 流程编辑器 |
| **UI** | `StateIndicatorWidget` | Core 0 | PackML 状态可视化 |
| **Aux** | `AsyncLogger` | Core 7 | 异步日志 |
| **Aux** | `ScopeDataCollector` | Core 7 | 示波器数据 |

---

## 12. 在线修改流程：零重启全流程

### 12.1 核心问题

```
操作员修改了流程（拖拽新节点/改参数/加分支），如何在不停软件的情况下生效？
```

**答案：** 三条独立路径，按改动范围自动选择。

| 改动内容 | 路径 | 是否需要暂停生产 |
|----------|------|------------------|
| 修改节点参数（target/vel/delay） | 即时生效 | ❌ 不需要 |
| 修改配方参数（force/speed/height） | 即时生效 | ❌ 不需要 |
| 修改流程结构（增删节点/改连线） | 工位 SUSPENDED 后热更新 | ✅ 需要暂停该工位 |
| 修改工位配置（新增 IO/轴） | 工位 STOPPED 后重载 | ✅ 需要停止该工位 |

### 12.2 路径一：参数修改 — 即时生效

```
操作员在流程编辑器中修改节点参数:
  MoveAbs: Target 100 → 150

  点击 [应用]
    │
    ▼
  FlowNode.parameters["target"] = 150  (修改内存中的 FlowGraphData)
    │
    ▼
  如果工位在 EXECUTE 状态:
    当前正在执行的节点 → 不受影响（已经发送到硬件）
    下一个节点 → 使用新参数 ✅
    
  如果工位在其他状态:
    下次进入 EXECUTE → 使用新参数 ✅
```

**不需要暂停、不需要重载、参数直接写入内存生效。**

### 12.3 路径二：配方参数 — 即时生效

```
操作员在参数调试表中改值:
  force: 100 → 150

  点击 [应用调试值]
    │
    ▼
  RecipeManager::setDebugParam("取料工位", "force", 150)
    │
    ▼
  FixedParamTable[force] = 150  (直接写入参数表)
    │
    ▼
  所有后续读取 param.force 的节点 → 自动使用 150 ✅
```

### 12.4 路径三：流程结构修改 — SUSPENDED 热更新

**这是最复杂的路径。下面是完整生命周期：**

```
  ┌─────────────────────────────────────────────────────────────┐
  │                     完整热更新时序                           │
  └─────────────────────────────────────────────────────────────┘

  Step 1: 操作员编辑流程
  ─────────────────────────────────────────────
  FlowEditorView (UI Thread):
    → 拖拽新 MoveRel 节点到画布
    → 连接 MoveAbs → MoveRel
    → 设置 MoveRel 参数: axis=0, dist=50, vel=500
    
    ★ 此时修改仅存在于 FlowEditorView 的内存中
    ★ FlowGraphData (运行时) 尚未改变
    ★ 正在运行的流程不受影响


  Step 2: 操作员点击 [暂停并应用]
  ─────────────────────────────────────────────
  FlowEditorView → StationStateManager::commandSuspend()
  
    StationStateManager:
      EXECUTE → SUSPENDING
      
    FlowExecutor:
      等待当前 Sync 节点完成
      ├── 如果当前是 MoveAbs[Sync]:
      │     等待 moveAbs 完成 (cv.wait_for)
      │     完成后不执行下一个节点
      │     m_paused = true
      └── 报告: "安全点到达: Node#3 完成"
    
    StationStateManager:
      SUSPENDING → SUSPENDED
      
    UI 显示: "取料工位已暂停，可安全修改流程"


  Step 3: 验证 + 应用新流程
  ─────────────────────────────────────────────
  FlowEditorView → FlowCompiler::validate(newGraph)
  
    FlowCompiler 检查:
    ✅ 有且仅有一个 Start 节点
    ✅ 有至少一个 End 节点
    ✅ 所有节点都有入边 (除了 Start)
    ✅ 所有节点都有出边 (除了 End)
    ✅ 无孤立节点
    ✅ 无死循环 (拓扑排序可达 End)
    ✅ SetOutput 前没有未完成的 Async 运动
    ✅ WaitInput 引用的通道必须存在
    
    ❌ 如果验证失败 → 显示错误 → 不应用 → 操作员修正


  Step 4: 原子替换
  ─────────────────────────────────────────────
  验证通过:

  FlowExecutor::reloadGraph(newGraph):
    → m_graph = newGraph          (替换图数据)
    → m_nodeMap 重建              (重建索引)
    → m_loopCounters 重置         (清除旧的循环计数)
    → m_paused = false            (标记可恢复)
    
  ★ 替换过程无锁、不分配内存
  ★ m_graph 已在启动时预分配，这里只是 struct 赋值


  Step 5: 恢复运行
  ─────────────────────────────────────────────
  操作员点击 [恢复运行]

  StationStateManager::commandUnsuspend():
    SUSPENDED → UNSUSPENDING → EXECUTE
    
  FlowExecutor::resume():
    → 从暂停点之后的节点开始执行 (新流程的下一个节点)
    → 如果新流程的 Start 后第一个节点变了:
       使用新流程的第一个节点
```

### 12.5 时序图

```mermaid
sequenceDiagram
    participant Op as 操作员
    participant UI as FlowEditorView
    participant FV as FlowCompiler
    participant SSM as StationStateManager
    participant FE as FlowExecutor
    participant HW as 硬件

    Note over FE: 当前 EXECUTE · 刚完成 MoveAbs
    
    Op->>UI: 拖拽新节点 + 改连线
    Note over UI: 仅 UI 内存，不影响运行

    Op->>UI: 点击 [暂停并应用]
    UI->>SSM: commandSuspend()
    SSM->>FE: 等待安全点...
    Note over FE: 当前节点已完成<br/>不启动下一个
    
    SSM->>UI: SUSPENDED
    UI->>FV: validate(newGraph)
    FV-->>UI: ✅ 验证通过

    UI->>FE: reloadGraph(newGraph)
    Note over FE: 原子替换 m_graph<br/>O(1) 完成

    Op->>UI: 点击 [恢复运行]
    UI->>SSM: commandUnsuspend()
    SSM->>FE: resume()
    Note over FE: 从新流程继续
    FE->>HW: MoveRel(0, 50, 500)
    
    Note over FE: ✅ 新流程生效，软件未重启
```

### 12.6 安全边界

```
 可以改                              不能改
 ─────────────────────────────────────────────────
 节点参数 (target/vel/delay)         工位配置 (axes/io) [需 STOPPED]
 添加/删除运动节点                   轴分配
 修改连线                            坐标系定义
 修改 If 分支条件                    通道数据类型定义
 修改 Loop 次数                      Station 名称
 修改 Wait 延时时长                  Master 状态机逻辑
```

### 12.7 参数 vs 结构：两条更新通道

```
                    ┌──── 参数修改 ────┐    ┌──── 结构修改 ────┐
  EXECUTE 状态       │   ✅ 即时生效     │    │   ❌ 需要暂停     │
  SUSPENDED 状态     │   ✅ 即时生效     │    │   ✅ 允许更新     │
  IDLE 状态          │   ✅ 即时生效     │    │   ✅ 允许更新     │
  STOPPED 状态       │   ✅ 即时生效     │    │   ✅ 允许更新     │
                    
  实现机制:           FixedParamTable    FlowExecutor::reloadGraph()
                     (直接写内存)        (替换 FlowGraphData)
```
### 13.1 JSON vs SQLite 分析

| 维度 | JSON | SQLite |
|------|------|--------|
| 可读性 | ✅ 任意文本编辑器直接查看 | ❌ 二进制，需工具 |
| 版本控制 | ✅ `git diff` 可视化差异 | ❌ 二进制 blob |
| 备份恢复 | ✅ 复制文件即可 | ⚠️ 需 `.dump` 或复制 db |
| 跨机迁移 | ✅ 直接复制 | ⚠️ 版本兼容性 |
| 依赖 | ✅ Qt 内置 `QJsonDocument` | ❌ 额外链接库 |
| 数据量 | ⚠️ 百万级变慢 | ✅ 大数据量 |
| 查询能力 | ❌ 无法 SQL | ✅ SELECT WHERE |
| 并发写入 | ❌ 需锁文件 | ✅ 事务 |
| Schema 迁移 | ✅ 字段变动自动兼容 | ❌ 需 migration |

### 13.2 决策：JSON

配方数量少（每个工位 3-10 个），无需数据库的查询/事务能力。符合设计哲学 **"操作性根本：Documentation as Code"** 和 **"稳定性优先：Predictable Over Clever"**。

### 13.3 核心设计理念：动态参数表

```
                    StationDef (工位定义)
                    ┌──────────────────────────┐
                    │ name: "取料工位"           │
                    │ parameters:                │
                    │   force:    double (N)     │──▶ 参数表从此定义中
                    │   speed:    double (mm/s)  │    动态生成列
                    │   feeder:   string (-)     │
                    │   height:   double (mm)    │
                    └──────────────────────────┘
                              │
          ┌───────────────────┼───────────────────┐
          ▼                   ▼                   ▼
  ┌─────────────────┐ ┌─────────────────┐ ┌─────────────────┐
  │ Recipe_A 配方值  │ │ Recipe_B 配方值  │ │ 当前调试值       │
  │ force:  100     │ │ force:  200     │ │ force:  150     │
  │ speed:  500     │ │ speed:  300     │ │ speed:  600     │
  │ feeder: "Std"  │ │ feeder: "Prec"  │ │ feeder: "Std"   │
  │ height: 2.0    │ │ height: 3.5    │ │ height: 2.5     │
  └─────────────────┘ └─────────────────┘ └─────────────────┘
          │                   │                   │
          └───────────────────┼───────────────────┘
                              │ 统一接口
                              ▼
              ┌────────────────────────────┐
              │  RecipeManager             │
              │  applyRecipe(station, name)│
              │  setDebugParam(st, k, v)   │
              └────────────────────────────┘
```

**关键原则：**
- 参数表**从 StationDef 动态生成**，不是写死在代码里
- 新增工位 → StationDef 中声明参数 → UI 自动渲染对应编辑列表
- 配方切换通过统一接口（LoadRecipe 节点 或 API 调用）

### 13.4 每个工位的调试参数表

```
  StationConfigDialog 内 — 取料工位参数编辑:

  ┌──────────────────────────────────────────────────────────┐
  │  取料工位 · 参数调试                                        │
  ├──────────┬──────────┬────────────┬────────┬──────────────┤
  │ 参数名    │ 类型      │ 当前调试值   │ 单位    │ 配方默认值    │
  ├──────────┼──────────┼────────────┼────────┼──────────────┤
  │ force    │ double   │ [150    ]  │ N      │ 100 (Small) │
  │ speed    │ double   │ [600    ]  │ mm/s   │ 500 (Small) │
  │ feeder   │ string   │ [Std    ▼] │ -      │ Std (Small) │
  │ height   │ double   │ [2.5    ]  │ mm     │ 2.0 (Small) │
  ├──────────┴──────────┴────────────┴────────┴──────────────┤
  │  调试值: 临时覆盖配方值，仅当前运行有效                      │
  │  [应用调试值] [恢复配方默认] [保存为新配方...]                │
  └──────────────────────────────────────────────────────────┘

  数据优先级: 调试值 > 配方值 > 默认值
  - 调试模式下操作员可直接修改表格，即时生效
  - 运行模式使用 LoadRecipe 节点选择的配方值
  - 恢复配方默认后清除调试标记
```

### 13.5 统一配方切换接口

```
  外部统一接口 (LoadRecipe 节点 or API):

  ┌──────────────────────────────────────┐
  │  LoadRecipe Node (流程图中)           │
  │  ┌──────────────────────────────┐    │
  │  │ Station: [取料工位 ▼]        │    │
  │  │ Recipe:  [Recipe_Large ▼]   │    │
  │  │          ───────────────    │    │
  │  │          Recipe_Small       │    │
  │  │          Recipe_Large       │    │
  │  │          Recipe_Fragile     │    │
  │  └──────────────────────────────┘    │
  └──────────────────────────────────────┘

  RecipeManager::applyRecipe(station, recipeName):
    → 从 JSON 文件加载配方参数
    → 写入 FixedParamTable (该工位)
    → 通知 StationDataContext: 参数已更新
    → 如果当前在 EXECUTE 状态且正使用旧参数 → 下一个节点起用新参数

  同一节点不同工位:
    取料工位流程图:           放料工位流程图:
    Start                     Start
      │                         │
    LoadRecipe                LoadRecipe
    station:取料              station:放料
    recipe:Small              recipe:Default
      │                         │
    MoveAbs(...)              MoveAbs(...)
```

### 13.6 动态生成逻辑

```cpp
class RecipeManager {
public:
    // 从 StationDef 动态生成参数编辑表
    struct ParameterRow {
        QString name;
        QString type;         // "double" / "int" / "string" / "bool"
        QVariant debugValue;  // 当前调试值
        QVariant recipeValue; // 当前配方值
        QVariant defaultValue;// StationDef 默认值
        QString unit;
        bool isDebugOverride; // true = 调试值覆盖了配方值
    };

    // 动态获取某个工位的参数表（从 StationDef 生成）
    QVector<ParameterRow> getParameterTable(const QString& stationName) {
        const StationDef& def = m_stationGroup.getStation(stationName);
        QVector<ParameterRow> rows;
        for (const auto& p : def.parameters) {
            ParameterRow row;
            row.name = p.name;
            row.type = p.dataType;
            row.defaultValue = p.defaultValue;
            row.unit = p.unit;

            // 当前配方值
            if (m_activeRecipes.contains(stationName)) {
                const auto& recipe = m_activeRecipes[stationName];
                row.recipeValue = recipe.values.value(p.name, p.defaultValue);
            } else {
                row.recipeValue = p.defaultValue;
            }

            // 调试值 (如果操作员手动修改过)
            auto it = m_debugValues[stationName].find(p.name);
            if (it != m_debugValues[stationName].end()) {
                row.debugValue = it.value();
                row.isDebugOverride = true;
            } else {
                row.debugValue = row.recipeValue;
                row.isDebugOverride = false;
            }

            rows.append(row);
        }
        return rows;
    }

    // 设置调试值（操作员手动修改时调用）
    void setDebugParam(const QString& station, 
                       const QString& paramName, 
                       const QVariant& value) {
        m_debugValues[station][paramName] = value;
        applyToRuntime(station, paramName, value);
    }

    // 恢复配方默认
    void restoreRecipeDefaults(const QString& station) {
        m_debugValues[station].clear();
        applyRecipe(station, m_activeRecipeNames[station]);
    }

    // 保存当前调试值为新配方
    bool saveAsRecipe(const QString& station,
                      const QString& newRecipeName) {
        RecipeInfo recipe;
        recipe.name = newRecipeName;
        recipe.station = station;
        for (const auto& row : getParameterTable(station)) {
            recipe.parameters[row.name] = row.debugValue.toDouble();
        }
        recipe.version = 1;
        recipe.modified = QDateTime::currentDateTime();
        return saveRecipeFile(recipe);
    }

    bool applyRecipe(const QString& station, const QString& recipeName);

private:
    QMap<QString, QMap<QString, QVariant>> m_debugValues;  // 调试覆盖值
    QMap<QString, RecipeInfo> m_activeRecipes;              // 当前激活配方
    QMap<QString, QString> m_activeRecipeNames;
    StationGroupDef m_stationGroup;
};
```

### 13.7 文件结构
```
project/
  └── stations/
      ├── station_group.json              # 所有工位定义 + 参数声明
      └── recipes/
          ├── 取料工位_Recipe_Small.json
          ├── 取料工位_Recipe_Large.json
          └── 放料工位_Recipe_Default.json
```

### 13.8 JSON 格式

```json
{
  "recipe": {
    "name": "Recipe_Small",
    "station": "取料工位",
    "version": 2,
    "modified": "2026-05-11T15:30:00",
    "modifiedBy": "operator_zhang",
    "parameters": {
      "force": 100.0,
      "speed": 500.0,
      "feederType": "Standard",
      "touchHeight": 2.0
    }
  }
}
```

### 13.9 数据流总结

```
  StationDef 声明参数
    │
    ├─→ RecipeManager::getParameterTable() → UI 动态渲染编辑列表
    │   操作员在表格中修改调试值
    │   操作员: "保存为新配方" → JSON 文件
    │
    └─→ 运行时切换:
          LoadRecipe Node → RecipeManager::applyRecipe()
            → FixedParamTable 写入
            → StationDataContext 更新
            → 下一个 FlowNode 使用新参数

---

## 14. 报警系统：四等级 + 独立界面

### 14.1 Log 窗口 vs 报警界面

```
┌─────────────────────────────────────────────┐
│  MainWindow 底部 Dock 区域                    │
│  ┌───────────────────────────────────────┐  │
│  │  [📋 Log 窗口]  │  [🔴 报警界面]       │  │  ← 两个独立 Tab
│  └───────────────────────────────────────┘  │
└─────────────────────────────────────────────┘

Log 窗口 (不变):
  - 运行时信息: "工位启动"、"流程完成"、"配方切换"
  - 调试信息: "轴到位"、"节点执行"
  - 不含告警

报警界面 (新增):
  - 告警/通知/警告的专用视图
  - 状态管理: 活跃 → 已确认 → 已清除
  - 筛选、确认、历史记录
```

### 14.2 四等级定义

| 等级 | 枚举 | 行为 | 图标 | 行颜色 |
|------|------|------|------|--------|
| **通知** | `Notice` | 仅记录，不中断生产 | ℹ️ | 白色 |
| **警告** | `Warning` | 记录 + 弹窗提示（可关闭）| ⚠️ | 黄色 |
| **报警不停机** | `AlarmNoStop` | 该工位 HOLDING，其他继续 | 🔶 | 橙色 |
| **报警停机** | `AlarmStop` | 全局 HOLDING | 🔴 | 红色 |

### 14.3 告警码表（按等级）

```cpp
const AlarmCodeTable ALARM_TABLE = {
    // ===== ℹ️ 通知 (Notice) =====
    {9001, {Notice, "配方切换成功"}},
    {9002, {Notice, "流程更新完成"}},
    {9003, {Notice, "工位进入手动模式"}},

    // ===== ⚠️ 警告 (Warning) =====
    {1001, {Warning, "轴跟随误差超限"}},
    {2001, {Warning, "气缸到位超时"}},
    {5002, {Warning, "配方参数异常，使用默认值"}},

    // ===== 🔶 报警不停机 (AlarmNoStop) =====
    {1002, {AlarmNoStop, "轴运动超时"}},
    {1003, {AlarmNoStop, "轴正向限位触发"}},
    {1004, {AlarmNoStop, "轴负向限位触发"}},
    {2002, {AlarmNoStop, "传感器异常"}},
    {3003, {AlarmNoStop, "通信超时"}},
    {5001, {AlarmNoStop, "工位参数异常"}},
    {5003, {AlarmNoStop, "流程执行异常"}},

    // ===== 🔴 报警停机 (AlarmStop) =====
    {1005, {AlarmStop, "伺服驱动器故障"}},
    {3001, {AlarmStop, "EtherCAT 总线断开"}},
    {3002, {AlarmStop, "从站丢失"}},
    {4001, {AlarmStop, "急停按钮按下"}},
    {4002, {AlarmStop, "安全门打开"}},
    {4003, {AlarmStop, "光幕触发"}},
};
```

### 14.4 报警界面布局

```
┌─────────────────────────────────────────────────────────────────────┐
│  🔴 报警  │  📋 日志           [筛选: 全部 ▼] [确认全部] [清除已解决] │
├──────┬──────────┬──────────┬──────┬────────────────┬──────┬─────────┤
│ 等级  │ 时间      │ 工位     │ 代码  │ 描述            │ 状态  │ 操作    │
├──────┼──────────┼──────────┼──────┼────────────────┼──────┼─────────┤
│ 🔴   │ 15:30:01 │ 取料     │ 4002 │ 安全门打开      │ 活跃 │ [确认]  │
│ 🔶   │ 15:28:15 │ 取料     │ 1002 │ 轴0运动超时     │ 活跃 │ [确认]  │
│ ⚠️   │ 15:25:00 │ 放料     │ 2001 │ 气缸到位超时    │ 活跃 │ [确认]  │
│ ℹ️   │ 15:20:00 │ 系统     │ 9001 │ 配方切换成功    │ 已确认│ [清除]  │
├──────┴──────────┴──────────┴──────┴────────────────┴──────┴─────────┤
│  🔴活跃:3  ⚠️活跃:0  总计:4                                        │
└─────────────────────────────────────────────────────────────────────┘
```

### 14.5 数据结构
```cpp
enum class AlarmLevel {
    Notice      = 0,   // 通知
    Warning     = 1,   // 警告
    AlarmNoStop = 2,   // 报警不停机
    AlarmStop   = 3,   // 报警停机
};

enum class AlarmState {
    Active       = 0,  // 活跃
    Acknowledged = 1,  // 已确认
    Cleared      = 2,  // 已清除
};

struct AlarmRecord {
    int64_t     id;
    AlarmLevel  level;
    int         code;
    QString     station;
    QString     message;
    AlarmState  state;
    int64_t     raisedAt;
    int64_t     ackedAt;
    int64_t     clearedAt;
    QString     ackedBy;
};
```

### 14.6 告警流程

```
  硬件/运动引擎检测异常
    │
    ▼
  AlarmManager::raise(code, station, msg)
    │
    ├── Notice:
    │     → 写入 AlarmRecord
    │     → emit alarmRaised → AlarmPanelWidget 白色行
    │
    ├── Warning:
    │     → 写入 AlarmRecord
    │     → emit alarmRaised → AlarmPanelWidget 黄色行
    │     → 弹窗提示（操作员可关闭）
    │
    ├── AlarmNoStop:
    │     → 写入 AlarmRecord
    │     → emit alarmRaised → AlarmPanelWidget 橙色行
    │     → StationStateManager → HOLDING（仅该工位）
    │
    └── AlarmStop:
          → 写入 AlarmRecord
          → emit alarmRaised → AlarmPanelWidget 红色行
          → SystemStateManager → HOLDING（全部工位）

  操作员处理:
    [确认] → AlarmManager::acknowledge(id) → state=Acknowledged
    [清除] → AlarmManager::clear(id) → state=Cleared → 行移除
```

### 14.7 类清单 (新增)

| 类 | 文件 | 职责 |
|----|------|------|
| `AlarmManager` | `core/AlarmManager.h/cpp` | 告警触发/确认/清除 |
| `AlarmCodeTable` | `core/AlarmCodeTable.h` | 告警码定义 |
| `AlarmRecord` | `core/AlarmDefs.h` | 告警记录结构体 |
| `AlarmPanelWidget` | `ui/alarm/AlarmPanelWidget.h/cpp` | 报警界面 Widget |
| `RecipeManager` | `core/RecipeManager.h/cpp` | 配方 JSON 读写 |

---

## 附录: v1 → v2 迁移清单

| v1 组件 | v2 替换 | 原因 |
|----------|---------|------|
| `QMap<QString, QVariant>` | `FixedParamTable<N>` | 零堆分配 |
| `QMap + QMutex` 共享状态 | `SPSCRingBuffer<T>` | Lock-Free |
| `SignalChannel (QVariant)` | `AtomicChannelTable` | 无锁 uniox 存储 |
| `QThread::msleep(10)` 轮询 | `std::condition_variable::wait_for()` | 高效等待 |
| `Signal/Slot (QueuedConnection)` | `CoreEventDispatcher` | 确定性调度 |
| `QVariantMap parameters` | `FixedParamTable` | 编译期类型安全 |
| 隐式线程管理 | 显式 CPU Affinity | 确定性延迟 |
| 无性能测量 | RDTSC 测量框架 | 数据驱动优化 |