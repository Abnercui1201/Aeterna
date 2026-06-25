## Aeterna — 运动控制平台框架

### 平台定位
Aeterna 是一个**平台级运动控制框架**，目标类似 OpenPNP：多工位、多任务并发执行且可交互。
不绑定任何特定工艺或设备，适用于半导体等高精度、高速度、高稳定性的工控场景。
核心价值：操作员通过可视化流程编辑器编排逻辑，平台负责调度执行、状态管理、异常处理。

---

## 一、平台架构总览

```
┌──────────────────────────────────────────────────────────────────┐
│                        Application (服务提供者)                   │
│  ┌────────────────────────────────────────────────────────────┐  │
│  │                   ServiceBus (DI 容器)                      │  │
│  │  IMotionEngine │ StationGroupExecutor │ SystemStateManager │  │
│  │  ConfigManager │ PluginManager       │ AlarmManager       │  │
│  │  MotionHandlerBridge │ CommandRouter │ TriggerManager     │  │
│  │  CoorSysManager │ ProductionStatsService                  │  │
│  └────────────────────────────────────────────────────────────┘  │
├──────────────────────────────────────────────────────────────────┤
│                      MVC 框架层 (扩展点)                          │
│  BaseModel ← StationModel/RecipeModel/AlarmModel                │
│  BaseView  ← StationDashboardWidget/AlarmPanelWidget            │
│  BaseController ← StationController/RecipeController            │
│  MVCManager: 管理 MVC 三元组生命周期                              │
├──────────────────────────────────────────────────────────────────┤
│                      核心引擎层                                   │
│  StationGroupExecutor (任务单元，支持组合模式)                    │
│    ├── 子 StationGroupExecutor (并行执行)                        │
│    ├── FlowExecutor (流程执行器)                                 │
│    │     ├── DelayerTimer (非阻塞延时轮询)                       │
│    │     ├── EdgeDetector (边沿检测)                             │
│    │     └── TaskCmdRegistry (步骤插件注册器)                    │
│    ├── PackMLStateMachine (工位级状态机)                         │
│    ├── TriggerManager (触发源管理)                               │
│    ├── RecipeManager (配方管理)                                  │
│    ├── AlarmManager (报警管理)                                   │
│    ├── ArrayBuffer (产品缓冲区，每工位独立)                      │
│    └── FixedParamTable<64> (固定参数表，每工位独立)              │
│  FlowCompiler (流程编译器，BFS+环检测)                           │
│  SystemStateManager (系统级PackML状态机)                         │
│  CommandRouter (命令路由器：UI+IO双通道)                         │
│  CoorSysManager (坐标系管理器，逻辑名→物理轴映射)                │
├──────────────────────────────────────────────────────────────────┤
│                      数据层                                      │
│  AtomicChannelTable (工位间无锁通信)                              │
│    └── ChannelSlot + DoubleHandshake + 路由映射                  │
│  SPSCRingBuffer (实时数据流)                                     │
│  FixedParamTable (固定参数表)                                    │
│  VariableResolver (变量解析引擎: $param/$Recipe/$Channel/$Global) │
│  CoorSysDef (坐标系定义: 轴映射+命名位置表)                      │
│  StationAxisDef (轴参数: 18字段速度/加速度/软限位/回零)          │
│  ProductSlot (产品槽位状态: Empty/Loading/Processing/Done/Error) │
├──────────────────────────────────────────────────────────────────┤
│                      插件层 (SPI)                                │
│  IMotionEngine (运动控制接口)                                    │
│  IStepSequence/IStepHandler (步骤插件接口)                       │
│  ITaskCmd (可插拔步骤处理器接口)                                 │
│    └── TaskCmdRegistry (注册+查找，FlowExecutor先查后走默认)     │
│  PluginManager (插件加载器)                                      │
├──────────────────────────────────────────────────────────────────┤
│                      UI 层                                       │
│  FlowEditorWidget (流程编辑器)                                   │
│    └── NodeRegistry: MoveAbs/MoveRel/Homing/WaitTime/           │
│        WaitCondition(edge)/IOOutput/CylinderCtrl/Condition/     │
│        ForLoop/WhileLoop/Script/MoveCoorSys/QualityAlarm...     │
│  StationDashboardWidget (工位仪表板，动态参数+状态)              │
│  StatusManagerWidget (系统状态显示)                              │
│  AlarmPanelWidget (报警面板)                                     │
│  OscilloscopeWidget (示波器)                                     │
│  StepQueueWidget (步骤队列)                                      │
│  DebugTerminal (调试终端)                                        │
│  ManualControlPanel (手动控制面板)                               │
│  RunControlPanel (运行控制面板)                                  │
│  StationTreeWidget (工位树形结构)                                │
├──────────────────────────────────────────────────────────────────┤
│                      工具层 (Utilities)                          │
│  DelayerTimer (非阻塞延时: QElapsedTimer+isElapsed轮询)         │
│  EdgeDetector (边沿检测: RisingEdge/FallingEdge/Any)            │
│  TrajectoryPlanner (七段速S曲线轨迹规划)                         │
│  OscilloscopeManager (示波器数据采集)                            │
│  ProductionStatsService (生产统计+JSON持久化)                    │
├──────────────────────────────────────────────────────────────────┤
│                      适配层                                      │
│  LegacyComponentAdapter (桥接旧组件到 MVC 框架)                  │
│  MotionHandlerBridge (桥接 IMotionEngine 到 FlowExecutor)       │
│    ├── handleSimulationStep (仿真模式)                           │
│    ├── handleHardwareStep (硬件模式)                             │
│    ├── handleCoorSysMove (坐标系多轴联动)                       │
│    ├── handleWaitCondition ($Channel语法+EdgeDetector)          │
│    ├── handleIOOutput (writeChannel+DataFlowManager发布)        │
│    └── resolveAxisId (轴名→轴号映射)                            │
└──────────────────────────────────────────────────────────────────┘
```

---

## 二、核心架构决策

### 2.1 StationGroupExecutor = Task (组合模式)

StationGroupExecutor 本身就是一个任务单元，直接包含 PackMLStateMachine 实例：

```
StationGroupExecutor (父任务)
  ├── PackMLStateMachine (工位级状态机)
  ├── 子 StationGroupExecutor (并行执行)
  │     ├── PackMLStateMachine
  │     ├── FlowExecutor (流程执行)
  │     ├── RecipeManager (配方)
  │     └── AlarmManager (报警)
  ├── 子 StationGroupExecutor (并行执行)
  │     ├── PackMLStateMachine
  │     ├── FlowExecutor
  │     ├── RecipeManager
  │     └── AlarmManager
  ├── TriggerManager (触发管理)
  ├── ExceptionPolicy (异常策略)
  └── TaskContext (上下文隔离)
```

**关键结论:**
- StationGroupExecutor 直接包含 `PackMLStateMachine m_stateMachine` 实例
- 不再通过 StationStateManager 间接管理状态
- 支持 `QList<StationGroupExecutor*> m_children` 实现并行子任务
- TaskEngine/TaskEngineService 的功能（触发管理、异常策略、上下文隔离）融入 StationGroupExecutor
- TaskEngine/TaskEngineService 标记为废弃，不再作为主路径

### 2.2 启动顺序

```
main.cpp → 创建 MainWindow
              ↓
       MainWindow 构造函数中调用
       Application::getInstance()->init()
              ↓
       Application 初始化所有核心组件并注册到 ServiceBus
              ↓
       MainWindow 从 ServiceBus 获取服务创建 UI
```

Application 是服务提供者，不是入口创建者。MainWindow 主动调用 Application。

### 2.3 MVC 架构

```
StationModel ← BaseModel
  - 封装 StationGroupExecutor (状态)
  - 封装 FixedParamTable (参数)
  - 数据变更通知 → View 自动更新

StationDashboardWidget ← BaseView
  - 根据当前工位动态生成界面
  - 参数设置区 + 状态显示区 + 逻辑交互区
  - 数据绑定：Model 变了界面自动刷新
  - 输入绑定：界面改了自动写回 Model

StationController ← BaseController
  - 翻译操作员意图 → Model 操作
  - start/pause/resume/stop/abort/home/jog
  - 权限验证（执行中禁止手动操作）
```

### 2.4 报警传播链

```
FlowExecutor 执行步骤返回异常
       ↓
StationGroupExecutor 检测到异常 → 工位状态变为 Aborted/Stopped
       ↓
SystemStateManager 收到系统级报警 → 系统状态变更
       ↓
StationModel 收到状态变更通知 (dataChanged 信号)
       ↓
StationDashboardWidget 自动刷新显示报警信息
StatusManagerWidget 显示系统级报警灯
```

### 2.5 多工位配置模型

工位通过 FlowChart 配置，每个工位包含主流程和可选的并行任务：

```json
{
  "stationName": "取料工位",
  "flowChart": {
    "nodes": [
      {"id": "1", "type": "CylinderDown", "params": {"cylinder": "C1"}},
      {"id": "2", "type": "VacuumOn", "params": {"vacuum": "V1"}},
      {"id": "3", "type": "CylinderUp", "params": {"cylinder": "C1"}}
    ],
    "connections": [
      {"from": "1", "to": "2"},
      {"from": "2", "to": "3"}
    ],
    "parallelTasks": [
      {
        "name": "视觉检测",
        "nodes": [
          {"id": "p1", "type": "CameraTrigger"},
          {"id": "p2", "type": "ImageProcess"}
        ],
        "connections": [{"from": "p1", "to": "p2"}]
      },
      {
        "name": "传感器监控",
        "nodes": [
          {"id": "s1", "type": "SensorWait", "params": {"sensor": "S1"}}
        ]
      }
    ]
  }
}
```

**关键结论:**
- 工位 = 主流程 + 并行任务列表
- 每个并行任务独立执行，可绑定独立线程
- 工位数动态扩展，不受CPU核心数限制

---

## 三、分层线程模型

### 3.1 线程分层架构

```
┌─────────────────────────────────────────────────────────────────────┐
│                        分层线程模型 (动态扩展)                        │
│                                                                     │
│  Layer 0: 实时内核层 (Real-time Kernel Layer)                       │
│  ┌─────────────────────────────────────────────────────────────┐   │
│  │  - IgH EtherCAT 主站线程 (独占核心0)                         │   │
│  │  - 固定周期执行 (1ms/2ms/4ms)                                │   │
│  │  - SCHED_FIFO 实时优先级                                     │   │
│  │  - 负责: PDO读写/SDO通信/分布式时钟同步                       │   │
│  │  - 线程数: 1-2个 (固定)                                      │   │
│  └─────────────────────────────────────────────────────────────┘   │
│                                                                     │
│  Layer 1: 运动控制层 (Motion Control Layer)                         │
│  ┌─────────────────────────────────────────────────────────────┐   │
│  │  - 运动插补线程 (独占核心1)                                   │   │
│  │  - 轨迹规划线程 (独占核心2)                                   │   │
│  │  - 负责: 多轴插补/轨迹规划/跟随误差监控                        │   │
│  │  - 线程数: 2-4个 (固定)                                      │   │
│  └─────────────────────────────────────────────────────────────┘   │
│                                                                     │
│  Layer 2: 工位执行层 (Station Execution Layer)                      │
│  ┌─────────────────────────────────────────────────────────────┐   │
│  │  - 工位执行器池 (动态数量, 绑定核心3-N)                       │   │
│  │  - 时间片轮转 + 优先级调度                                    │   │
│  │  - 负责: 流程执行/状态管理/报警处理                            │   │
│  │  - 线程数: 可配置 (通常4-8个)                                 │   │
│  │  - 工位数: 动态扩展 (10/50/100+)                              │   │
│  └─────────────────────────────────────────────────────────────┘   │
│                                                                     │
│  Layer 3: 应用服务层 (Application Service Layer)                    │
│  ┌─────────────────────────────────────────────────────────────┐   │
│  │  - 任务调度线程池 (动态数量)                                  │   │
│  │  - 负责: 流程编译/配置加载/数据处理/日志                      │   │
│  │  - 线程数: 动态 (通常2-4个)                                   │   │
│  └─────────────────────────────────────────────────────────────┘   │
│                                                                     │
│  Layer 4: UI层 (UI Layer)                                          │
│  ┌─────────────────────────────────────────────────────────────┐   │
│  │  - Qt GUI线程 (主线程)                                       │   │
│  │  - 负责: 界面渲染/用户交互                                    │   │
│  └─────────────────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────────────────┘
```

### 3.2 Layer 0: IgH EtherCAT 主站线程

```cpp
// 独占核心0，固定周期执行
class EtherCATMasterThread : public QThread {
protected:
    void run() override {
        bindToCore(0);
        setRealtimePriority();
        
        while (!m_stopRequested) {
            readAllPDOs();
            syncDCClocks();
            writeAllPDOs();
            waitForNextCycle();  // 1ms/2ms/4ms
        }
    }
};
```

### 3.3 Layer 1: 运动控制线程

```cpp
// 独占核心1，运动插补
class MotionInterpolationThread : public QThread {
protected:
    void run() override {
        bindToCore(1);
        setRealtimePriority();
        
        while (!m_stopRequested) {
            calculateInterpolationPoints();
            updatePositionCommands();
            monitorFollowingError();
            waitForNextCycle();  // 1ms
        }
    }
};
```

### 3.4 Layer 2: 工位执行器池 (动态扩展)

工位执行器池采用**时间片轮转 + 优先级调度**策略，支持工位数动态扩展：

```cpp
class StationExecutorPool : public QObject {
    Q_OBJECT
public:
    struct StationSlot {
        QString stationName;
        int priority;           // 优先级 (0-99)
        int timeSliceMs;        // 时间片 (ms)
        std::function<void()> execute;  // 工位执行函数
        std::atomic<bool> running;
        std::atomic<bool> paused;
    };

    bool init(int threadCount = 4);  // 默认4个线程，从核心3开始绑定
    bool registerStation(const StationSlot& slot);
    void unregisterStation(const QString& stationName);
    bool startStation(const QString& stationName);
    void stopStation(const QString& stationName);

private:
    struct WorkerThread {
        QThread* thread;
        int cpuCoreId;
        QList<StationSlot*> assignedStations;  // 分配给该线程的工位
        int currentStationIndex;
    };

    QList<WorkerThread> m_workers;
    QMap<QString, StationSlot*> m_stations;
    QMutex m_mutex;
    
    void workerLoop(WorkerThread* worker) {
        while (worker->thread->isRunning()) {
            if (worker->assignedStations.isEmpty()) {
                QThread::msleep(1);
                continue;
            }
            
            StationSlot* slot = worker->assignedStations[worker->currentStationIndex];
            
            if (slot->running && !slot->paused) {
                slot->execute();  // 执行工位逻辑
            }
            
            worker->currentStationIndex = 
                (worker->currentStationIndex + 1) % worker->assignedStations.size();
            
            QThread::msleep(slot->timeSliceMs);
        }
    }
};
```

**工位执行函数必须是非阻塞的：**
- 运动指令：发送后立即返回，不等待完成
- 等待逻辑：检查状态，不满足则跳过
- 高优先级工位获得更多时间片

### 3.5 工位并行任务

每个工位可包含多个并行任务，每个并行任务可绑定独立线程：

```cpp
class StationExecutor : public QObject {
    Q_OBJECT
public:
    struct ParallelTask {
        QString taskName;
        CompiledFlow flow;
        QThread* thread;  // 独立线程
        FlowExecutor* executor;
    };

    bool loadFlow(const CompiledFlow& mainFlow);
    bool addParallelTask(const QString& name, const CompiledFlow& flow);
    void start();
    void stop();

private:
    CompiledFlow m_mainFlow;
    FlowExecutor* m_mainExecutor;
    QList<ParallelTask> m_parallelTasks;
};
```

### 3.6 线程分配示例

```
Layer 0: IgH EtherCAT 线程 (核心0, 固定)
Layer 1: 运动插补线程 (核心1, 固定)
         轨迹规划线程 (核心2, 固定)

Layer 2: 工位执行器池 (核心3-7, 5个线程)
  线程A (核心3) → 工位1主流程, 工位6主流程, 工位11主流程...
  线程B (核心4) → 工位2主流程, 工位7主流程, 工位12主流程...
  线程C (核心5) → 工位3主流程, 工位8主流程, 工位13主流程...
  线程D (核心6) → 工位4主流程, 工位9主流程, 工位14主流程...
  线程E (核心7) → 工位5主流程, 工位10主流程, 工位15主流程...

  工位并行任务:
    工位1.视觉检测 → 独立线程 (核心8)
    工位1.传感器监控 → 独立线程 (核心9)
    工位2.位置监控 → 独立线程 (核心10)

Layer 3: 应用服务线程池 (4线程, 不绑定核心)
  FlowCompiler, FlowSerializer, ConfigLoader, DataProcessor

Layer 4: UI线程 (主线程)
```

### 3.7 为什么不用通用线程池？

| 对比项 | 通用线程池 | 专用运动线程 |
|--------|-----------|-------------|
| **响应延迟** | 排队等待，不确定 | 立即执行，确定性 |
| **CPU缓存** | 频繁切换，缓存失效 | 固定核心，缓存命中率高 |
| **优先级** | 所有任务共享优先级 | 独立优先级设置 |
| **核心绑定** | 无法绑定 | 可绑定固定核心 |
| **适用场景** | 编译/序列化/数据处理 | 运动控制/IO采集/实时循环 |

**核心结论：底层固定+上层动态，工位数可无限扩展**

---

## 四、双层 PackML 状态机架构

### 4.1 状态机层级关系

系统采用**双层状态机**架构：系统级状态机管理全局模式，工位级状态机管理单个工位执行状态。

```
┌─────────────────────────────────────────────────────────────┐
│              SystemStateManager (系统级)                     │
│                                                              │
│  职责: 全局模式管理 (Auto/Manual)                            │
│        系统级状态流转 (Stopped/Idle/Execute/Aborted)         │
│        全局命令路由 (Start/Stop/Abort/Reset)                 │
│                                                              │
│  状态: Stopped → Idle → Execute → Complete                  │
│        任何状态 → Aborted                                    │
│                                                              │
│  命令: Start / Stop / Abort / Reset / ClearAlarm            │
│                                                              │
│  ┌───────────────────────────────────────────────────────┐  │
│  │          StationGroupExecutor (工位级) × N             │  │
│  │                                                       │  │
│  │  职责: 单个工位执行状态管理                            │  │
│  │        工位级状态流转                                  │  │
│  │        轴就绪检查 / 报警管理                           │  │
│  │                                                       │  │
│  │  状态: NotStarted → Idle → Execute → Complete         │  │
│  │        任何状态 → Aborted / Stopped                    │  │
│  │                                                       │  │
│  │  命令: Start / Stop / Abort / Reset / Hold / Unhold   │  │
│  │        Suspend / Unsuspend                             │  │
│  │                                                       │  │
│  │  属性: axisReady / enabled / executingNodeIndex       │  │
│  │        currentFlowName / alarmCode                     │  │
│  └───────────────────────────────────────────────────────┘  │
└─────────────────────────────────────────────────────────────┘
```

### 4.2 两层状态机交互

```
系统级 (SystemStateManager)
  │
  ├─ 模式约束: Auto 模式才允许 Start/Reset
  │            Manual 模式才允许 Jog/PTP/Home
  │
  ├─ 命令传递: Start → 所有工位 StationGroupExecutor::sendCommand(Start)
  │            Stop → 所有工位 StationGroupExecutor::sendCommand(Stop)
  │            Abort → 所有工位 StationGroupExecutor::sendCommand(Abort)
  │            Reset → 所有工位 StationGroupExecutor::sendCommand(Reset)
  │
  └─ 状态聚合: 任一工位 Aborted → 系统级 Aborted
               所有工位 Complete → 系统级 Complete
               所有工位 Idle → 系统级 Idle

工位级 (StationGroupExecutor × N)
  │
  ├─ 独立状态: 每个工位有自己的 PackML 状态
  │
  ├─ 轴就绪检查: axisReady = true 才允许 Start
  │
  ├─ 报警上报: 工位报警 → 通知系统级状态机
  │
  └─ 执行反馈: executingNodeIndex / currentFlowName → UI 显示
```

### 4.3 完整状态流转

```
                    ┌──────────────────────────────────────────┐
                    │            自动模式 (Auto)                │
                    │                                          │
  Stopped ──Start──→ Idle ──Start──→ Execute ──→ Complete     │
     ↑                                    │           │       │
     │                              Hold──┤     Suspend──┤    │
     │                                    ↓           ↓       │
     │                               Held          Suspended  │
     │                                    │           │       │
     │                              Unhold┘     Unsuspend┘    │
     │                                                    │    │
     └────────────────────────────────────────────────────┘

  任何状态 ──Abort──→ Aborted
                         │
                    ┌────┴─────────────────────────┐
                    │ 报警分级                       │
                    │                               │
                    │ 普通报警:                      │
                    │   ClearAlarm → 恢复之前的状态   │
                    │   (不需要重新初始化)            │
                    │                               │
                    │ 严重报警 (断电/EtherCAT掉线/   │
                    │          重大故障):            │
                    │   ClearAlarm → Resetting       │
                    │   → 重新初始化工位              │
                    │   → 初始化完成 → Idle           │
                    │   → 才能再次 Start → Execute    │
                    └───────────────────────────────┘
```

### 4.4 报警分级

| 级别 | 示例 | 恢复流程 |
|------|------|---------|
| **普通报警** | 轴超限、IO异常、步骤超时 | ClearAlarm → 恢复到报警前状态（Hold/Idle） |
| **严重报警** | 断电、EtherCAT掉线、驱动器故障 | ClearAlarm → **必须经过 Resetting** → 重新初始化 → Idle → 才能再启动 |
| **致命报警** | 安全回路断开、急停 | ClearAlarm → Resetting → 全系统重新初始化 |

### 4.5 模式约束

| 命令 | Auto 模式 | Manual 模式 |
|------|-----------|-------------|
| Start / Reset | ✅ 允许 | ❌ 不允许 |
| Execute | ✅ 允许 | ❌ 不允许 |
| Hold / Unhold | ✅ 允许 | ❌ 不允许 |
| Suspend / Unsuspend | ✅ 允许 | ❌ 不允许 |
| Jog / PTP / Home | ❌ 不允许 | ✅ 允许 |
| Stop / Abort / ClearAlarm | ✅ 允许 | ✅ 允许 |

### 4.6 Resetting 行为

进入 Resetting 状态:
1. 停止所有运动轴
2. 清除所有 IO 输出
3. 重新初始化运动引擎 (IMotionEngine::initialize)
4. 重新加载工位配置
5. 重新回原点 (可选，根据配置)
6. 自检所有轴和IO状态
7. 全部通过 → 转换到 Idle → 等待 Start
   任一失败 → 保持 Aborted → 报告故障原因

### 4.7 StationGroupExecutor 直接包含 PackMLStateMachine

每个 `StationGroupExecutor` 直接包含 `PackMLStateMachine` 实例，工位级状态管理内聚在执行器内部：

```cpp
class StationGroupExecutor : public QObject {
    Q_OBJECT
public:
    explicit StationGroupExecutor(const QString& stationName, QObject* parent = nullptr);
    
    // PackML 状态机直接访问
    PackMLStateMachine& stateMachine() { return m_stateMachine; }
    PackMLState getState() const { return m_stateMachine.getState(); }
    bool sendCommand(PackMLCommand cmd) { return m_stateMachine.transition(cmd); }
    
    bool isExecuting() const { return m_stateMachine.isRunning(); }
    bool isInSuspendMode() const { return m_stateMachine.isSuspended(); }
    
    // 工位属性
    void setAxisReady(bool ready) { m_axisReady.store(ready); }
    bool isAxisReady() const { return m_axisReady.load(); }
    
    void setEnabled(bool enabled) { m_enabled.store(enabled); }
    bool isEnabled() const { return m_enabled.load(); }
    
    void setExecutingNodeIndex(int index) { m_executingNodeIndex.store(index); }
    int executingNodeIndex() const { return m_executingNodeIndex.load(); }
    
    void setCurrentFlowName(const QString& name) { m_currentFlowName = name; }
    QString currentFlowName() const { return m_currentFlowName; }
    
    void setAlarmCode(int code) { m_alarmCode.store(code); }
    int alarmCode() const { return m_alarmCode.load(); }
    
    // 子执行器（组合模式）
    void addChildExecutor(StationGroupExecutor* child);
    void removeChildExecutor(StationGroupExecutor* child);
    QList<StationGroupExecutor*> children() const;
    
    void startAll();      // 递归启动所有子Executor
    void stopAll();       // 递归停止所有子Executor
    void abortAll();      // 递归中止所有子Executor
    void resetAll();      // 递归复位所有子Executor

signals:
    void stateChanged(PackMLState oldState, PackMLState newState);
    void axisReadyChanged(bool ready);
    void enabledChanged(bool enabled);

private:
    QString m_stationName;
    PackMLStateMachine m_stateMachine;  // 直接包含状态机实例
    std::atomic<bool> m_axisReady{false};
    std::atomic<bool> m_enabled{false};
    std::atomic<int> m_executingNodeIndex{-1};
    std::atomic<int> m_alarmCode{0};
    QString m_currentFlowName;
    QList<StationGroupExecutor*> m_children;  // 子执行器（组合模式）
};
```

**设计优势：**
1. **内聚性**：状态机直接属于工位执行器，不需要额外的 Manager 类
2. **组合模式**：父执行器可以递归控制子执行器的状态
3. **简化架构**：减少一层间接管理，代码更清晰
4. **状态同步**：父执行器状态变化可以直接传播到子执行器

---

## 五、双通道控制架构

```
┌──────────────────────────────────────────────────────────┐
│                    命令输入层                              │
│                                                          │
│   ┌──────────────┐         ┌──────────────┐             │
│   │  触摸屏 (UI)  │         │  硬件 IO     │              │
│   │              │         │              │             │
│   │ ▶ 启动按钮   │         │ ▶ 启动按钮   │             │
│   │ ⏹ 停止按钮   │         │ ⏹ 停止按钮   │             │
│   │ ↺ 复位按钮   │         │ ↺ 复位按钮   │             │
│   │ ⚠ 急停按钮   │         │ ⚠ 急停开关   │             │
│   │ 🔔 清报警    │         │ 🔔 清报警IO  │             │
│   └──────┬───────┘         └──────┬───────┘             │
│          │                        │                      │
│          └────────┬───────────────┘                      │
│                   ↓                                      │
│          ┌────────────────┐                              │
│          │  CommandRouter │  ← 统一命令路由               │
│          │                │                              │
│          │  1. 检查模式   │  Auto模式才允许Start/Reset    │
│          │  2. 检查状态   │  当前状态是否允许该命令       │
│          │  3. 执行命令   │  转换状态机                   │
│          └────────────────┘                              │
└──────────────────────────────────────────────────────────┘
```

**CommandRouter 逻辑:**
1. 收到命令（来源=UI或IO）
2. 判断命令类型 (Start/Stop/Reset/Abort/ClearAlarm)
3. 判断当前模式 (Auto/Manual)
   - Start/Reset → 必须在 Auto 模式
   - Jog/PTP → 必须在 Manual 模式
   - Stop/Abort/ClearAlarm → 两种模式都可以
4. 判断当前状态是否允许该转换 (PackML 转换表)
5. 执行状态转换
6. 通知 StationModel → 自动刷新 UI

---

## 六、雷赛运动函数特性

### 6.1 非阻塞特性

雷赛运动控制库 (LTDMC) 的运动函数都是**非阻塞**的：

**非阻塞函数（立即返回，运动在后台执行）：**
- `dmc_pmove` - 绝对定位
- `dmc_vmove` - 连续运动
- `dmc_home_move` - 回原点
- `dmc_line_unit` - 直线插补
- `dmc_arc_move_radius_unit` - 圆弧插补

**状态查询函数（用于轮询运动是否完成）：**
- `dmc_check_done` - 检查轴是否运动完成
- `dmc_get_position` - 获取当前位置
- `dmc_read_current_speed` - 获取当前速度

### 6.2 工作流程

```cpp
// 1. 发送运动命令（非阻塞，立即返回）
dmc_pmove(cardNo, axis, targetPos, 1);

// 2. 轮询检查是否完成
while (dmc_check_done(cardNo, axis) == 0) {
    // 运动中...
    Sleep(10);
}
// 运动完成
```

### 6.3 对 FlowExecutor 的影响

由于雷赛函数是非阻塞的，FlowExecutor 必须：
1. 发送运动指令后立即返回
2. 在下一个执行周期轮询 `dmc_check_done()` 判断运动是否完成
3. 运动完成后才执行下一步骤
4. 支持超时检测（防止无限等待）

---

## 七、组件功能分析

### 7.1 core/ — 核心引擎层

| 文件 | 平台角色 | 当前状态 | 需要做什么 |
|------|---------|---------|-----------|
| StationGroupExecutor.h/cpp | 任务单元，支持组合模式，包含子Executor并行执行 | ✅ 功能完整 | 融入TaskEngine功能(触发/异常/上下文)，注册到ServiceBus |
| FlowExecutor.h | 单工位流程执行器，支持暂停/恢复/中止 | ✅ 功能完整 | 连接MotionHandlerBridge |
| FlowCompiler.h | 流程图→编译流程（拓扑排序） | ✅ 功能完整 | 连接FlowEditorWidget |
| FlowGraph.h | 流程图数据结构 | ✅ 功能完整 | 已被FlowCompiler使用 |
| TaskEngine.h/cpp | 任务逻辑调度器 | ⚠️ 与StationGroupExecutor冲突 | **功能融入StationGroupExecutor，标记废弃** |
| TaskContext.h/cpp | 任务上下文隔离 | ✅ 功能完整 | **融入StationGroupExecutor** |
| TaskEngineService.h/cpp | TaskEngine的ServiceBus包装 | ⚠️ 与StationGroupExecutor冲突 | **标记废弃** |
| TriggerManager.h/cpp | 触发源管理 | ✅ 功能完整 | **融入StationGroupExecutor** |
| StationStateManager.h/cpp | 工位级PackML状态机 | ⚠️ 将被StationGroupExecutor替代 | **废弃，状态机直接放入StationGroupExecutor** |
| SystemStateManager.h/cpp | 系统级PackML状态机 | ✅ 功能完整 | 需注册到ServiceBus |
| PackMLStateMachine.h | PackML状态/命令/转换定义 | ✅ 功能完整 | 被StationGroupExecutor直接使用 |
| AtomicChannelTable.h | 工位间无锁数据通信 | ✅ 功能完整 | 被StationGroupExecutor使用 |
| SPSCRingBuffer.h | 单生产者单消费者环形缓冲 | ✅ 功能完整 | 被OscilloscopeManager使用 |
| FixedParamTable.h | 固定大小参数表 | ✅ 功能完整 | 被VariableResolver使用 |
| ConfigLoader.h/cpp | JSON配置加载器 | ✅ 功能完整 | 需在Application::init中调用 |
| VariableResolver.h/cpp | 变量解析引擎 | ✅ 功能完整 | 被FlowExecutor使用 |
| RecipeManager.h | 配方管理 | ✅ 功能完整 | 被StationGroupExecutor使用 |
| AlarmManager.h | 告警管理 | ✅ 功能完整 | 需注册到ServiceBus |
| AlarmDefs.h | 告警定义 | ✅ 功能完整 | 被AlarmManager使用 |
| MotionHandlerBridge.h | IMotionEngine→FlowExecutor桥接 | ✅ 功能完整 | 需在Application中创建并注入 |
| PluginManager.h/cpp | 运动引擎插件加载 | ✅ 功能完整 | 需注册到ServiceBus |
| SimulationEngine.h/cpp | 仿真运动引擎 | ✅ 功能完整 | 作为IMotionEngine默认实现 |
| OscilloscopeManager.h/cpp | 示波器数据管理 | ✅ 功能完整 | 被OscilloscopeWidget使用 |
| TrajectoryPlanner.h/cpp | 七段速轨迹规划 | ✅ 功能完整 | 被SimulationEngine使用 |
| StationDef.h | 工位/工位组定义结构体 | ✅ 功能完整 | 被ConfigLoader使用 |
| StepAction.h | 步骤动作定义 | ✅ 功能完整 | 被StepManager使用 |
| StepManager.h/cpp | 步骤管理器 | ✅ 功能完整 | 插件化步骤执行 |
| StepSequenceManager.h/cpp | 步骤序列管理器 | ✅ 功能完整 | 旧版步骤序列管理 |
| FlowSerializer.h | 流程序列化 | ✅ 功能完整 | 流程保存/加载 |
| SystemState.h | 系统状态定义 | ✅ 功能完整 | 被SystemStateManager使用 |

### 7.2 framework/ — 框架层

| 文件 | 平台角色 | 当前状态 | 需要做什么 |
|------|---------|---------|-----------|
| Application.h/cpp | 服务提供者，管理生命周期 | ⚠️ 存在但未被main.cpp使用 | 重构为服务提供者模式，MainWindow调用init |
| ServiceBus.h/cpp | 服务注册与获取（DI容器） | ✅ 功能完整 | Application::init中注册所有服务 |
| ThreadManager.h | 线程池管理 | ✅ 功能完整 | Application::init中初始化 |
| DataFlowManager.h | 数据流管理 | ⚠️ 空壳 | 需要实现 |
| LogManager.h | 日志管理器包装 | ⚠️ 与LogHandler重复 | 统一为LogManager或删除 |
| MVCManager.h/cpp | MVC三元组生命周期管理 | ⚠️ 存在但未被使用 | 需注册MVC三元组 |
| BaseModel.h/cpp | 模型基类 | ⚠️ 存在但无子类 | 需创建StationModel子类 |
| BaseView.h/cpp | 视图基类 | ⚠️ 存在但无子类 | 需创建StationDashboardWidget子类 |
| BaseController.h/cpp | 控制器基类 | ⚠️ 存在但无子类 | 需创建StationController子类 |
| LegacyComponentAdapter.h/cpp | 旧组件桥接 | ⚠️ 存在但未被使用 | Application::init中初始化 |
| **CommandRouter.h/cpp** | **统一命令路由(UI+IO)** | **❌ 不存在** | **需要新建** |

### 7.3 ui/ — 界面层

| 文件 | 平台角色 | 当前状态 | 需要做什么 |
|------|---------|---------|-----------|
| FlowEditorWidget.h/cpp | 流程编辑器 | ✅ 功能完整 | 连接FlowCompiler→FlowExecutor |
| StationDashboardWidget.h | 工位仪表板 | ⚠️ 仅头文件 | **需实现（动态参数+状态+控制）** |
| StatusManagerWidget.h/cpp | 系统状态显示 | ✅ 功能完整 | 从ServiceBus获取SystemStateManager |
| AlarmPanelWidget.h | 报警面板 | ⚠️ 仅头文件 | 需实现 |
| OscilloscopeWidget.h/cpp | 示波器 | ✅ 功能完整 | 已连接OscilloscopeManager |
| StepQueueWidget.h/cpp | 步骤队列 | ✅ 功能完整 | 需连接FlowExecutor |
| DebugTerminal.h/cpp | 调试终端 | ✅ 功能完整 | 独立功能 |
| RecipeEditorWidget.h | 配方编辑器 | ⚠️ 仅头文件 | 需实现 |
| RunControlPanel.h | 运行控制面板 | ⚠️ 仅头文件 | 需实现 |
| StationConfigDialog.h | 工位配置对话框 | ⚠️ 仅头文件 | 需实现 |

---

## 八、当前断线分析

| # | 断线 | 当前状态 | 目标状态 |
|---|------|---------|---------|
| 1 | main.cpp → Application | main.cpp 直接创建 MainWindow | MainWindow 调用 Application::getInstance()->init() |
| 2 | Application → ServiceBus | ServiceBus 空 | Application::init() 注册所有核心服务 |
| 3 | Application → StationGroupExecutor | 未被管理 | Application::init() 创建并配置 |
| 4 | StationGroupExecutor 组合模式 | 无子Executor | 支持 QList<StationGroupExecutor*> m_children |
| 5 | TaskEngine 功能融入 | TaskEngine 独立存在 | 触发/异常/上下文融入 StationGroupExecutor |
| 6 | FlowEditor → FlowCompiler → FlowExecutor | 导出JSON但未连接编译执行 | FlowEditor → compile → loadFlowForStation → start |
| 7 | MainWindow → ServiceBus | MainWindow 直接创建组件 | MainWindow 从 ServiceBus 获取服务 |
| 8 | MVCManager → 三元组 | 无三元组注册 | 注册 StationModel/StationDashboardWidget/StationController |
| 9 | TriggerManager → IO | 未连接实际IO | 连接IO信号到 TriggerManager |
| 10 | 报警传播链 | 无完整链路 | FlowExecutor异常→StationGroupExecutor→SystemStateManager→UI |
| 11 | CommandRouter | 不存在 | 新建：统一UI+IO命令，检查模式/状态后执行 |

---

## 九、重构方案（从系统级到具体层）

### 阶段 0: 应用启动和生命周期管理 (系统级 - P0)

**目标:** 建立应用启动链路，MainWindow 调用 Application::getInstance()->init()，Application 初始化所有服务并注册到 ServiceBus

**依赖:** 无（最底层基础）

**当前状态:**
- main.cpp 直接创建 MainWindow，没有调用 Application
- MainWindow 直接创建所有组件，直接注册到 ServiceBus
- Application 存在但未被使用

**需要做什么:**
1. 修改 main.cpp 保持简单（只创建 MainWindow）
2. 修改 MainWindow 构造函数调用 Application::getInstance()->init()
3. 完善 Application::init() 初始化所有核心组件
4. MainWindow 从 ServiceBus 获取服务，不再直接创建

**main.cpp:**
```cpp
int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainWindow w;
    w.show();
    return a.exec();
}
```

**MainWindow 构造函数:**
```cpp
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    
    // 初始化 Application（服务提供者）
    Application* app = Application::getInstance(qApp);
    if (!app->init("config.json")) {
        QMessageBox::critical(this, "Init Failed", "Application initialization failed.");
        return;
    }
    
    // 从 ServiceBus 获取服务
    auto& bus = ServiceBus::instance();
    auto* executor = bus.getService<StationGroupExecutor>("StationGroupExecutor");
    auto* stateMgr = bus.getService<SystemStateManager>("SystemStateManager");
    // ...
}
```

**Application::init():**
```cpp
bool Application::init(const QString& configFile)
{
    // 1. 初始化日志
    LogHandler::getInstance()->start();
    
    // 2. 初始化配置
    m_configManager = std::make_unique<ConfigManager>();
    m_configManager->init(configFile);
    
    // 3. 初始化线程管理
    m_threadManager = std::make_unique<ThreadManager>();
    m_threadManager->init();
    
    // 4. 加载运动引擎插件
    auto* pluginMgr = &PluginManager::instance();
    IMotionEngine* engine = pluginMgr->loadEngine(m_configManager->enginePath());
    
    // 5. 创建 StationGroupExecutor (任务单元)
    ConfigLoader loader;
    m_stationGroupExecutor = loader.loadStationGroup(configFile);
    
    // 6. 创建 MotionHandlerBridge
    m_motionBridge = new MotionHandlerBridge(engine, m_stationGroupExecutor->alarmManager(), this);
    
    // 7. 创建 CommandRouter
    m_commandRouter = new CommandRouter(this);
    
    // 8. 注册所有服务到 ServiceBus
    auto& bus = ServiceBus::instance();
    bus.registerService("MotionEngine", engine);
    bus.registerService("StationGroupExecutor", m_stationGroupExecutor);
    bus.registerService("SystemStateManager", &SystemStateManager::instance());
    bus.registerService("AlarmManager", m_stationGroupExecutor->alarmManager());
    bus.registerService("PluginManager", pluginMgr);
    bus.registerService("MotionHandlerBridge", m_motionBridge);
    bus.registerService("CommandRouter", m_commandRouter);
    
    // 9. 初始化 MVC 框架
    auto* mvcMgr = MVCManager::getInstance();
    mvcMgr->init();
    
    m_initialized = true;
    emit initialized();
    return true;
}
```

---

### 阶段 1: 系统级状态机 (系统级 - P0)

**目标:** SystemStateManager 管理全局 PackML 状态，支持 Auto/Manual 模式切换

**依赖:** 阶段 0（Application 服务提供者化）

**当前状态:** SystemStateManager 功能完整，但 MainWindow 没有使用

**需要做什么:**
1. SystemStateManager 注册到 ServiceBus（阶段 0 已完成）
2. MainWindow 从 ServiceBus 获取 SystemStateManager
3. UI 显示系统状态和模式
4. 实现模式切换逻辑（Auto/Manual）

---

### 阶段 2: 命令路由 (系统级 - P1)

**目标:** CommandRouter 统一路由 UI 和 IO 命令，检查模式和状态后执行

**依赖:** 阶段 1（系统级状态机）

**当前状态:** CommandRouter 不存在，需要新建

**需要做什么:**
1. 新建 CommandRouter 类
2. 实现命令路由逻辑（检查模式、检查状态、执行命令）
3. UI 按钮连接到 CommandRouter
4. IO 信号连接到 CommandRouter

```cpp
class CommandRouter : public QObject {
    Q_OBJECT
public:
    void routeCommand(const QString& source, const QString& command, const QVariantMap& params);
    
private:
    bool checkMode(const QString& command) const;
    bool checkState(const QString& command) const;
};
```

---

### 阶段 3: 工位执行器组合模式 (核心引擎层 - P1)

**目标:** StationGroupExecutor 支持组合模式，子 Executor 并行执行

**依赖:** 阶段 0（Application 服务提供者化）

**当前状态:** StationGroupExecutor 功能完整，但无子 Executor 支持

**需要做什么:**
1. 添加 `QList<StationGroupExecutor*> m_children` 成员
2. 实现 addChildExecutor/removeChildExecutor 方法
3. 实现 startAll/stopAll/abortAll/resetAll 递归方法
4. 融入 TaskEngine 功能（触发管理、异常策略、上下文隔离）
5. 直接包含 PackMLStateMachine 实例

```cpp
class StationGroupExecutor : public QObject {
    // ...
    void addChildExecutor(StationGroupExecutor* child);
    void removeChildExecutor(StationGroupExecutor* child);
    QList<StationGroupExecutor*> children() const;
    
    void startAll();      // 递归启动所有子Executor
    void stopAll();       // 递归停止所有子Executor
    void abortAll();      // 递归中止所有子Executor
    void resetAll();      // 递归复位所有子Executor
    
private:
    PackMLStateMachine m_stateMachine;  // 直接包含状态机
    QList<StationGroupExecutor*> m_children;
    TriggerManager* m_triggerMgr;      // 融入TaskEngine的触发管理
    ExceptionPolicy m_exceptionPolicy;  // 融入TaskEngine的异常策略
    TaskContext* m_taskContext;         // 融入TaskEngine的上下文隔离
};
```

---

### 阶段 4: 报警传播链 (核心引擎层 - P1)

**目标:** 实现完整报警链路 FlowExecutor → StationGroupExecutor → SystemStateManager → UI

**依赖:** 阶段 3（工位执行器组合模式）

**当前状态:** 无完整报警链路

**需要做什么:**
1. FlowExecutor 执行异常发出信号
2. StationGroupExecutor 收到异常 → 工位状态变更 → 报警
3. SystemStateManager 收到系统级报警 → 系统状态变更
4. UI 自动刷新显示报警信息

```cpp
// FlowExecutor 执行异常
emit flowCompleted(false, "ABS move failed: axis alarm");

// StationGroupExecutor 收到异常
void StationGroupExecutor::onFlowError(const QString& error)
{
    m_alarmMgr->raiseAlarm(AlarmLevel::Error, error);
    sendCommand(PackMLCommand::Abort);
    
    // 通知 SystemStateManager
    SystemStateManager::instance().abort();
}

// SystemStateManager 状态变更 → UI 自动刷新
```

---

### 阶段 5: 流程编译执行链路 (核心引擎层 - P1)

**目标:** FlowEditor → FlowCompiler → FlowExecutor 完整链路

**依赖:** 阶段 3（工位执行器组合模式）

**当前状态:** FlowEditorWidget 功能完整，但流程未连接到执行器

**需要做什么:**
1. FlowEditorWidget 导出 JSON
2. FlowCompiler 编译 JSON → CompiledFlow
3. StationGroupExecutor 加载 CompiledFlow
4. StationGroupExecutor 启动执行

```cpp
void FlowEditorWidget::onCompileAndRun()
{
    QJsonObject graphJson = exportToJson();
    FlowGraphData graph = FlowSerializer::fromJson(graphJson);
    CompiledFlow flow = FlowCompiler::compile(graph);
    
    auto* executor = ServiceBus::instance().getService<StationGroupExecutor>("StationGroupExecutor");
    executor->loadFlowForStation(currentStationName(), flow);
    executor->startStation(currentStationName());
}
```

---

### 阶段 6: 多工位流程编辑器 (UI 层 - P2)

**目标:** 实现方案 C — 左侧树形结构表达工位层级和并行关系，右侧 FlowNodeEditor 编辑对应流程

**依赖:** 阶段 5（流程编译执行链路）- 因为编辑器需要知道如何保存和加载流程

**当前状态:** FlowEditorWidget 使用 Tab 切换，无法表达工位层级和并行关系

**需要做什么:**
1. 创建 FlowTreeNode 数据模型
2. 创建 StationTreeWidget 树形控件
3. 修改 FlowEditorWidget 集成树形控件和流程编辑器
4. 实现 JSON 导入/导出
5. 实现右键菜单（添加/删除节点）
6. 实现节点选择联动

**UI 布局:**
```
┌──────────────────────────────────────────────────────────────┐
│  [工具栏] ▶ ⏹ ↺  |  编译并运行  |  保存  |  加载            │
├──────────────┬───────────────────────────────────────────────┤
│  工位树       │  流程编辑器 (FlowScene/FlowView)              │
│              │                                               │
│ ▼ MainGroup  │  ┌──────────┐    ┌──────────┐               │
│   ├─取料工位  │  │Cylinder  │───→│VacuumOn  │               │
│   │  ├─主流程 │  │  Down    │    └──────────┘               │
│   │  ├─视觉  │  └──────────┘                                 │
│   │  └─传感器│                                               │
│   ├─装配工位  │                                               │
│   │  └─主流程 │                                               │
│   └─检测工位  │                                               │
│              │                                               │
│ [+ 添加工位]  │                                               │
└──────────────┴───────────────────────────────────────────────┘
```

---

### 阶段 7: MVC 具体子类 (UI 层 - P2)

**目标:** 创建 StationModel、StationDashboardWidget、StationController

**依赖:** 阶段 4（报警传播链）- 因为 Model 需要封装状态和报警

**当前状态:** BaseModel/BaseView/BaseController 存在但无子类

**需要做什么:**
1. 创建 StationModel 封装 StationGroupExecutor 和 FixedParamTable
2. 创建 StationDashboardWidget 动态生成界面
3. 创建 StationController 翻译操作员意图

```
StationModel ← BaseModel
  - 封装 StationGroupExecutor (状态)
  - 封装 FixedParamTable (参数)
  - 数据变更通知 → View 自动更新

StationDashboardWidget ← BaseView
  - 根据当前工位动态生成界面
  - 参数设置区 + 状态显示区 + 逻辑交互区
  - 数据绑定：Model 变了界面自动刷新
  - 输入绑定：界面改了自动写回 Model

StationController ← BaseController
  - 翻译操作员意图 → Model 操作
  - start/pause/resume/stop/abort/home/jog
  - 权限验证（执行中禁止手动操作）
```

---

### 阶段 8: 工位仪表板 (UI 层 - P2)

**目标:** 实现动态参数+状态+控制的工位仪表板

**依赖:** 阶段 7（MVC 具体子类）

**当前状态:** StationDashboardWidget 仅头文件

**需要做什么:**
1. 实现 StationDashboardWidget 界面
2. 实现数据绑定（Model → View 自动更新）
3. 实现输入绑定（View → Model 自动写回）
4. 实现动态参数生成（根据工位配置）

---

### 阶段 9: DataFlowManager 充实 (扩展层 - P3)

**目标:** 实现数据流管理

**依赖:** 无（可选，最后开发）

**当前状态:** DataFlowManager 空壳

**需要做什么:**
1. 实现数据流管理逻辑
2. 连接 AtomicChannelTable
3. 实现数据订阅/发布

---

## 十、重构优先级

| 优先级 | 阶段 | 层级 | 工作量 | 影响 | 依赖 |
|--------|------|------|--------|------|------|
| P0 | 阶段 0: 应用启动和生命周期管理 | 系统级 | 中 | 整个平台的基础 | 无 |
| P0 | 阶段 1: 系统级状态机 | 系统级 | 小 | 全局状态管理 | 阶段 0 |
| P1 | 阶段 2: 命令路由 | 系统级 | 中 | 双通道控制 | 阶段 1 |
| P1 | 阶段 3: 工位执行器组合模式 | 核心引擎层 | 中 | 多工位并行 | 阶段 0 |
| P1 | 阶段 4: 报警传播链 | 核心引擎层 | 中 | 安全核心 | 阶段 3 |
| P1 | 阶段 5: 流程编译执行链路 | 核心引擎层 | 中 | 核心功能闭环 | 阶段 3 |
| P2 | 阶段 6: 多工位流程编辑器 | UI 层 | 大 | 多工位可视化配置 | 阶段 5 |
| P2 | 阶段 7: MVC 具体子类 | UI 层 | 大 | 平台扩展性 | 阶段 4 |
| P2 | 阶段 8: 工位仪表板 | UI 层 | 大 | 操作员界面 | 阶段 7 |
| P3 | 阶段 9: DataFlowManager 充实 | 扩展层 | 中 | 数据流管理 | 无 |

**开发顺序说明:**
1. **阶段 0-2** 是系统级基础，必须先完成
2. **阶段 3-5** 是核心引擎层，系统级就绪后并行开发
3. **阶段 6-8** 是 UI 层，核心引擎就绪后开发
4. **阶段 9** 是扩展层，可选最后开发

---

## 十一、当前代码状态 vs 目标架构对比

### 11.1 核心组件状态对比

| 组件 | 当前代码状态 | 目标架构 | 差距分析 |
|------|------------|---------|---------|
| **StationGroupExecutor** | 通过 `StationStateManager` 间接管理状态<br>• `QMap<QString, StationStateManager*> m_stationManagers`<br>• 每个工位有独立的状态管理器<br>• 不支持子执行器 | 直接包含 `PackMLStateMachine`<br>• 支持组合模式<br>• `QList<StationGroupExecutor*> m_children`<br>• 递归控制子执行器 | **大差距**<br>• 需要重构状态管理方式<br>• 需要添加组合模式支持<br>• 需要融入 TaskEngine 功能 |
| **StationStateManager** | 功能完整<br>• 包含 `PackMLStateMachine m_stateMachine`<br>• 管理工位状态、报警、轴就绪等 | **废弃**<br>• 功能直接融入 `StationGroupExecutor` | **需要废弃**<br>• 将状态机直接放入 StationGroupExecutor<br>• 减少一层间接管理 |
| **TaskEngine** | 独立存在<br>• 任务调度逻辑<br>• 触发管理<br>• 异常策略 | **废弃**<br>• 功能融入 `StationGroupExecutor` | **需要废弃**<br>• 触发管理融入 StationGroupExecutor<br>• 异常策略融入 StationGroupExecutor |
| **TaskEngineService** | 独立存在<br>• TaskEngine 的 ServiceBus 包装 | **废弃** | **需要废弃** |
| **CommandRouter** | **不存在** | 统一路由 UI+IO 命令<br>• 检查模式<br>• 检查状态<br>• 执行命令 | **需要新建** |
| **Application** | 存在但未被使用<br>• main.cpp 直接创建 MainWindow<br>• MainWindow 直接创建组件 | MainWindow 调用 `Application::init()`<br>• Application 注册所有服务到 ServiceBus<br>• MainWindow 从 ServiceBus 获取服务 | **需要重构**<br>• 修改 main.cpp<br>• 修改 MainWindow 构造函数<br>• 完善 Application::init() |
| **SystemStateManager** | 功能完整<br>• 单例模式<br>• 包含 `PackMLStateMachine`<br>• 管理全局状态和模式 | 保持不变<br>• 注册到 ServiceBus<br>• 被 CommandRouter 使用 | **小差距**<br>• 需要注册到 ServiceBus<br>• 需要被其他组件使用 |
| **FlowEditorWidget** | 功能完整<br>• 导出 JSON<br>• 但未连接编译执行 | 连接 FlowCompiler → FlowExecutor<br>• 编译并运行流程 | **需要连接**<br>• 添加编译运行按钮<br>• 连接执行链路 |
| **MVC 框架** | 基类存在但无子类<br>• BaseModel/BaseView/BaseController<br>• MVCManager 存在但未使用 | 创建具体子类<br>• StationModel<br>• StationDashboardWidget<br>• StationController | **需要实现**<br>• 创建 MVC 具体子类<br>• 注册到 MVCManager |

### 11.2 断线分析

| # | 断线 | 当前状态 | 目标状态 | 优先级 |
|---|------|---------|---------|--------|
| 1 | main.cpp → Application | main.cpp 直接创建 MainWindow，未调用 Application | MainWindow 调用 `Application::getInstance()->init()` | P0 |
| 2 | Application → ServiceBus | ServiceBus 存在但 Application 未注册服务 | `Application::init()` 注册所有核心服务 | P0 |
| 3 | StationGroupExecutor 状态管理 | 通过 StationStateManager 间接管理 | 直接包含 PackMLStateMachine | P1 |
| 4 | StationGroupExecutor 组合模式 | 不支持子执行器 | 支持 `QList<StationGroupExecutor*> m_children` | P1 |
| 5 | TaskEngine 功能融入 | TaskEngine 独立存在 | 触发/异常/上下文融入 StationGroupExecutor | P1 |
| 6 | FlowEditor → FlowCompiler → FlowExecutor | 导出 JSON 但未连接编译执行 | FlowEditor → compile → loadFlowForStation → start | P1 |
| 7 | MainWindow → ServiceBus | MainWindow 直接创建组件 | MainWindow 从 ServiceBus 获取服务 | P0 |
| 8 | CommandRouter | 不存在 | 新建：统一 UI+IO 命令，检查模式/状态后执行 | P1 |
| 9 | 报警传播链 | 无完整链路 | FlowExecutor 异常 → StationGroupExecutor → SystemStateManager → UI | P1 |
| 10 | MVC 三元组 | 无具体子类 | 注册 StationModel/StationDashboardWidget/StationController | P2 |

### 11.3 重构实施计划

#### 阶段 0: 应用启动和生命周期管理 (P0)

**修改文件:**
1. `main.cpp` - 保持简单，只创建 MainWindow
2. `MainWindow` 构造函数 - 调用 `Application::getInstance()->init()`
3. `Application::init()` - 初始化所有核心组件并注册到 ServiceBus

**预期效果:**
- 建立清晰的应用启动链路
- 所有核心服务通过 ServiceBus 管理
- MainWindow 从 ServiceBus 获取服务

#### 阶段 1: 系统级状态机 (P0)

**修改文件:**
1. `SystemStateManager` - 注册到 ServiceBus
2. `MainWindow` - 显示系统状态和模式

**预期效果:**
- 系统级状态机管理全局模式 (Auto/Manual)
- UI 显示系统状态

#### 阶段 2: 命令路由 (P1)

**新建文件:**
1. `core/CommandRouter.h`
2. `core/CommandRouter.cpp`

**修改文件:**
1. `MainWindow` - UI 按钮连接到 CommandRouter
2. `Application::init()` - 创建并注册 CommandRouter

**预期效果:**
- 统一路由 UI 和 IO 命令
- 检查模式和状态后执行

#### 阶段 3: 工位执行器重构 (P1)

**修改文件:**
1. `core/StationGroupExecutor.h` - 添加组合模式支持
2. `core/StationGroupExecutor.cpp` - 重构状态管理

**废弃文件:**
1. `core/StationStateManager.h/cpp` - 标记废弃
2. `core/TaskEngine.h/cpp` - 标记废弃
3. `core/TaskEngineService.h/cpp` - 标记废弃

**预期效果:**
- StationGroupExecutor 直接包含 PackMLStateMachine
- 支持组合模式，子执行器并行执行
- TaskEngine 功能融入 StationGroupExecutor

#### 阶段 4: 报警传播链 (P1) ✅ 已完成

**修改文件:**
1. `FlowExecutor.h` - 添加 `alarmRaised` 信号，移除 StationStateManager 依赖
2. `StationGroupExecutor.h/cpp` - 添加 `handleStationAlarm` 和 `clearStationAlarm` 方法
3. `SystemStateManager.h/cpp` - 添加 `onStationAlarm` 和 `onStationAlarmCleared` 槽函数
4. `Application.cpp` - 连接报警传播链

**预期效果:**
- 完整的报警传播链路: FlowExecutor → StationGroupExecutor → SystemStateManager → UI
- 根据报警级别自动触发 Stop/Abort 状态转换
- UI 自动显示报警信息

#### 阶段 5: 流程编译执行链路 (P1) ✅ 已完成

**修改文件:**
1. `FlowEditorWidget.h` - 添加编译运行按钮和方法声明
2. `FlowEditorWidget.cpp` - 实现 compileAll() 和 compileAndRun() 方法
3. 添加 `extractFlowGraphFromScene()` 辅助函数

**预期效果:**
- FlowEditor → FlowCompiler → FlowExecutor 完整链路
- 一键编译并运行流程
- 支持多工位同时编译

#### 阶段 6: 多工位流程编辑器 (P2) ✅ 已完成

**新建文件:**
1. `ui/StationTreeWidget.h/cpp` - 树形结构控件
2. `ui/MultiStationFlowEditor.h/cpp` - 多工位流程编辑器

**预期效果:**
- 左侧树形结构表达工位层级和并行关系
- 右侧 FlowNodeEditor 编辑对应流程
- 支持工位组、工位、并行任务的层级管理

#### 阶段 7: MVC 具体子类 (P2) ✅ 已完成

**新建文件:**
1. `framework/MVC/StationModel.h/cpp` - 工位数据模型
2. `framework/MVC/StationController.h/cpp` - 工位控制器

**预期效果:**
- StationModel 管理工位状态、参数、报警
- StationController 连接 UI 和 Executor
- 支持动态参数注册和绑定

#### 阶段 8: 工位仪表板 (P2) ✅ 已完成

**新建文件:**
1. `ui/StationDashboardWidget.h/cpp` - 工位仪表板界面

**预期效果:**
- 控制面板（Start/Stop/Abort/Reset/ClearAlarm）
- 状态面板（工位名称、状态、轴就绪、使能、当前步骤）
- 参数面板（动态生成参数编辑器）
- 报警面板（报警代码、消息、严重级别）

#### 阶段 9: 编译验证和错误修复 ✅ 已完成

**修复的编译错误:**
1. `StationParamDef` 重复定义 - 统一使用 core/StationDef.h 中的定义
2. `StationModel` 参数类型不匹配 - 将 m_paramValues 改为 QMap<QString, QVariant>
3. `StationController::paramChanged` 信号参数不匹配 - 改为 QVariant 类型
4. `AlarmManager::clearAll()` 不存在 - 改为遍历 activeAlarms() 逐个清除
5. `StationDashboardWidget` 信号槽参数不匹配 - 更新 paramValueChanged 信号为 QVariant
6. `RunControlPanel` 使用已废弃的 StationStateManager - 改为直接使用 StationGroupExecutor
7. `PackMLStateMachine::stateToString` 非静态方法 - 创建临时实例调用
8. `StationTreeWidget::findNodeById` 重复定义和访问权限问题 - 移到 public 部分

**编译状态:**
- ✅ 所有 C++ 代码编译通过
- ⚠️ 链接阶段有雷赛运动库 (LTDMC) 未定义引用错误（项目原有问题，非新增代码导致）

#### 阶段 6-9: UI 层和扩展层 (P2-P3)

**待后续实施**

---

## 十二、架构决策记录

### 12.1 为什么 StationGroupExecutor 直接包含 PackMLStateMachine？

**决策:** 每个 StationGroupExecutor 直接包含 `PackMLStateMachine m_stateMachine` 实例，不再通过 StationStateManager 间接管理。

**理由:**
1. **内聚性:** 状态机直接属于工位执行器，不需要额外的 Manager 类
2. **组合模式:** 父执行器可以递归控制子执行器的状态
3. **简化架构:** 减少一层间接管理，代码更清晰
4. **状态同步:** 父执行器状态变化可以直接传播到子执行器

**影响:**
- StationStateManager 标记为废弃
- 需要重构 StationGroupExecutor 的状态管理方式

### 12.2 为什么 TaskEngine 功能融入 StationGroupExecutor？

**决策:** TaskEngine 的触发管理、异常策略、上下文隔离功能融入 StationGroupExecutor，TaskEngine 标记为废弃。

**理由:**
1. **避免冲突:** StationGroupExecutor 和 TaskEngine 都是任务单元，功能重叠
2. **单一职责:** StationGroupExecutor 作为任务单元，应该包含所有任务相关功能
3. **简化架构:** 减少组件数量，降低复杂度

**影响:**
- TaskEngine/TaskEngineService 标记为废弃
- StationGroupExecutor 需要添加触发管理、异常策略、上下文隔离功能

### 12.3 为什么需要 CommandRouter？

**决策:** 新建 CommandRouter 类，统一路由 UI 和 IO 命令。

**理由:**
1. **双通道控制:** UI 和硬件 IO 都可以发送命令，需要统一路由
2. **模式检查:** Start/Reset 必须在 Auto 模式，Jog/PTP 必须在 Manual 模式
3. **状态检查:** 当前状态必须允许该命令转换
4. **安全性:** 防止非法命令导致系统异常

**影响:**
- 需要新建 CommandRouter 类
- UI 按钮和 IO 信号都连接到 CommandRouter

### 12.4 为什么采用分层线程模型？

**决策:** 采用分层线程模型，Layer 0-4 分别管理不同层级的线程。

**理由:**
1. **实时性:** Layer 0 (IgH EtherCAT) 需要独占核心，固定周期执行
2. **确定性:** Layer 1 (运动控制) 需要低延迟，确定性响应
3. **动态扩展:** Layer 2 (工位执行器池) 支持工位数动态扩展
4. **资源隔离:** 不同层级线程绑定不同核心，避免干扰

**影响:**
- 需要实现 StationExecutorPool 类
- 工位执行函数必须是非阻塞的

### 12.5 为什么采用树形结构 + FlowNodeEditor 实现多工位编辑器？

**决策:** 左侧树形结构表达工位层级和并行关系，右侧 FlowNodeEditor 编辑对应流程。

**理由:**
1. **层级表达:** 树形结构可以清晰表达工位组和工位的层级关系
2. **并行关系:** 树形结构可以表达工位内的并行任务
3. **可视化:** FlowNodeEditor 提供直观的流程编辑界面
4. **联动:** 选择树节点自动切换右侧流程编辑器

**影响:**
- 需要创建 FlowTreeNode 数据模型
- 需要创建 StationTreeWidget 树形控件
- 需要修改 FlowEditorWidget 集成树形控件

---

## 十三、待确认事项

### 13.1 StationStateManager 废弃策略

**问题:** StationStateManager 当前被 StationGroupExecutor 使用，废弃后如何迁移？

**建议方案:**
1. 保留 StationStateManager 作为兼容层，标记为 `[[deprecated]]`
2. 新功能直接使用 StationGroupExecutor 的状态管理
3. 逐步迁移现有代码

### 13.2 TaskEngine 废弃策略

**问题:** TaskEngine 当前是否有其他组件依赖？

**建议方案:**
1. 检查 TaskEngine 的依赖关系
2. 如果有依赖，保留作为兼容层
3. 如果没有依赖，直接删除

### 13.3 CommandRouter 实现细节

**问题:** CommandRouter 如何区分 UI 和 IO 命令来源？

**建议方案:**
1. 命令携带来源标识 (source="ui" 或 source="io")
2. CommandRouter 根据来源进行不同的权限检查
3. UI 命令可能需要额外的用户权限验证

### 13.4 报警分级实现

**问题:** 如何实现普通/严重/致命三级报警？

**建议方案:**
1. AlarmDefs.h 中定义报警级别枚举
2. FlowExecutor 抛出异常时携带报警级别
3. StationGroupExecutor 根据级别决定恢复流程
4. 严重/致命报警必须经过 Resetting 重新初始化

---

## 十四、项目文件清单

### 14.1 核心引擎层 (core/)

| 文件 | 状态 | 说明 |
|------|------|------|
| StationGroupExecutor.h/cpp | ✅ 已完成 | 组合模式，直接包含状态机 |
| StationStateManager.h/cpp | ⚠️ 废弃 | 功能融入 StationGroupExecutor |
| SystemStateManager.h/cpp | ✅ 完整 | 系统级状态机 |
| PackMLStateMachine.h | ✅ 完整 | PackML 状态/命令/转换定义 |
| FlowExecutor.h/cpp | ✅ 完整 | 单工位流程执行器 |
| FlowCompiler.h/cpp | ✅ 完整 | 流程图编译器 |
| FlowGraph.h | ✅ 完整 | 流程图数据结构 |
| FlowSerializer.h/cpp | ✅ 完整 | 流程序列化 |
| TaskEngine.h/cpp | ⚠️ 废弃 | 功能融入 StationGroupExecutor |
| TaskEngineService.h/cpp | ⚠️ 废弃 | TaskEngine 的 ServiceBus 包装 |
| TaskContext.h/cpp | ✅ 完整 | 融入 StationGroupExecutor |
| TriggerManager.h/cpp | ✅ 完整 | 融入 StationGroupExecutor |
| AlarmManager.h/cpp | ✅ 完整 | 报警管理 |
| AlarmDefs.h | ✅ 完整 | 报警定义 |
| RecipeManager.h/cpp | ✅ 完整 | 配方管理 |
| MotionHandlerBridge.h/cpp | ✅ 完整 | IMotionEngine 桥接 |
| PluginManager.h/cpp | ✅ 完整 | 插件加载器 |
| SimulationEngine.h/cpp | ✅ 完整 | 仿真运动引擎 |
| OscilloscopeManager.h/cpp | ✅ 完整 | 示波器数据管理 |
| TrajectoryPlanner.h/cpp | ✅ 完整 | 七段速轨迹规划 |
| AtomicChannelTable.h | ✅ 完整 | 工位间无锁通信 |
| SPSCRingBuffer.h | ✅ 完整 | 环形缓冲 |
| FixedParamTable.h | ✅ 完整 | 固定参数表 |
| VariableResolver.h/cpp | ✅ 完整 | 变量解析引擎 |
| ConfigLoader.h/cpp | ✅ 完整 | JSON 配置加载器 |
| StationDef.h | ✅ 完整 | 工位定义结构体 |
| StepAction.h | ✅ 完整 | 步骤动作定义 |
| StepManager.h/cpp | ✅ 完整 | 步骤管理器 |
| StepSequenceManager.h/cpp | ✅ 完整 | 旧版步骤序列管理 |
| SystemState.h | ✅ 完整 | 系统状态定义 |
| CommandRouter.h/cpp | ✅ 已完成 | 统一命令路由 |

### 14.2 框架层 (framework/)

| 文件 | 状态 | 说明 |
|------|------|------|
| Application.h/cpp | ✅ 已完成 | 服务提供者模式 |
| ServiceBus.h/cpp | ✅ 完整 | 服务注册与获取 |
| ThreadManager.h | ✅ 完整 | 线程池管理 |
| DataFlowManager.h | ⚠️ 空壳 | 需要实现 |
| LogManager.h | ⚠️ 重复 | 与 LogHandler 重复 |
| MVCManager.h/cpp | ✅ 完整 | 注册 MVC 三元组 |
| BaseModel.h/cpp | ✅ 完整 | 基类实现 |
| BaseView.h/cpp | ✅ 完整 | 基类实现 |
| BaseController.h/cpp | ✅ 完整 | 基类实现 |
| StationModel.h/cpp | ✅ 已完成 | 工位数据模型 |
| StationController.h/cpp | ✅ 已完成 | 工位控制器 |
| LegacyComponentAdapter.h/cpp | ⚠️ 需使用 | 旧组件桥接 |

### 14.3 UI 层 (ui/)

| 文件 | 状态 | 说明 |
|------|------|------|
| FlowEditorWidget.h/cpp | ✅ 完整 | 已连接编译执行链路 |
| StationTreeWidget.h/cpp | ✅ 已完成 | 树形结构控件 |
| MultiStationFlowEditor.h/cpp | ✅ 已完成 | 多工位流程编辑器 |
| StationDashboardWidget.h/cpp | ✅ 已完成 | 工位仪表板界面 |
| StatusManagerWidget.h/cpp | ✅ 完整 | 系统状态显示 |
| AlarmPanelWidget.h | ⚠️ 仅头文件 | 需实现 |
| OscilloscopeWidget.h/cpp | ✅ 完整 | 示波器 |
| StepQueueWidget.h/cpp | ✅ 完整 | 步骤队列 |
| DebugTerminal.h/cpp | ✅ 完整 | 调试终端 |
| RecipeEditorWidget.h | ⚠️ 仅头文件 | 需实现 |
| RunControlPanel.h | ✅ 已完成 | 运行控制面板 |
| StationConfigDialog.h | ⚠️ 仅头文件 | 需实现 |

### 14.4 插件层 (plugins/)

| 文件 | 状态 | 说明 |
|------|------|------|
| IMotionEngine.h | ✅ 完整 | 运动引擎接口 |
| IStepSequence.h | ✅ 完整 | 步骤插件接口 |
| IStepHandler.h | ✅ 完整 | 步骤处理器接口 |
| LeadshineEthercatPlugin | ✅ 完整 | 雷赛 EtherCAT 插件 |

---

## 十五、开发规范

### 15.1 代码风格

1. **命名规范:**
   - 类名: PascalCase (如 `StationGroupExecutor`)
   - 函数名: camelCase (如 `startStation`)
   - 成员变量: m_ 前缀 + camelCase (如 `m_stationName`)
   - 常量: UPPER_SNAKE_CASE (如 `MAX_STATIONS`)

2. **文件组织:**
   - 头文件: `#ifndef` 守卫
   - 源文件: 包含对应的头文件
   - 按功能模块组织目录

3. **注释规范:**
   - 类注释: 说明类的职责和功能
   - 函数注释: 说明参数、返回值、异常
   - 关键逻辑注释: 说明为什么这样做

### 15.2 架构原则

1. **单一职责:** 每个类只负责一个功能
2. **开闭原则:** 对扩展开放，对修改关闭
3. **依赖倒置:** 依赖抽象接口，不依赖具体实现
4. **接口隔离:** 接口应该小而专注
5. **组合优于继承:** 优先使用组合而不是继承

### 15.3 测试规范

1. **单元测试:** 每个核心类应该有单元测试
2. **集成测试:** 关键链路应该有集成测试
3. **手动测试:** UI 功能需要手动测试

### 15.4 提交规范

1. **提交信息:** 使用 Conventional Commits 格式
2. **分支管理:** 功能分支开发，主分支合并
3. **代码审查:** 合并前需要代码审查

---

## 十六、设备仿真演示 (SimulationDemo)

### 16.1 仿真目标

模拟设备完整生命周期：**启动 → 运行 → 轴运动 → 停止 → 重启**，验证状态转换和运动控制逻辑。

### 16.2 仿真流程 (6 阶段)

```
Phase 1: 系统启动 (Boot)
  - SystemStateManager::transition(Enable)
  - SimulationEngine 初始化 (4轴)
  - StationGroupExecutor 创建 Station_A
  - MVC: StationModel + StationController 绑定

Phase 2: 伺服使能 & 回零 (Enable & Homing)
  - 4轴 Servo ON
  - StationGroupExecutor 设置 AxisReady=true, Enabled=true
  - 4轴 Homing → 位置归零

Phase 3: 启动流程执行 (Start & Execute)
  - SystemStateManager 设置 Auto 模式
  - StationGroupExecutor::startAll()
  - 构建 FlowGraph → FlowCompiler::compile() → CompiledFlow
  - FlowExecutor 加载流程，设置 MotionHandler/WaitHandler/IOHandler
  - FlowExecutor::start() 逐步执行

Phase 4: 停止 (Stop)
  - StationGroupExecutor::stopAll()
  - 所有轴 stop()
  - 记录停止时各轴位置

Phase 5: 重启 (Restart)
  - 检查当前 PackML 状态
  - 如果在 Stopping，先 Enable 转换
  - StationGroupExecutor::startAll()
  - 构建不同的 FlowGraph (Round 2)
  - FlowExecutor 重新执行

Phase 6: 完成 (Complete)
  - 所有轴停止
  - 输出最终状态
  - 释放资源，emit finished()
```

### 16.3 两轮运动流程

**Round 1 (Demo_Flow_Round1):**
1. MoveAbs: X轴 → 100mm (50mm/s)
2. MoveAbs: Y轴 → 50mm (30mm/s)
3. WaitTime: 500ms
4. MoveAbs: X轴 → 200mm (80mm/s)
5. IOOutput: Gripper Close
6. MoveRel: Z轴 +10mm (20mm/s)
7. MoveAbs: X轴 → 0mm (100mm/s)

**Round 2 (Demo_Flow_Round2):**
1. MoveAbs: Y轴 → 80mm (40mm/s)
2. MoveAbs: X轴 → 150mm (60mm/s)
3. IOOutput: Gripper Open
4. MoveAbs: X轴 → 0mm (100mm/s)

### 16.4 SimulationDemo 类设计

```cpp
class SimulationDemo : public QObject {
    Q_OBJECT
public:
    explicit SimulationDemo(QObject* parent = nullptr);
    void run();  // 启动仿真

signals:
    void finished();

private:
    SimulationEngine* m_engine;
    StationGroupExecutor* m_executor;
    SystemStateManager* m_systemStateMgr;
    StationModel* m_model;
    StationController* m_controller;
    QTimer* m_phaseTimer;   // 阶段间延时
    QTimer* m_statusTimer;  // 状态刷新 (200ms)
    int m_phase;            // 当前阶段
    int m_round;            // 当前轮次
};
```

### 16.5 集成方式

SimulationDemo 已集成到主项目 MainWindow 中：
- MainWindow 工具栏添加蓝色 **"仿真演示"** 按钮
- 点击按钮创建 SimulationDemo 实例并调用 run()
- 仿真完成后自动 deleteLater() 清理
- 不再使用独立的 SimulationDemo.pro 测试项目

### 16.6 相关文件

| 文件 | 说明 |
|------|------|
| core/SimulationDemo.h | 仿真演示逻辑 (header-only 类) |
| core/SimulationDemo.cpp | 空实现文件，解决 moc 链接问题 |
| mainwindow.h/cpp | 添加 on_btnSimDemo_clicked() 槽和 m_simDemo 成员 |
| Aeterna.pro | SOURCES 添加 core/SimulationDemo.cpp |
| tests/SimulationDemo.pro | 独立测试项目 (保留但不再使用) |
| tests/SimulationDemoMain.cpp | 独立测试入口 (保留但不再使用) |

---

## 十七、MVC 架构实际接入状态分析

### 17.1 当前 MVC 组件使用情况

| 组件 | SimulationDemo 中 | 主程序 UI 中 | 说明 |
|------|:---:|:---:|------|
| StationModel | ✅ 直接 new | ✅ StationDashboardWidget 通过 setStationModel() 使用 | Model 有实际使用 |
| StationController | ✅ 直接 new | ❌ **未被使用** | Controller 被绕过 |
| MVCManager | ❌ | ❌ **未被调用** | 粘合层未接入 |
| StationDashboardWidget | ❌ | ❌ 未添加到 MainWindow Tab | View 未显示 |
| FlowEditorWidget | ❌ | ✅ 直接操作 StationGroupExecutor | 绕过 MVC |

### 17.2 问题：FlowEditorWidget 绕过 MVC

当前 FlowEditorWidget 直接持有 `StationGroupExecutor*`，编译运行时直接调用：
```cpp
executor->loadFlowForStation(stationName, flow);
fe->setMotionHandler(...);
fe->start();
```
这完全绕过了 StationController，导致：
- 状态变化无法自动反映到 UI
- StationModel 不会被更新
- StationDashboardWidget 无法显示实时状态

### 17.3 正确的 MVC 数据流

```
用户点击UI按钮
    ↓
StationController::onStart()        ← 控制器接收用户操作
    ↓
StationGroupExecutor::startAll()    ← 控制器调用执行器
    ↓
Executor 发出 stateChanged 信号
    ↓
StationController 监听并更新 StationModel  ← 控制器更新模型
    ↓
StationModel 发出 stationStateChanged 信号
    ↓
StationDashboardWidget::updateView() ← 视图响应模型变化
```

### 17.4 待修复的接入点

1. **Application::init() 中通过 MVCManager 注册 MVC 三件套**
   - 创建 StationModel/StationController/StationDashboardWidget
   - 调用 MVCManager::connectMVC() 自动连接

2. **把 StationDashboardWidget 添加到 MainWindow 的 Tab 页**
   - 替代或补充现有的 StatusManagerWidget

3. **FlowEditorWidget 的编译运行操作通过 StationController 转发**
   - 不再直接操作 StationGroupExecutor
   - 通过 Controller 间接调用，确保 Model 同步更新

---

## 十八、编译环境与问题记录

### 18.1 编译环境

| 项目 | 值 |
|------|-----|
| Qt 版本 | Qt 5.14.0 |
| 编译器 | MinGW 7.3.0 64-bit |
| Qt 路径 | C:\Qt\Qt5.14.0\5.14.0\mingw73_64\ |
| MinGW 路径 | C:\Qt\Qt5.14.0\Tools\mingw730_64\ |
| 构建目录 | build-Aeterna-Desktop_Qt_5_14_0_MinGW_64_bit-Release |
| 构建配置 | Release |

### 18.2 关键编译问题与解决方案

#### 问题 1: Strawberry Perl ld.exe 冲突

**现象:** 链接时报 `undefined reference to __ZTVN10__cxxabiv120__si_class_type_infoE` 等 C++ ABI 符号错误。

**原因:** Strawberry Perl 的 `C:\Strawberry\c\bin\ld.exe` (i686 32-bit) 在 PATH 中优先于 Qt MinGW 的 ld.exe (x86_64 64-bit)，导致用 32-bit 链接器链接 64-bit 目标文件。

**解决方案:** 编译时设置 PATH，将 MinGW 路径放在最前面：
```powershell
$env:PATH = "C:\Qt\Qt5.14.0\Tools\mingw730_64\bin;C:\Qt\Qt5.14.0\5.14.0\mingw73_64\bin;C:\Windows\System32;C:\Windows"
```

#### 问题 2: Header-only Q_OBJECT 类的 moc 链接错误

**现象:** SimulationDemo.h 是纯头文件实现（header-only），moc 生成的 moc_SimulationDemo.cpp 引用 QObject 虚函数，链接时报 `undefined reference`。

**原因:** moc 生成的代码需要 QObject 虚函数的实现（event、timerEvent 等），但 header-only 类没有 .cpp 文件参与编译，moc 文件单独编译时缺少上下文。

**解决方案:** 创建一个空的 SimulationDemo.cpp 文件：
```cpp
#include "SimulationDemo.h"
```
并在 .pro 中添加到 SOURCES。

#### 问题 3: QT_CORE_LIB 未定义导致 _imp_ 前缀

**现象:** moc 生成的 .o 文件中符号带有 `__imp_` 前缀，表明编译器认为应从 DLL 导入，但链接的是静态库 .a。

**原因:** 编译 moc 文件时缺少 `QT_CORE_LIB`/`QT_WIDGETS_LIB`/`QT_GUI_LIB` 宏定义。Qt 的 qconfig.h 根据这些宏决定使用 `__declspec(dllimport)` 还是普通外部声明。

**解决方案:** 在 .pro 中添加：
```
DEFINES += QT_WIDGETS_LIB QT_GUI_LIB QT_CORE_LIB
```
主项目的 qmake 会自动添加这些定义，但独立 .pro 需要手动添加。

#### 问题 4: Aeterna.exe 被占用无法写入

**现象:** 链接时报 `cannot open output file Aeterna.exe: Permission denied`。

**原因:** Aeterna.exe 正在运行，Windows 不允许覆盖正在运行的可执行文件。

**解决方案:** 先关闭 Aeterna 进程：
```powershell
Get-Process -Name Aeterna -ErrorAction SilentlyContinue | Stop-Process -Force
```

### 18.3 正确的编译命令序列

```powershell
# 1. 设置 PATH（避免 Strawberry Perl 冲突）
$env:PATH = "C:\Qt\Qt5.14.0\Tools\mingw730_64\bin;C:\Qt\Qt5.14.0\5.14.0\mingw73_64\bin;C:\Windows\System32;C:\Windows"

# 2. 关闭正在运行的 Aeterna.exe
Get-Process -Name Aeterna -ErrorAction SilentlyContinue | Stop-Process -Force

# 3. 运行 qmake
cd C:\Project\A02_QTProject\Aeterna\260510\build-Aeterna-Desktop_Qt_5_14_0_MinGW_64_bit-Release
C:\Qt\Qt5.14.0\5.14.0\mingw73_64\bin\qmake.exe ..\Aeterna\Aeterna.pro -spec win32-g++ "CONFIG+=release"

# 4. 运行 make
C:\Qt\Qt5.14.0\Tools\mingw730_64\bin\mingw32-make.exe -j4
```

### 18.4 完全清理重建

如果遇到顽固的链接问题，需要完全清理：
```powershell
cd C:\Project\A02_QTProject\Aeterna\260510\build-Aeterna-Desktop_Qt_5_14_0_MinGW_64_bit-Release
Get-ChildItem *.o, moc_*.cpp, moc_*.o, ui_*.h -ErrorAction SilentlyContinue | Remove-Item -Force
# 然后重新 qmake + make
```

---

## 十九、SimulationEngine 仿真引擎详解

### 19.1 核心功能

SimulationEngine 实现了 `IMotionEngine` 接口，提供无硬件的运动控制仿真：
- 多轴位置仿真（默认 8 轴，可配置）
- 绝对运动 moveAbs() / 相对运动 moveRel()
- 点动运动 moveJog() / 回零 home()
- 伺服使能 setServo() / 停止 stop()
- 报警模拟 setAlarm() / clearAlarm()
- 脉冲当量 setPulseEquiv() / getPulseEquiv()

### 19.2 轨迹规划集成

SimulationEngine 内部使用 TrajectoryPlanner 进行七段速 S 曲线轨迹规划：
```cpp
// moveAbs 内部流程
TrajectoryPlanner planner;
planner.setConstraints(velocity, accel, jerk);
TrajectoryResult result = planner.plan(currentPos, targetPos);
emit trajectoryGenerated(axis, result);
// 仿真：直接将位置设为目标位置
m_axisStates[axis].position = targetPos;
m_axisStates[axis].velocity = 0;
m_axisStates[axis].isMoving = false;
```

### 19.3 信号机制

| 信号 | 触发时机 |
|------|---------|
| trajectoryGenerated(int axis, TrajectoryResult) | 运动指令发出时 |
| axisStateChanged(int axis, AxisState) | 轴状态变化时 |
| alarmTriggered(int axis, int code) | 报警触发时 |
| alarmCleared(int axis) | 报警清除时 |

---

## 二十、PackML 状态机详解

### 20.1 PackMLState 枚举

| 状态 | 值 | 说明 |
|------|---|------|
| Undefined | 0 | 未定义 |
| Stopped | 1 | 已停止 |
| Starting | 2 | 启动中 |
| Idle | 3 | 空闲 |
| Suspended | 4 | 暂停 |
| Execute | 5 | 执行中 |
| Holding | 6 | 保持中 |
| Held | 7 | 已保持 |
| Unholding | 8 | 解除保持 |
| Suspending | 9 | 暂停中 |
| Unholding | 10 | 解除暂停 |
| Stopping | 11 | 停止中 |
| Aborting | 12 | 中止中 |
| Aborted | 13 | 已中止 |
| Clearing | 14 | 清除中 |
| Resetting | 15 | 复位中 |

### 20.2 PackMLCommand 枚举

| 命令 | 说明 |
|------|------|
| Enable | 使能 (Stopped → Resetting) |
| Start | 启动 (Idle → Starting → Execute) |
| Hold | 保持 (Execute → Holding → Held) |
| Unhold | 解除保持 (Held → Unholding → Execute) |
| Suspend | 暂停 (Execute → Suspending → Suspended) |
| Unsuspend | 解除暂停 (Suspended → Unholding → Execute) |
| Stop | 停止 (→ Stopping → Stopped) |
| Abort | 中止 (→ Aborting → Aborted) |
| Clear | 清除 (Aborted → Clearing → Stopped) |
| Reset | 复位 (→ Resetting → Idle) |

### 20.3 双层状态机关系

```
SystemStateManager (系统级)
  ├── 管理全局模式: Auto / Manual
  ├── 管理系统状态: Stopped/Idle/Execute/Aborted
  ├── 接收工位报警传播
  └── 命令路由到各工位

StationGroupExecutor (工位级)
  ├── 包含 PackMLStateMachine 实例
  ├── 管理单个工位的执行状态
  ├── 报警向上传播到 SystemStateManager
  └── 支持组合模式 (子执行器并行)
```

---

## 二十一、FlowCompiler 流程编译器详解

### 21.1 编译流程

```
FlowGraphData (流程图数据)
    ↓ FlowCompiler::compile()
CompiledFlow (编译后的可执行流程)
```

### 21.2 FlowGraphData 数据结构

```cpp
struct FlowNode {
    QUuid id;
    QString nodeType;    // "MoveAbs"/"MoveRel"/"WaitTime"/"IOOutput" 等
    QString caption;     // 步骤描述
    QVariantMap parameters;
    int timeoutMs = 0;
};

struct FlowConnection {
    QUuid id;
    QUuid sourceNodeId;
    QUuid destNodeId;
};

struct FlowGraphData {
    QString name;
    QList<FlowNode> nodes;
    QList<FlowConnection> connections;
};
```

### 21.3 CompiledFlow 数据结构

```cpp
struct CompiledFlowStep {
    QString nodeType;
    QString caption;
    QVariantMap parameters;
    int timeoutMs = 0;
};

struct CompiledFlow {
    QString name;
    QList<CompiledFlowStep> steps;
};
```

### 21.4 编译算法

FlowCompiler 通过拓扑排序将 FlowGraph 的节点和连接编译为线性步骤序列：
1. 找到入度为 0 的起始节点
2. 按连接关系依次遍历
3. 将每个节点的数据转换为 CompiledFlowStep
4. 返回有序的 CompiledFlow

### 21.5 FlowExecutor 执行器

FlowExecutor 逐步执行 CompiledFlow：
- `setMotionHandler()`: 处理 MoveAbs/MoveRel 步骤
- `setWaitHandler()`: 处理 WaitTime 步骤
- `setIOHandler()`: 处理 IOOutput/IOInput 步骤
- `start()`: 开始执行
- 每步执行后自动进入下一步
- 执行完成发出 `flowCompleted(name, ok, error)` 信号

---

## 二十二、报警传播链详解

### 22.1 传播路径

```
FlowExecutor 执行步骤异常
    ↓ (返回错误或抛出异常)
StationGroupExecutor::handleStationAlarm()
    ↓ (emit alarmRaised 信号)
SystemStateManager::onStationAlarm()
    ↓ (根据报警级别决定状态转换)
    ├── Warning → 仅记录，不改变状态
    ├── Error → 自动 Stop
    └── Critical → 自动 Abort
    ↓
StationController::onStationAlarm()
    ↓ (更新 StationModel)
StationDashboardWidget::updateView()
    ↓ (UI 显示报警信息)
```

### 22.2 报警级别 (AlarmLevel)

| 级别 | 值 | 行为 |
|------|---|------|
| Warning | 0 | 仅记录日志，不改变状态 |
| Error | 1 | 自动触发 Stop 命令 |
| Critical | 2 | 自动触发 Abort 命令 |

### 22.3 报警恢复策略 (AlarmRecoveryStrategy)

| 策略 | 说明 |
|------|------|
| ManualReset | 需要手动 Reset 后重新启动 |
| AutoRetry | 自动重试指定次数 |
| SkipAndContinue | 跳过当前步骤继续执行 |

### 22.4 Application 中的连接

```cpp
// Application::registerServices() 中
connect(m_stationGroupExecutor, &StationGroupExecutor::alarmRaised,
        &SystemStateManager::instance(), &SystemStateManager::onStationAlarm);
connect(m_stationGroupExecutor, &StationGroupExecutor::alarmCleared,
        &SystemStateManager::instance(), &SystemStateManager::onStationAlarmCleared);
```

---

## 二十三、ServiceBus 服务注册表

### 23.1 已注册的服务

| 服务名 | 类型 | 提供者 |
|--------|------|--------|
| SystemStateManager | SystemStateManager | Application::registerServices() |
| StationGroupExecutor | StationGroupExecutor | Application::registerServices() |
| SimulationEngine | SimulationEngine | Application::registerServices() |
| PluginManager | PluginManager | Application::registerServices() |
| MotionHandlerBridge | MotionHandlerBridge | Application::registerServices() |
| CommandRouter | CommandRouter | Application::registerServices() |
| SimulationEngine | SimulationEngine | MainWindow (switchEngine) |
| MotionEngine | IMotionEngine* | MainWindow (动态切换) |

### 23.2 服务获取方式

```cpp
auto& bus = ServiceBus::instance();
auto engine = bus.getService<SimulationEngine>("SimulationEngine");
auto motionEngine = bus.getService<IMotionEngine>("MotionEngine");
```

---

## 二十四、MainWindow UI 结构

### 24.1 当前 Tab 页

| Tab | Widget | 功能 |
|-----|--------|------|
| System Status | StatusManagerWidget | 系统状态显示 |
| Manual Control | UI 垂直布局 | 手动控制面板 |
| Oscilloscope | OscilloscopeWidget | 示波器 |
| Flow Editor | FlowEditorWidget | 流程编辑器 |
| Debug Terminal | DebugTerminal | 调试终端 |
| Step Queue | StepQueueWidget | 步骤队列 |

### 24.2 工具栏

| 控件 | 功能 |
|------|------|
| Engine ComboBox | 引擎选择 (Simulation/Leadshine/Inovance) |
| Engine Status Label | 当前引擎名称 |
| **仿真演示** 按钮 | 启动 SimulationDemo |

### 24.3 Manual Control 面板控件

| 控件 | 功能 |
|------|------|
| comboAxis | 轴选择 |
| btnEnable / btnDisable | 伺服使能/禁用 |
| btnJogP / btnJogN | 正转/反转点动 |
| btnStop | 停止 |
| btnAbs / btnRel | 绝对/相对运动 |
| btnHome | 回零 |
| editTarget / editVel / editAccDec | 目标位置/速度/加速度 |
| editHomeMode / editHomeLow | 回零模式/低速 |
| labelPos / labelState | 位置/状态显示 |
| btnRecipStart / btnRecipStop | 往复运动 |
| pushButton_PTP | PTP 运动 |
| btnSetPulseEquiv / btnGetPulseEquiv | 脉冲当量设置/读取 |

---

## 二十五、架构重分析 (2026-05-19)

### 25.1 概要结论

- 项目当前已具备完整的工业控制系统要素：引导/运行时平台、业务执行引擎、硬件抽象层、数据持久层、UI 层与通用工具层。
- 主要问题：大量启动、配置与连接逻辑集中在 `MainWindow`，导致 UI 与核心服务耦合过高；`ServiceBus` 被用作万能仓库；MVC 管理器存在但没有被充分利用。

### 25.2 建议的全局重构（模块化分层）

1. **引导 / 运行时平台（Bootstrap）**
   - 负责：应用启动、全局服务注册、生命周期管理、插件加载。
   - 关键组件：`Application`、`ServiceBus`、`PluginManager`、`ThreadManager`、`LogManager`、`MVCManager`。

2. **领域核心（Core / Runtime）**
   - 负责：业务规则、流程编译与执行、任务调度、PackML/状态机、命令路由与触发。
   - 关键组件：`TaskEngine`、`FlowCompiler/FlowExecutor`、`StationGroupExecutor`、`SystemStateManager`、`CommandRouter`、`TriggerManager`、`AlarmManager`。

3. **硬件抽象与引擎（Hardware / Engine）**
   - 负责：硬件接口抽象、仿真替代、热插拔插件管理。
   - 关键组件：`IMotionEngine`、`MotionHandlerBridge`、`TrajectoryPlanner`、`SimulationEngine`、`EngineManager`（建议新建）。

4. **数据与持久化（Persistence）**
   - 负责：配置/配方/参数存储与迁移、运行时可热加载参数。
   - 关键组件：`ConfigLoader`、`SQLiteDatabaseManager`、`RecipeManager`、`SimpleParamManager`。

5. **表现层（UI / Presentation）**
   - 负责：仅呈现与输入收集，业务逻辑由 Controller/Model 承担。
   - 关键组件：`MainWindow`（精简为纯展示）、各 `*Widget`、`FlowEditorWidget`、`RunControlPanel`、`StatusManagerWidget`。

6. **公共工具（Utilities）**
   - 负责：日志、线程池、异步 DB 执行、消息/环形缓冲等低级服务。`util/` 现有实现保留并规范接口。

### 25.3 关键改造要点（优先级排序）

- 将应用启动与依赖注入从 `MainWindow` 中剥离到 `Application` / `Bootstrap` 层（高优先）。
- 建立 `EngineManager`（或扩展 `PluginManager`），集中处理 `MotionEngine` 的加载、切换与仿真回退（中优先）。
- 让 `ConfigLoader` 仅负责解析与构建数据模型，返回 `StationGroup`/`FlowGraph` 由引导层组装执行器（中优先）。
- 让 `MVCManager` 真正负责 `Model-View-Controller` 的注册、连接与生命周期，UI 只做 display（高优先）。
- 限制 `ServiceBus` 职责：仅生命周期服务发现与对象引用，禁止在其中实现业务逻辑（高优先）。

### 25.4 短期可执行的行动项

1. 把 `MainWindow` 中的启动初始化代码（Application init、ConfigLoader 使用、Plugin 加载、StationGroupExecutor 构建）移动到 `Application::bootstrap()` 中。
2. 新建 `EngineManager` 服务封装引擎选择/回退逻辑，注册到 `ServiceBus`，并替换 `MainWindow` 里的直接加载调用。
3. 通过 `MVCManager` 重连主要 UI 与 model/controller（`StatusManagerWidget`、`FlowEditorWidget`、`RunControlPanel`），移除 UI 直接获取核心对象的逻辑。
4. 编写迁移指南和单元测试：重点验证在 `MainWindow` 不执行启动逻辑情况下，UI 能正常显示（只读模式）且核心服务可以被单元测试驱动。

---

## 二十六、已发现的 Bug 清单

### 26.1 已修复 ✅

| ID | 严重度 | 文件 | 行号 | 描述 | 修复 |
|----|--------|------|------|------|------|
| B001 | 🔴 阻断 | `core/FlowExecutor.h` | 50 | `FixedParamTable<>` 空模板参数，前向声明无默认值 | 改为 `FixedParamTable<64>` |
| B002 | 🔴 阻断 | `core/FlowExecutor.h` | 193 | `resolved.params` 字段名错误，应为 `parameters` | 改为 `resolved.parameters` |
| B003 | 🔴 阻断 | `framework/Core/Application.cpp` | 191-192 | 调用不存在的 `CommandRouter::setSystemStateManager/setStationGroupExecutor` | 移除(CommandRouter 通过 ServiceBus 自动获取依赖) |
| B004 | 🔴 阻断 | `ui/StationTreeWidget.h/cpp` | header+cpp | 缺少 `addStation(const QString&)` 和 `removeStation(const QString&)` 便捷重载 | 新增两个方法 + 递归按名查找删除 |
| B005 | 🔴 阻断 | `ui/FlowEditorWidget.h/cpp` | — | FlowEditor 没有保存流程图到 JSON 的按钮 | 新增 💾 Save 按钮 + `onSaveStationClicked()` 槽 (QFileDialog → exportToJson) |
| B006 | 🔴 阻断 | `ui/RunControlPanel.h/cpp` | — | 工位下拉框为空，无法选择工位 | 根因：`initialized` 信号在 RunControlPanel 构造前已触发。新增 `refreshStationList()` 公共方法，构造时立即填充 + stationAdded/Removed 信号动态同步 |
| B007 | 🔴 阻断 | `ui/RunControlPanel.h/cpp` | — | 点击启动无任何反馈 | 新增 4 步校验：① 选择工位 ② executor 存在 ③ 流程非空 ④ startStation() 返回值，每步有中文错误提示 |
| B008 | 🔴 阻断 | `ui/StationDashboardWidget.h` | — | MOC 元对象编译器需要完整类型定义，前向声明不够 | 替换为完整头文件 `#include` |
| B009 | 🔴 阻断 | `mainwindow.cpp` | 148-153 | `connect()` 编译失败：`m_flowEditorWidget` 声明为 `QWidget*`，信号是 `FlowEditorWidget::stationAdded`，模板推导失败 | 加 `qobject_cast<FlowEditorWidget*>(m_flowEditorWidget)` 对齐 sender 静态类型 |
| B010 | 🔴 阻断 | `mainwindow.cpp` | — | RunControlPanel 已实现但未集成到 MainWindow UI | 在 Flow Editor tab 中创建组合面板：FlowEditorWidget + RunControlPanel + 操作提示 label |

### 26.2 编译器/工具链问题

| ID | 严重度 | 描述 | 修复 |
|----|--------|------|------|
| T001 | 🔴 阻断 | GCC `ggc-min-expand=0` + `ggc-min-heapsize=4096` 导致编译大文件时内存颠簸(OOM/Crash) | 改为 `ggc-min-expand=30`、`ggc-min-heapsize=131072` |
| T002 | 🔴 阻断 | FlowEditorWidget.cpp 中 15 个 `registerModel<NodeType>()` 模板实例化导致编译爆炸 | 拆分至 `ui/models/` 独立 NodeModel 文件 + `NodeRegistry.cpp` 集中实例化 |
| T003 | 🟡 中 | 截断的 `.o` 文件导致链接错误 | 需 clean rebuild 删除旧 `.o` 再重新编译 |

### 26.3 已知未修复（设计缺陷）

| ID | 严重度 | 文件 | 描述 |
|----|--------|------|------|
| B012 | 🟠 高 | 多处 | **静默失败**：`configmanager.cpp:19`, `BaseModel.cpp:19`, `StationGroupExecutor.cpp:58`, `TriggerManager.cpp:103` — `return false` 无日志 |
| B013 | 🟠 高 | `core/TriggerManager.cpp:111` | **魔法数字**：`intervalMs = 1000` 无物理依据 |
| B014 | 🟠 高 | `util/ThreadManager.cpp:45` | **魔法数字**：`wait(1000)` 硬编码超时 |
| B015 | 🟡 中 | `core/ServiceBus.h` | **getService 无超时**：可能返回 nullptr，调用方不做检查 |
| B016 | 🟡 中 | `框架/Core/DataFlowManager.h` | **空壳组件**：有接口无实际实现 |
| B017 | 🟢 低 | `ui/models/ConditionNodeModel.h` | **继承不一致**：直接继承 `NodeDataModel`，未走 `FlowBaseNodeModel` 路径 |
| B018 | 🟢 低 | 多处 | **测试覆盖率不足** |

---

## 二十七、编译错误修复记录

### 27.1 第一轮修复（3个Bug）

**根因分析**：项目在重构过程中引入了新的 `FlowExecutor.h`（头文件类，含 `FixedParamTable<64>` 和 `CompiledFlowStep` 的引用），但：

1. `VariableResolver.h` 中 `FixedParamTable` 的前向声明缺少默认模板参数 `= 64`
2. `FlowExecutor::resolveStepVars()` 使用了旧名 `params`（`CompiledFlowStep` 最终字段名为 `parameters`）
3. `Application.cpp` 尝试设置 `CommandRouter` 的依赖，但新版本的 `CommandRouter` 改为从 ServiceBus 懒加载

**修复模式**：
- 模板参数缺省值 → 显式指定 `FixedParamTable<64>`
- 字段名不一致 → 对齐 `CompiledFlowStep::parameters`
- API 设计变更 → 移除不再需要的 setter 调用

### 27.2 第二轮修复（1个Bug）

**根因分析**：`FlowEditorWidget.cpp` 调用 `m_treeWidget->addStation(stationName)` 和 `m_treeWidget->removeStation(stationName)`，但 `StationTreeWidget` 的公开 API 中：

- `addStation(FlowTreeNode*, const QString&)` 需要两个参数
- 没有 `removeStation(const QString&)` 方法

**修复模式**：在 `StationTreeWidget` 中新增两个便捷重载方法 + `removeStation` 内部通过递归按名查找后调用 `removeNode`。

### 27.3 第三轮修复 — 编译器/工具链（3项）

**T001: GCC 内存颠簸**
- 现象：编译大文件时 OOM 或崩溃
- 根因：`ggc-min-expand=0`（每次 GC 后不扩展堆）+ `ggc-min-heapsize=4096`（最小堆仅 4KB），导致频繁 GC
- 修复：改为 `ggc-min-expand=30`、`ggc-min-heapsize=131072`

**T002: FlowEditorWidget.cpp 模板实例化爆炸**
- 现象：编译时间极长或失败
- 根因：15 个 `registerModel<NodeType>()` 模板实例化全挤在一个 `.cpp` 中
- 修复：拆分至 `ui/models/` 独立 NodeModel 文件 + `NodeRegistry.cpp` 集中实例化

**T003: 截断 .o 文件**
- 现象：链接错误，符号找不到
- 根因：上次编译中断留下截断的 `.o` 文件
- 修复：`mingw32-make clean` + 重新编译

### 27.4 第四轮修复 — MOC 不完整类型

**根因分析**：`StationDashboardWidget.h` 中使用了前向声明的类型，但 Qt 的 MOC 元对象编译器需要完整类型定义来生成信号/槽代码。

**修复模式**：将前向声明替换为完整的 `#include` 头文件引用。

### 27.5 第五轮修复 — 运行时 UI Bug（3项）

**B005: 无保存按钮**
- 用户无法保存流程图到 JSON
- 修复：在 FlowEditorWidget 工具栏新增 💾 Save 按钮 → `QFileDialog::getSaveFileName` → `exportToJson()` → 写入文件

**B006: 工位下拉框为空**
- RunControlPanel 的 station 下拉框无选项
- 根因：`initialized` 信号在 RunControlPanel 构造之前就已触发，错过了填充时机
- 修复：新增 `refreshStationList()` 公共方法，构造时立即检查填充 + 连接 `stationAdded/Removed` 信号实现动态同步

**B007: 启动无反馈**
- 点击启动按钮无任何响应或错误提示
- 修复：在 Start 按钮点击处理中新增 4 步校验链：
  1. 检查是否选择了工位 → "请先选择工位"
  2. 检查 executor 是否存在 → "执行器未初始化"
  3. 检查流程是否为空 → "当前工位无流程配置"
  4. 检查 startStation() 返回值 → "启动失败"

**B010: RunControlPanel 未集成**
- RunControlPanel 代码已写好但未挂载到 MainWindow UI
- 修复：在 Flow Editor tab 中创建组合面板 `flowContainer`：上方 FlowEditorWidget(stretch=1) + 下方 RunControlPanel + 底部操作提示 QLabel

### 27.6 第六轮修复 — connect 类型不匹配

**根因分析**：`mainwindow.h` 第 82 行将 `m_flowEditorWidget` 声明为 `QWidget*`（避免头文件依赖），但 `connect()` 使用函数指针重载 `&FlowEditorWidget::stationAdded` 时，编译器需要 sender 的静态类型与信号所属类匹配。`QWidget*` 无法推导为 `FlowEditorWidget*`，模板参数替换失败。

**错误信息特征**：`no type named 'Object' in 'struct QtPrivate::FunctionPointer<...lambda...>'`

**修复模式**：在 connect 前加 `qobject_cast<FlowEditorWidget*>(m_flowEditorWidget)` 将 sender 转换为正确的静态类型。

**经验教训**：当 header 中用基类指针声明成员（以减少头文件依赖），而在 `.cpp` 中需要连接该对象的派生类信号时，必须先 `qobject_cast` 再 `connect`。

---

## 二十八、框架优化方案

### 28.1 优化路线图（10周五阶段）

```
Phase 1: 基础加固 (Week 1-2)
├─ 错误处理标准化 — ErrorMacros.h (已完成 ✓)
├─ 物理常量定义 — PhysicalConstants.h (已完成 ✓)
└─ 目标：消除静默失败，常量文档化

Phase 2: 核心服务增强 (Week 3-4)
├─ ServiceBusEnhanced — 带超时的服务获取
├─ ThreadManagerEnhanced — 动态线程池
└─ 目标：服务可靠性，线程可控性

Phase 3: 数据流架构 (Week 5-6)
├─ SignalChannel — 无锁数据通道
├─ DataFlowManagerImpl — 实际实现（替换空壳）
└─ 目标：高频数据无阻塞，UI永不卡顿

Phase 4: 参数热更新 (Week 7-8)
├─ ParameterServer — 热修改支持
├─ 约束验证系统
└─ 目标：在线调参，无需重启

Phase 5: UI架构 (Week 9-10)
├─ AsyncWidget — 异步更新基类
├─ 固定频率渲染
└─ 目标：UI流畅度，响应性
```

### 28.2 已交付代码组件

| 组件 | 路径 | 说明 |
|------|------|------|
| ErrorMacros.h | `util/ErrorMacros.h` | 8种错误处理宏，强制日志，200+行 |
| PhysicalConstants.h | `core/PhysicalConstants.h` | 7大类30+物理常量，300+行 |

### 28.3 关键决策记录

1. **为什么 CommandRouter 不用 setter？** — 设计意图是通过 ServiceBus 实现完全解耦，CommandRouter 内部通过 `systemStateMgr()` 私有方法自动从 ServiceBus 获取，无需外部注入。这样任何组件都可以随时替换而不影响 CommandRouter。

2. **为什么 FlowExecutor 是头文件类？** — 所有方法内联在 `.h` 中，因为 `FlowExecutor` 大量使用模板（`FixedParamTable<64>`, `std::function<>`, `CompiledFlowStep`），放在头文件中可以避免模板实例化跨文件的复杂性。

3. **为什么使用 FixedParamTable<64>？** — 固定大小参数表（64个槽位）支持无锁原子访问 (`std::atomic`)，避免运行时动态分配。64是折中值——覆盖大多数工站的参数需求，同时保持缓存友好。

---

## 二十九、技术债务清单

### 29.1 P0 — 影响稳定性
- [ ] 静默失败 (`return false` 无日志) 在 4 个文件中存在
- [ ] DataFlowManager 空壳实现

### 29.2 P1 — 影响可维护性
- [ ] 魔法数字 (`TriggerManager.cpp:111`, `ThreadManager.cpp:45`)
- [ ] ServiceBus::getService() 返回 nullptr 无保护
- [ ] UI 线程潜在阻塞操作

### 29.3 P2 — 技术债务
- [ ] 混合使用裸指针和智能指针
- [ ] ConditionNodeModel 继承路径不一致
- [ ] 测试覆盖不足
- [ ] NodeEditor 的 `nodes/` 目录使用无扩展名头文件（跨平台兼容性风险）

---

## 三十、后续开发注意事项

### 30.1 新增文件时必须
1. 更新 `Aeterna.pro` 的 SOURCES / HEADERS
2. 确保 INCLUDE 路径完整
3. 编译前运行 `qmake` 重新生成 Makefile

### 30.2 模板类注意事项
- `FixedParamTable<size_t>` 需要显式指定模板参数
- 前向声明需包含默认模板参数（如 `template<size_t MaxParams = 64>`）
- 模板实例化尽量隔离在 `.cpp` 中

### 30.3 目录架构速查

| 目录 | 职责 | 关键文件 |
|------|------|---------|
| `core/` | 核心业务逻辑 | FlowExecutor, TaskEngine, StationGroupExecutor, PackMLStateMachine, ServiceBus |
| `framework/` | 框架基础设施 | Application, MVC (Model/View/Controller), ThreadManager, LogManager |
| `ui/` | 用户界面 | FlowEditorWidget, StationDashboardWidget, OscilloscopeWidget, 15种NodeModel |
| `sql/` | 数据持久化 | SQLite 封装层 (Connection/Repository/Migration) |
| `util/` | 工具类 | LogHandler, ThreadPool, Tcp通信, ErrorMacros |
| `shared/` | 接口定义 | IMotionEngine (运动引擎插件接口), IStepSequence (步骤序列接口) |
| `plugins/` | 硬件插件 | LeadshineEthercat, LeadshinePulse, InovanceEthercat, Simulation |
| `libs/NodeEditor/` | 第三方节点编辑库 | 流程图可视化编辑 (QtNodes 衍生) |
| `config/` | 配置文件 | channel_map.json, station_group.json |
| `schema/` | JSON Schema | StationSchema, ChannelMapSchema, FlowGraphSchema |

---

## 三十一、场景驱动端到端验证进度 (2026-05-20)

### 31.1 已完成场景 ✅

| 场景 | 描述 | 修复内容 |
|------|------|---------|
| 场景1 | 点动操作 | ManualControlPanel引擎获取 + SimulationEngine moveJog位置更新 + initialize()调用 |
| 场景2 | 回零操作 | SimulationEngine异步回放改造(QTimer+elapsedTimer)，消除死锁和UI冻结 |
| 场景3 | 绝对定位 | 同场景2链路，异步回放 |
| 场景4 | 切换引擎 | ManualControlPanel监听ServiceBus信号自动更新引擎引用 |
| 场景5 | 加载流程 | loadStationGroupInto补initialize + startAll链路确认完整 |
| 场景6 | 报警处理 | AlarmPanel实例化 + clearAlarmByCode + alarmCleared信号消费 |
| 场景7 | PackML状态 | hold/unhold联动 + 双状态机同步改进 + UNHOLD/UNSUSPEND按钮 |
| 场景8 | 配置加载 | loadStationGroupInto补initialize + channels解析 + JSON注释修复 |
| 场景10 | 生产统计 | SystemState枚举错配修复，改为连接executor->stateChanged(PackMLState) |

### 31.2 待修复场景（致命/高优先级）

**全部已修复 ✅** (2026-05-20 第二轮)

| 优先级 | 场景 | 问题描述 | 修复方案 |
|--------|------|---------|---------|
| 🔴致命 | 场景13 | 流程保存格式(base64 scene)与加载格式(nodes+connections)不兼容 | ✅ exportToJson同时输出FlowSerializer格式+base64 scene，importFromJson兼容双格式，onSaveStationClicked按工位分别保存 |
| 🔴致命 | 场景12 | StationModel与FixedParamTable双存储不同步 | ✅ setParamValue同步写入FixedParamTable，添加syncToParamTable/syncFromParamTable |
| 🔴致命 | 场景12 | FixedParamTable无序列化方法 | ✅ 添加toJson()/fromJson()/definedCount()/slotName()/slotType()/slotUnit() |
| 🔴致命 | 场景11 | NewProjectWizard从未被调用 | ✅ MainWindow添加File菜单(New/Open/Save)，onNewProject自动加载生成项目 |
| 🔴致命 | 场景14 | 无工程级保存机制 | ✅ ConfigLoader添加saveStationGroup/saveFlow/saveAllFlows/saveProject，MainWindow添加Save Project |
| 🟠高 | 场景9 | SimulationEngine::stateUpdated信号无人连接 | ✅ 连接到OscilloscopeManager::onAxisStateUpdated，添加dataAvailable信号 |
| 🟠高 | 场景10 | ProductionStatsService::saveShiftToDB空桩 | ✅ 实现JSON文件持久化(data/shift_stats.json) |
| 🟡中 | 场景10 | ProductionStatsService未注册到ServiceBus | ✅ Application::registerServices中注册 |

### 31.3 关键修改文件清单（场景1-14全部修复涉及）

| 文件 | 修改内容 |
|------|---------|
| `core/SimulationEngine.h` | 添加QReadWriteLock、QTimer* m_playbackTimer、PlaybackState、atomic成员 |
| `core/SimulationEngine.cpp` | 异步回放改造(simulateMotion→QTimer+elapsedTimer)，删除同步playbackTrajectory |
| `ui/ManualControlPanel.h` | 添加m_engineStale成员 |
| `ui/ManualControlPanel.cpp` | 监听ServiceBus信号+m_engineStale刷新引擎引用 |
| `mainwindow.h/cpp` | loadStationGroup→loadStationGroupInto、AlarmPanelWidget、ProductionStats枚举修复、File菜单(New/Open/Save)、stateUpdated→OscilloscopeManager连接 |
| `core/ConfigLoader.h/cpp` | loadStationGroupInto补initialize()、channels解析、新增saveStationGroup/saveFlow/saveAllFlows/saveProject |
| `core/SystemStateManager.cpp` | hold()/unhold()联动executor、onExecutorStateChanged改用PackML命令驱动 |
| `core/StationGroupExecutor.h/cpp` | holdAll()/unholdAll()、alarmCleared信号消费、clearAlarmByCode、paramTable()访问器 |
| `core/AlarmManager.h` | 新增clearAlarmByCode(int code)方法 |
| `ui/StatusManagerWidget.cpp` | Hold按钮支持UNHOLD/UNSUSPEND恢复 |
| `config/channel_map.json` | 移除JSON注释 |
| `ui/FlowEditorWidget.h/cpp` | toFlowGraphData()、rebuildSceneFromGraph()、exportToJson双格式输出、importFromJson兼容双格式、onSaveStationClicked按工位分别保存 |
| `core/FixedParamTable.h` | 新增toJson()/fromJson()/definedCount()/slotName()/slotType()/slotUnit() |
| `framework/MVC/StationModel.h/cpp` | 新增m_paramTable成员、setParamValue同步写入FixedParamTable、syncToParamTable/syncFromParamTable |
| `core/OscilloscopeManager.h/cpp` | 新增onAxisStateUpdated槽、dataAvailable信号 |
| `core/ProductionStatsService.h` | 实现saveShiftToDB/loadLastShiftFromDB(JSON文件持久化) |
| `framework/Core/Application.cpp` | 注册ProductionStatsService到ServiceBus |

### 31.4 编译状态

- ✅ 所有修改已编译通过（mingw32-make -j1, exit code 0）
- ✅ Aeterna.exe链接成功
- 编译命令: `$env:PATH = "C:\Qt\Qt5.14.0\5.14.0\mingw73_32\bin;C:\Qt\Qt5.14.0\Tools\mingw730_32\bin;$env:PATH"; cd C:\Project\A02_QTProject\Aeterna\260510\Aeterna; mingw32-make.exe -j1`

### 31.5 下次继续的工作顺序

1. **场景13-致命**: 流程保存格式与加载格式不兼容（最核心断裂点）

---

## 三十二、Flow架构改进 (2026-05-21) — 借鉴AutoStudio.BZ

### 32.1 已完成的改进项

| 改进项 | 优先级 | 新增/修改文件 | 说明 |
|--------|--------|-------------|------|
| AxisParam轴参数体系 | 高 | StationDef.h, StationGroupExecutor.h/cpp, MotionHandlerBridge.h, ConfigLoader.h/cpp, station_group.json | StationAxisDef扩展为18字段(maxVelocity/maxAcceleration/maxJerk/homeMode/homeSpeed等)，MotionHandlerBridge使用AxisDef作为默认参数值 |
| WaitTime非阻塞延时 | 高 | util/DelayerTimer.h, FlowExecutor.h, MotionHandlerBridge.h | FlowExecutor拦截WaitTime/CylinderCtrl用DelayerTimer轮询替代QThread::msleep阻塞，支持暂停/中止响应 |
| Edge边沿检测 | 中 | util/EdgeDetector.h, FlowExecutor.h, WaitConditionNodeModel.h/cpp | WaitCondition支持edge参数(rising/falling/any)，EdgeDetector追踪信号状态转换 |
| 坐标系CoorSys | 中 | core/CoorSysDef.h, core/CoorSysManager.h, MotionHandlerBridge.h, ui/models/MoveCoorSysNodeModel.h/cpp, config/coorsys.json | 多轴联动XYZR，逻辑名→物理轴映射，命名位置表，MoveCoorSys步骤节点 |
| ArrayBuffer产品缓冲区 | 中 | core/ArrayBuffer.h, StationGroupExecutor.h/cpp | 矩阵式产品缓冲(rows×cols)，ProductSlot状态追踪(Empty/Loading/Processing/Done/Error)，每工位独立缓冲 |
| TaskCmd插件体系 | 低 | core/ITaskCmd.h, core/TaskCmdRegistry.h, FlowExecutor.h, StationGroupExecutor.h/cpp | Strategy+Registry模式，FlowExecutor先查TaskCmdRegistry再走默认handler，新节点类型无需改核心代码 |

### 32.2 新增工程约定

- DelayerTimer非阻塞延时：WaitTime/CylinderCtrl步骤由FlowExecutor用DelayerTimer轮询处理，不再使用QThread::msleep
- EdgeDetector边沿检测：WaitCondition支持edge参数，rising=上升沿/false→true，falling=下降沿/true→false
- CoorSys坐标系：逻辑名(X/Y/Z/R)→物理轴名(transferAxis/liftAxis)映射+偏移+缩放，命名位置表定义waypoint
- ArrayBuffer产品缓冲：每工位独立缓冲区，StationDef.parameters中bufferRows/bufferCols定义矩阵大小
- TaskCmd插件：ITaskCmd接口+TaskCmdRegistry注册器，FlowExecutor::executeStep()先查注册器再走默认handler
- MotionHandlerBridge::handleCoorSysMove()：解析CoorSysManager中的命名位置→多轴并行运动
- MoveCoorSysNode：FlowEditor中的新节点类型，选择坐标系+位置名

### 32.3 新增经验教训

- WaitTime阻塞msleep导致暂停/中止无响应：必须用DelayerTimer轮询模式替代
- MotionHandlerBridge中WaitTime/CylinderCtrl处理已移除：FlowExecutor在上层拦截，handler不再处理延时步骤
- CoorSysPosition的values是逻辑名→位置值映射，通过CoorSysAxisMapping转换为物理轴位置(含offset和scale)
- ArrayBuffer的rows/cols从StationParamDef列表中遍历查找，不能直接用.value()（QList不是QMap）
- TaskCmdRegistry拥有所有注册的ITaskCmd指针所有权，析构时自动释放
2. **场景12-致命**: StationModel与FixedParamTable双存储不同步 + FixedParamTable序列化
3. **场景11-致命**: NewProjectWizard从未被调用，添加菜单入口
4. **场景14-致命**: 无工程级保存机制，ConfigLoader添加save方法
5. **场景9-高**: SimulationEngine::stateUpdated信号连接到示波器
