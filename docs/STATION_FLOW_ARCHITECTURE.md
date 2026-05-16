# Aeterna 工位流程引擎 ─ 架构文档

---

## 目录

1. [核心类图](#1-核心类图)
2. [工位配置结构图](#2-工位配置结构图)
3. [运行时架构图](#3-运行时架构图)
4. [多工位并行执行时序图](#4-多工位并行执行时序图)
5. [双握手通信时序图](#5-双握手通信时序图)
6. [操作人员配置流程图](#6-操作人员配置流程图)
7. [流程编辑器节点类型图](#7-流程编辑器节点类型图)
8. [数据流全貌](#8-数据流全貌)
9. [阻塞 vs 非阻塞 执行模式](#9-阻塞sync-vs-非阻塞asyncbuffer-执行模式)
10. [层级 PackML 状态机 (Master + Station)](#10-层级-packml-状态机-master--station)
11. [工位三阶段流程模型 (手动/回零/自动)](#11-工位三阶段流程模型-手动回零自动)
12. [告警传播协议 (Station → Master)](#12-告警传播协议-station--master)

---

## 1. 核心类图

```mermaid
classDiagram
    direction TB

    class IMotionEngine {
        <<interface>>
        +initialize(config) bool
        +release() void
        +moveAbs(axis, pos, vel) short
        +moveRel(axis, dist, vel) short
        +moveJog(axis, dir, vel) short
        +stop(axis) short
        +home(axis) short
        +getAxisState(axis) AxisState
        +isInitialized() bool
        +isBusReady() bool
        +setServo(axis, on) short
        +clearAlarm(axis) short
        +setHomingParams(axis, params) short
        +setPulseEquiv(axis, equiv) short
        +getPulseEquiv(axis) double
        +lineInterpolation(coord, axes, targets, vel) short
        +arcInterpolation(...) short
        +stopInterpolation(coord) short
        +isInterpolationDone(coord) bool
    }

    class AxisState {
        +int axisId
        +double position
        +double velocity
        +double followingError
        +uint32_t statusWord
        +bool isServoOn
        +bool isAlarm
        +bool isHomed
        +bool isMoving
        +qint64 timestamp
    }

    class LeadshineEthercatPlugin {
        -uint16_t m_cardNo
        -bool m_initialized
        +initialize(config) bool
        +release() void
        +moveAbs(...) short
        +moveRel(...) short
        +moveJog(...) short
        +...所有接口实现
    }

    class InovanceEthercatPlugin {
        -int m_masterId
        -bool m_initialized
        +initialize(config) bool
        +release() void
        +...所有接口实现
    }

    class SimulationEnginePlugin {
        -QMap~int, double~ m_positions
        -QTimer* m_timer
    }

    class PluginManager {
        <<singleton>>
        -QMap~QString, QPluginLoader*~ m_loaders
        -QMap~QString, IMotionEngine*~ m_engines
        +loadEngine(path) IMotionEngine*
        +unloadEngine(name) void
        +loadedPlugins() QStringList
    }

    class ServiceBus {
        <<singleton>>
        -QMap~QString, QObject*~ m_services
        +registerService(name, service) void
        +getService~T~(name) T*
        +unregisterService(name) void
    }

    IMotionEngine <|.. LeadshineEthercatPlugin
    IMotionEngine <|.. InovanceEthercatPlugin
    IMotionEngine <|.. SimulationEnginePlugin
    IMotionEngine --> AxisState
    PluginManager --> IMotionEngine
    ServiceBus --> IMotionEngine

    class StationDef {
        +QString name
        +QList~int~ axes
        +QList~int~ ioPorts
        +QList~int~ coords
        +QList~StationParamDef~ parameters
        +QList~StationInputDef~ statusInputs
        +QList~StationOutputDef~ statusOutputs
        +QList~Recipe~ recipes
        +QString activeRecipe
        +FlowGraphData flow
    }

    class StationParamDef {
        +QString name
        +QString dataType
        +QString defaultValue
        +QString unit
        +QString description
    }

    class StationInputDef {
        +QString name
        +QString dataType
        +QString sourceStation
        +QString sourceOutput
        +QString description
    }

    class StationOutputDef {
        +QString name
        +QString dataType
        +QString description
    }

    class Recipe {
        +QString name
        +QMap~QString, QVariant~ values
    }

    class StationGroupDef {
        +QString name
        +QList~StationDef~ stations
    }

    StationDef *-- StationParamDef
    StationDef *-- StationInputDef
    StationDef *-- StationOutputDef
    StationDef *-- Recipe
    StationGroupDef *-- StationDef

    class FlowGraphData {
        +QString name
        +QList~FlowNode~ nodes
        +QList~FlowConnection~ connections
    }

    class FlowNode {
        +QUuid id
        +QString nodeType
        +QString caption
        +QPointF position
        +QVariantMap parameters
    }

    class FlowConnection {
        +QUuid id
        +QUuid sourceNodeId
        +int sourcePortIndex
        +QUuid destNodeId
        +int destPortIndex
    }

    FlowGraphData *-- FlowNode
    FlowGraphData *-- FlowConnection
    StationDef --> FlowGraphData

    class StationRuntimeManager {
        -QMap~QString, StationRuntime*~ m_stationRuntimes
        -QMap~QString, SignalChannel*~ m_channels
        -StationGroupDef m_config
        +loadConfig(def) void
        +getStationRuntime(name) StationRuntime*
        +getChannel(name) SignalChannel*
        +resolveInput(station, inputName) QVariant
    }

    class StationRuntime {
        +QString name
        +QMap~QString, QVariant~ parameters
        +QMap~QString, QVariant~ statusOutputs
        +QString activeRecipe
        +setParam(name, value) void
        +setOutput(name, value) void
        +getInput(name) QVariant
        +loadRecipe(name) void
    }

    class SignalChannel {
        +QString name
        +ChannelDataType dataType
        +ChannelMode mode
        +QString producer
        +QString consumer
        +QVariant data
        +QAtomicInt request
        +QAtomicInt ack
        +write(data) bool
        +waitForData(timeout) QVariant
        +acknowledge() void
    }

    StationRuntimeManager *-- StationRuntime
    StationRuntimeManager *-- SignalChannel

    class StationGroupExecutor {
        -StationRuntimeManager* m_runtimeManager
        -QMap~QString, FlowExecutor*~ m_executors
        -QMap~QString, QThread*~ m_threads
        +loadStationGroup(def) void
        +startAll() void
        +stopAll() void
        +pauseStation(name) void
        +resumeStation(name) void
        %% signals
        stationNodeExecuting(station, nodeId)
        stationNodeCompleted(station, nodeId)
        stationFlowFinished(station, success)
        allFlowFinished(success)
    }

    class FlowExecutor {
        -FlowGraphData m_graph
        -QMap~QUuid, FlowNode~ m_nodeMap
        -QMap~QUuid, int~ m_loopCounters
        -bool m_running
        +loadGraph(graph) void
        +start() void
        +stop() void
        +pause() void
        +resume() void
        %% signals
        nodeExecuting(nodeId, type)
        nodeCompleted(nodeId, result)
        flowFinished(success)
    }

    class StationDataContext {
        +StationRuntime* runtime
        +IMotionEngine* engine
        +QMap~QString, QVariant~ variables
    }

    StationGroupExecutor --> StationRuntimeManager
    StationGroupExecutor --> FlowExecutor
    FlowExecutor --> StationDataContext
    StationDataContext --> StationRuntime
    StationDataContext --> IMotionEngine
```

---

## 2. 工位配置结构图

```mermaid
graph TB
    subgraph "操作人员通过 UI 配置 (JSON 持久化)"
        direction TB

        SG[StationGroup 工位组<br/>"主线流程"]

        S1[Station: 取料工位<br/>轴: 0,1 | IO: 0-3]
        S2[Station: 放料工位<br/>轴: 2,3 | IO: 4-7]
        S3[Station: 检测工位<br/>轴: 4 | IO: 8-11]

        SG --> S1
        SG --> S2
        SG --> S3

        subgraph "取料工位 内部结构"
            P1["📋 参数 Parameters<br/>├ force: double = 100 N<br/>├ speed: double = 500 mm/s<br/>└ feederType: string = Standard"]

            O1["📤 状态输出 StatusOutputs<br/>├ pickComplete: BOOL<br/>├ pickPosition: POS_3D<br/>└ alarmCode: INT"]

            I1["📥 状态输入 StatusInputs<br/>├ targetPos ← 检测.resultPos<br/>└ materialOK ← 供料.supplyReady"]

            R1["📦 配方 Recipes<br/>├ Recipe_Small: {force:100, speed:500}<br/>└ Recipe_Large: {force:200, speed:300}"]

            F1["🔀 流程图 FlowGraph<br/>Start→MoveAbs→SetOutput→Wait→End"]
        end

        S1 --- P1
        S1 --- O1
        S1 --- I1
        S1 --- R1
        S1 --- F1
    end

    subgraph "运行时自动映射"
        MAP["Input ↔ Output 自动路由<br/>━━━━━━━━━━━━━━━━<br/>取料.input.targetPos ◀══ 检测.output.resultPos<br/>取料.input.materialOK ◀══ 供料.output.supplyReady<br/>放料.input.pickDone ◀══ 取料.output.pickComplete"]
    end

    O1 -.-> MAP
    I1 -.-> MAP
```

---

## 3. 运行时架构图

```mermaid
graph TB
    subgraph "MainWindow UI"
        FE["FlowEditorView<br/>流程编辑器主界面"]
        TB["StationTabBar<br/>工位切换标签栏"]
        PP["PropertyPanel<br/>节点属性编辑器"]
        NTP["NodeToolboxPanel<br/>工具箱面板"]
        SCD["StationConfigDialog<br/>工位参数/输入输出配置"]
        RED["RecipeEditor<br/>配方编辑器"]
    end

    subgraph "Core Engine"
        SGE["StationGroupExecutor<br/>多工位并行执行引擎"]

        subgraph "Per Station"
            FE1["FlowExecutor<br/>取料工位 (Thread-1)"]
            FE2["FlowExecutor<br/>放料工位 (Thread-2)"]
            FE3["FlowExecutor<br/>检测工位 (Thread-3)"]
        end

        SRM["StationRuntimeManager<br/>数据总线"]
        SC1["SignalChannel: PickPos<br/>mode: DoubleHandshake<br/>type: POS_3D"]
        SC2["SignalChannel: Result<br/>mode: Queue<br/>type: RESULT_OFFSET"]
        SC3["SignalChannel: Emergency<br/>mode: Passthrough<br/>type: BOOL"]
    end

    subgraph "Motion Engine Layer"
        PM["PluginManager"]
        LSE["LeadshineEthercat<br/>雷赛 EtherCAT"]
        INE["InovanceEthercat<br/>汇川 EtherCAT"]
        SIM["Simulation<br/>仿真模式"]
    end

    subgraph "Hardware"
        HW1["雷赛 DMC-Eth<br/>EtherCAT 总线"]
        HW2["汇川 AM600<br/>EtherCAT 总线"]
        SVO["伺服驱动器"]
        IO["I/O 模块"]
    end

    FE --> SCD
    FE --> RED
    FE --> SGE

    SGE --> FE1
    SGE --> FE2
    SGE --> FE3
    SGE --> SRM

    SRM --> SC1
    SRM --> SC2
    SRM --> SC3

    FE1 --> SRM
    FE2 --> SRM
    FE3 --> SRM

    FE1 --> PM
    FE2 --> PM
    FE3 --> PM

    PM --> LSE
    PM --> INE
    PM --> SIM

    LSE --> HW1
    INE --> HW2
    HW1 --> SVO
    HW2 --> SVO
    HW1 --> IO
    HW2 --> IO

    style SGE fill:#ff9800,color:#000
    style SRM fill:#4caf50,color:#fff
    style PM fill:#2196f3,color:#fff
```

---

## 4. 多工位并行执行时序图

```mermaid
sequenceDiagram
    actor Op as 操作员
    participant UI as MainWindow
    participant SGE as StationGroupExecutor
    participant SRM as StationRuntimeManager
    participant FE1 as FlowExecutor<br/>取料工位
    participant FE2 as FlowExecutor<br/>放料工位
    participant CH1 as SignalChannel<br/>PickPos (DH)
    participant ME as IMotionEngine

    Op->>UI: 点击 "全部运行"
    UI->>SGE: startAll()

    SGE->>SRM: loadConfig(stationGroup)
    SRM-->>SGE: config loaded

    SGE->>FE1: loadGraph(取料.flow) + start()
    SGE->>FE2: loadGraph(放料.flow) + start()

    Note over FE1,FE2: ════ 两个工位并行运行 ════

    rect rgb(200, 230, 255)
        Note over FE1: === 取料工位 Thread-1 ===
        FE1->>SRM: getParam("force") → 100
        FE1->>ME: moveAbs(axis=0, pos=100, vel=500)
        ME-->>FE1: ret=0 (OK)
        loop polling
            FE1->>ME: getAxisState(0).isMoving
            ME-->>FE1: true
        end
        ME-->>FE1: isMoving=false (完成)

        FE1->>SRM: setOutput("pickComplete", true)
        FE1->>SRM: setOutput("pickPosition", {100,200,-50})

        FE1->>CH1: write({100,200,-50})
        Note over CH1: Request=1, 等待 Ack
        CH1-->>FE1: Ack=1
        Note over CH1: Request=0, 等待 Ack_Clear
        CH1-->>FE1: Ack=0
        Note over FE1,CH1: 双握手完成 ✅

        FE1->>UI: stationFlowFinished("取料", true)
    end

    rect rgb(255, 230, 200)
        Note over FE2: === 放料工位 Thread-2 ===
        FE2->>SRM: getInput("pickDone") → blocking...
        Note over FE2: 等待取料.output.pickComplete

        SRM-->>FE2: pickDone=true (取料已完成)

        FE2->>SRM: getInput("pickPos") → blocking...
        Note over FE2: 等待取料.output.pickPosition 通过双握手

        CH1-->>SRM: data available
        SRM-->>FE2: pickPos={100,200,-50}

        FE2->>ME: moveAbs(axis=2, pos=100, vel=400)
        ME-->>FE2: ret=0 (OK)
        loop polling
            FE2->>ME: getAxisState(2).isMoving
        end
        ME-->>FE2: isMoving=false

        FE2->>UI: stationFlowFinished("放料", true)
    end

    SGE->>UI: allFlowFinished(true)
    UI->>Op: 显示 "所有工位完成"
```

---

## 5. 双握手通信时序图

```mermaid
sequenceDiagram
    participant P as Producer<br/>取料工位
    participant CH as SignalChannel<br/>"PickPosition"<br/>Mode: DoubleHandshake<br/>Type: POS_3D
    participant C as Consumer<br/>放料工位

    Note over P,C: === 第1轮: 正常通信 ===

    P->>CH: write({x:100, y:200, z:-50})
    P->>CH: setRequest(1)
    Note over CH: state=SENDING<br/>data={100,200,-50}<br/>request=1, ack=0

    C->>CH: waitForData(timeout=5000)
    Note over C: 阻塞等待 request=1

    CH-->>C: data={100,200,-50}
    Note over C: 收到数据

    C->>CH: acknowledge()
    Note over CH: ack=1<br/>state=ACKNOWLEDGED

    P->>CH: waitForAck(timeout=5000)
    Note over P: 阻塞等待 ack=1
    CH-->>P: ack=1
    Note over P: 确认消费者已收到

    P->>CH: setRequest(0)
    Note over CH: request=0<br/>state=WAIT_ACK_CLEAR

    C->>CH: waitForReset(timeout=5000)
    Note over C: 阻塞等待 request=0
    CH-->>C: request=0

    C->>CH: clearAck()
    Note over CH: ack=0<br/>state=IDLE
    Note over P,C: ✅ 第1轮完成，可开始第2轮

    Note over P,C: === 第2轮: 超时场景 ===

    P->>CH: write({x:150, y:250, z:-60})
    P->>CH: setRequest(1)

    Note over C: 消费者未响应...

    P->>CH: waitForAck(timeout=3000)
    Note over P: 3秒后超时 ⏱
    CH-->>P: TIMEOUT

    P->>CH: abort()
    Note over CH: 重置为 IDLE
    Note over P: ❌ 第2轮失败，上报告警
```

---

## 6. 操作人员配置流程图

```mermaid
flowchart TB
    A([开始: 操作员打开项目]) --> B[创建工位组<br/>StationGroup]
    B --> C{添加工位}

    C --> D1[创建 Station<br/>"取料工位"]
    C --> D2[创建 Station<br/>"放料工位"]
    C --> D3[创建 Station<br/>"检测工位"]

    D1 --> E[配置工位属性<br/>━━━━━━━━━━<br/>分配轴: 0,1<br/>分配IO: 0-3<br/>分配坐标系: 0]
    D2 --> E
    D3 --> E

    E --> F[配置参数<br/>━━━━━━━━━━<br/>+ force: double<br/>+ speed: double<br/>+ feederType: string]

    F --> G[配置状态输出<br/>━━━━━━━━━━<br/>+ pickComplete: BOOL<br/>+ pickPosition: POS_3D]

    G --> H{还有工位?}
    H -->|是| C
    H -->|否| I[配置状态输入<br/>━━━━━━━━━━<br/>为每个工位选择:<br/>来源工位 + 来源输出]

    I --> J[创建配方<br/>━━━━━━━━━━<br/>Recipe_Small<br/>Recipe_Large<br/>设置各参数值]

    J --> K[编辑流程<br/>━━━━━━━━━━<br/>从工具箱拖拽节点到画布<br/>连线 → 配置节点属性<br/>引用 param.xxx / input.xxx<br/>设置 output.xxx]

    K --> L{所有工位流程<br/>编辑完成?}
    L -->|否| K

    L -->|是| M[编译/校验<br/>━━━━━━━━━━<br/>拓扑排序<br/>检查input引用完整性<br/>检查output是否被写入<br/>检查死循环/孤立节点]

    M --> N{校验通过?}
    N -->|否| K
    N -->|是| O[保存到 JSON<br/>station_group.json]

    O --> P([完成: 可运行])
```

---

## 7. 流程编辑器节点类型图

```mermaid
graph TB
    subgraph "工具箱面板"
        direction TB

        subgraph "🟢 运动控制"
            N1["绝对定位 MoveAbs<br/>┌─────────────┐<br/>│ Axis: 0 ▼   │<br/>│ Target: __  │<br/>│ Vel:    __  │<br/>└─────────────┘"]
            N2["相对定位 MoveRel<br/>┌─────────────┐<br/>│ Axis: 0 ▼   │<br/>│ Dist:   __  │<br/>│ Vel:    __  │<br/>└─────────────┘"]
            N3["直线插补 LineInterp<br/>┌─────────────┐<br/>│ Coord: 0 ▼  │<br/>│ Axes: 0,1   │<br/>│ Targets:__  │<br/>│ Vel:    __  │<br/>└─────────────┘"]
            N4["圆弧插补 ArcInterp<br/>┌─────────────┐<br/>│ Coord: 0 ▼  │<br/>│ Radius: __  │<br/>│ Dir: CW ▼   │<br/>└─────────────┘"]
            N5["回零 / 点动 / 停止<br/>  / 使能"]
        end

        subgraph "🔵 数据操作"
            D1["SetParameter<br/>┌─────────────┐<br/>│ Param: ▼    │<br/>│ Value: __   │<br/>└─────────────┘"]
            D2["SetOutput<br/>┌─────────────┐<br/>│ Output: ▼   │<br/>│ Value: __   │<br/>└─────────────┘"]
            D3["WaitInput<br/>┌─────────────┐<br/>│ Input: ▼    │<br/>│ Timeout: __ │<br/>└─────────────┘"]
            D4["LoadRecipe<br/>┌─────────────┐<br/>│ Recipe: ▼   │<br/>└─────────────┘"]
            D5["CalcVar<br/>┌─────────────┐<br/>│ Var: x      │<br/>│ Expr: __    │<br/>└─────────────┘"]
        end

        subgraph "🟡 流程控制"
            F1["If 条件分支<br/>┌─────────────┐<br/>│ Condition:  │<br/>│ True → 出口0 │<br/>│ False→ 出口1 │<br/>└─────────────┘"]
            F2["Loop 循环<br/>┌─────────────┐<br/>│ Count: 10   │<br/>│ Body → 出口0 │<br/>│ Done → 出口1 │<br/>└─────────────┘"]
            F3["Wait 延时<br/>┌─────────────┐<br/>│ 500 ms      │<br/>└─────────────┘"]
            F4["Fork 并行<br/>┌─────────────┐<br/>│ → 出口0     │<br/>│ → 出口1     │<br/>│ → 出口2     │<br/>└─────────────┘"]
        end

        subgraph "🟣 工具"
            U1["Log 日志<br/>┌─────────────┐<br/>│ Level: INFO▼│<br/>│ Msg:    __  │<br/>└─────────────┘"]
        end
    end

    subgraph "流程画布示例"
        direction LR
        START["▶ Start"] --> MOVE["绝对定位<br/>Axis:0<br/>Target:100<br/>Vel:500"]
        MOVE --> SETOUT["SetOutput<br/>pickComplete<br/>= true"]
        SETOUT --> WAIT["Wait<br/>500ms"]
        WAIT --> IF{"If<br/>input.materialOK"}
        IF -->|True| MOVEREL["相对定位<br/>Axis:1<br/>Dist:50"]
        IF -->|False| ALARM["Log<br/>WARN: 物料异常"]
        MOVEREL --> ENDN["■ End"]
        ALARM --> ENDN
    end
```

---

## 9. 阻塞(Sync) vs 非阻塞(Async·Buffer) 执行模式

```mermaid
stateDiagram-v2
    direction LR

    state "选择执行策略" as Choice

    state SyncMode {
        [*] --> SendCommand
        SendCommand --> Polling: 发送运动命令
        Polling --> Polling: isMoving? (10ms轮询)
        Polling --> Done: isMoving=false
        Done --> [*]: 继续下一个节点
    }

    state AsyncBufferMode {
        [*] --> FireCommand
        FireCommand --> TrackPending: 发送命令到板卡Buffer
        TrackPending --> [*]: 立即继续下一个节点
        --
        note: 后续 WaitMotionDone 节点<br/>统一等待所有Async完成
    }

    Choice --> SyncMode: policy=Sync
    Choice --> AsyncBufferMode: policy=Async
```

### 9.1 典型场景

```
连续运动 (Blending) 场景：取料 → 提升 → 横移 → 下降

  Async 链（不间断发送）:
  ┌─────────────────────────────────────────────────────────┐
  │                                                          │
  │  Start                                                    │
  │    │                                                      │
  │    ▼                                                      │
  │  ┌──────────────────┐                                    │
  │  │ MoveAbs [Sync]   │  第一段必须等待到达取料位置          │
  │  │ Axis:0 Target:100│                                    │
  │  └────────┬─────────┘                                    │
  │           │  ✅ 到达                                      │
  │           ▼                                               │
  │  ┌──────────────────┐                                    │
  │  │ MoveAbs [Async]  │  提升（不等待，立即发下一段）        │
  │  │ Axis:1 Target:-50 │                                    │
  │  └────────┬─────────┘                                    │
  │           │  不等待                                       │
  │           ▼                                               │
  │  ┌──────────────────┐                                    │
  │  │ MoveRel [Async]  │  横移（不等待，立即发下一段）        │
  │  │ Axis:0 Dist:200  │                                    │
  │  └────────┬─────────┘                                    │
  │           │  不等待                                       │
  │           ▼                                               │
  │  ┌──────────────────┐                                    │
  │  │ MoveAbs [Async]  │  下降（不等待）                      │
  │  │ Axis:1 Target:-10 │                                    │
  │  └────────┬─────────┘                                    │
  │           │                                               │
  │           ▼                                               │
  │  ┌──────────────────┐                                    │
  │  │WaitMotionDone    │  等待 Axes[0,1] 全部停止            │
  │  │Axes:[0,1]        │                                    │
  │  └────────┬─────────┘                                    │
  │           │  ✅ 全部完成                                  │
  │           ▼                                               │
  │  ┌──────────────────┐                                    │
  │  │ SetOutput        │  通知放料工位                       │
  │  │ pickComplete=true │                                    │
  │  └────────┬─────────┘                                    │
  │           ▼                                               │
  │          End                                              │
  └─────────────────────────────────────────────────────────┘

  运动卡 Buffer FIFO 内部:
  ┌──────────────────────────────────────────────────────┐
  │  cmd2:Axis1 Abs=-50  ──▶  cmd3:Axis0 Rel=200  ──▶  cmd4:Axis1 Abs=-10  │
  │  (当前正在执行)           (队列中)                    (队列中)              │
  └──────────────────────────────────────────────────────┘
  
  效果: cmd2 完成瞬间 → cmd3 自动开始 → cmd3 完成瞬间 → cmd4 自动开始
  ⚡ 无 CPU 停顿，运动衔接丝滑
```

### 9.2 时序对比

```mermaid
sequenceDiagram
    participant FE as FlowExecutor
    participant ME as IMotionEngine
    participant CARD as 板卡 Buffer FIFO

    rect rgb(200,255,200)
        Note over FE,CARD: === Sync 模式 (阻塞) ===
        FE->>ME: MoveAbs(0,100,500) [Sync]
        ME->>CARD: cmd1 Enqueue
        loop 轮询等待
            FE->>ME: isMoving(0)?
            ME-->>FE: true
        end
        CARD-->>ME: motion done
        ME-->>FE: isMoving=false ✅
        Note over FE: 停顿 ~2ms CPU开销
        FE->>ME: MoveRel(0,50,500) [Sync]
        ME->>CARD: cmd2 Enqueue
        Note over FE,CARD: ⏱ 总耗时 = T1 + T2 + 停顿
    end

    rect rgb(255,255,200)
        Note over FE,CARD: === Async 模式 (Buffer) ===
        FE->>ME: MoveAbs(1,-50,500) [Async]
        ME->>CARD: cmd3 Enqueue
        FE-->>FE: 立即返回, 无等待
        FE->>ME: MoveRel(0,200,800) [Async]
        ME->>CARD: cmd4 Enqueue
        FE-->>FE: 立即返回, 无等待
        FE->>ME: MoveAbs(1,-10,300) [Async]
        ME->>CARD: cmd5 Enqueue
        Note over CARD: Buffer: cmd3→cmd4→cmd5
        Note over CARD: 自动连续执行, 无CPU停顿
        Note over FE,CARD: ⏱ 总耗时 = T3+T4+T5 (无停顿)
    end
```

### 9.3 Async 模式的工作站间交互

```
  取料工位 (Async 链)                    放料工位
  ──────────────────                    ──────────
  MoveAbs[Sync]  到达取料位
  │
  ├─ MoveAbs[Async] 提升         ──┐
  ├─ MoveRel[Async] 横移           │  运动卡自动连续执行
  ├─ MoveAbs[Async] 下降         ──┘
  │
  WaitMotionDone  ✅ 全部完成
  │
  SetOutput("pickComplete") ────────▶ WaitInput("pickDone")
                                       │
                                       MoveAbs... (放料动作)

  ⚠️ 重要: Async 模式下，SetOutput 必须在 WaitMotionDone 之后！
     否则可能在运动还没完成时就通知对方。
     FlowCompiler 应该检测到此类错误并警告。
```

### 9.4 FlowCompiler 校验规则

| 规则 | 检查内容 |
|------|----------|
| **Async-Output 顺序** | SetOutput 节点前必须有 WaitMotionDone (如果之前有 Async 运动节点) |
| **同一轴冲突** | 同一轴的 Async 运动之间不能插入 Sync 运动（会打乱 Buffer 顺序） |
| **跨工位安全** | SetOutput 必须在流量程序确认所有 Async 完成后才能发布 |
| **超时保护** | WaitMotionDone 必须设置合理超时，防止永久阻塞 |

### 9.5 节点属性更新

```
  运动节点公共属性:
  ┌──────────────────────────────────────┐
  │  Common Motion Properties             │
  │  ────────────────────────────────    │
  │  Execution Policy:                    │
  │    ○ Sync  (默认·阻塞等待完成)        │
  │    ● Async (非阻塞·发送到Buffer)      │
  │                                       │
  │  📌 Async 适用: 连续多段运动拼接      │
  │  📌 Sync  适用: 需要确认到达后才能    │
  │      执行后续逻辑(如设置 Output)       │
  └──────────────────────────────────────┘

  新增节点:
  ┌──────────────────────────────────────┐
  │  WaitMotionDone                       │
  │  ────────────────────────────────    │
  │  Wait:  ○ All Axes                   │
  │         ● Selected: [_____]          │
  │  Timeout: [10000] ms                 │
  │                                       │
  │  阻塞直到指定轴停止运动               │
  └──────────────────────────────────────┘
```

---

## 10. 数据流全貌

```mermaid
graph LR
    subgraph "项目配置 JSON"
        direction TB
        CFG["station_group.json"]
        CFG --> S1C["取料工位<br/>param/input/output<br/>recipe/flow"]
        CFG --> S2C["放料工位<br/>param/input/output<br/>recipe/flow"]
        CFG --> S3C["检测工位<br/>param/input/output<br/>recipe/flow"]
    end

    subgraph "编译 & 校验"
        COMP["FlowCompiler<br/>━━━━━━━━━━━<br/>拓扑排序<br/>Input来源检查<br/>Output写入检查<br/>死循环检测<br/>孤立节点检测"]
    end

    subgraph "运行时"
        SGE_R["StationGroupExecutor<br/>━━━━━━━━━━━<br/>多线程调度"]
        SRM_R["StationRuntimeManager<br/>━━━━━━━━━━━<br/>参数表 + Input/Output映射<br/>SignalChannel 表"]

        subgraph "取料工位 Thread"
            FE1_R["FlowExecutor<br/>━━━━━━━━━<br/>Graph遍历<br/>节点执行"]
            CTX1["StationDataContext<br/>━━━━━━━━━<br/>param.force → 100<br/>input.targetPos → ???<br/>variables"]
        end

        subgraph "放料工位 Thread"
            FE2_R["FlowExecutor"]
            CTX2["StationDataContext"]
        end

        subgraph "检测工位 Thread"
            FE3_R["FlowExecutor"]
            CTX3["StationDataContext"]
        end
    end

    subgraph "硬件层"
        HW_R["IMotionEngine<br/>━━━━━━━━━<br/>雷赛/汇川/仿真"]
    end

    CFG --> COMP
    COMP --> SGE_R
    SGE_R --> FE1_R
    SGE_R --> FE2_R
    SGE_R --> FE3_R
    SGE_R --> SRM_R

    FE1_R --> CTX1
    FE2_R --> CTX2
    FE3_R --> CTX3

    CTX1 --> SRM_R
    CTX2 --> SRM_R
    CTX3 --> SRM_R

    CTX1 --> HW_R
    CTX2 --> HW_R
    CTX3 --> HW_R

    SRM_R -.->|input ↔ output<br/>自动路由| CTX1
    SRM_R -.->|input ↔ output<br/>自动路由| CTX2
    SRM_R -.->|input ↔ output<br/>自动路由| CTX3
```

---

## 附录: 节点端口定义

### 运动节点（支持 Sync/Async 策略切换）

| 节点类型 | 输入 | 输出 | 执行策略 | 说明 |
|----------|------|------|----------|------|
| Start | 无 | 1个 | - | 流程唯一入口 |
| End | 1个 | 无 | - | 终止节点 |
| MoveAbs | 1个 | 1个 | **Sync/Async可选** | 绝对定位 |
| MoveRel | 1个 | 1个 | **Sync/Async可选** | 相对定位 |
| Jog | 1个 | 1个 | **Sync/Async可选** | 点动 |
| Home | 1个 | 1个 | Sync(固定) | 回零 |
| Stop | 1个 | 1个 | Sync(固定) | 停止指定轴 |
| SetServo | 1个 | 1个 | Sync(固定) | 伺服使能/去使能 |
| ClearAlarm | 1个 | 1个 | Sync(固定) | 清除报警 |
| LineInterp | 1个 | 1个 | **Sync/Async可选** | 直线插补 |
| ArcInterp | 1个 | 1个 | **Sync/Async可选** | 圆弧插补 |
| **WaitMotionDone** | 1个 | 1个 | Sync(固定) | **阻塞等待指定轴完成所有Async运动** |
| **WaitAllDone** | 1个 | 1个 | Sync(固定) | **阻塞等待本工位全部轴停止** |

### 数据节点

| 节点类型 | 输入 | 输出 | 说明 |
|----------|------|------|------|
| SetParameter | 1个 | 1个 | 修改工位参数值 (param.xxx = value) |
| SetOutput | 1个 | 1个 | 发布数据到状态输出 (BOOl直通, 结构体双握手) |
| WaitInput | 1个 | 1个 | 阻塞等待其他工位的状态输出更新 |
| LoadRecipe | 1个 | 1个 | 加载指定配方 |
| SetVariable | 1个 | 1个 | 设置工位内局部变量 |
| CalcVariable | 1个 | 1个 | 表达式计算 (var["a"] = param.force * 0.8) |

### 流程控制节点

| 节点类型 | 输入 | 输出 | 说明 |
|----------|------|------|------|
| If | 1个 | 2个(True, False) | 条件分支 |
| Loop | 1个 | 2个(Body, Done) | 循环(次数/条件) |
| Fork | 1个 | N个(可配置) | 同工位内并行分发 |
| Join | N个 | 1个 | 等待所有分支完成后汇合 |
| Wait | 1个 | 1个 | 延时阻塞 |

### 工具节点

| 节点类型 | 输入 | 输出 | 说明 |
|----------|------|------|------|
| Log | 1个 | 1个 | 日志输出 |

### 执行策略说明

| 策略 | 行为 | 适用场景 |
|------|------|----------|
| **Sync** (阻塞) | 发送命令 → 轮询等待完成 → 继续下一个节点 | 需要确认到达后执行逻辑(如SetOutput), 单段独立运动 |
| **Async** (非阻塞) | 发送命令到板卡Buffer → 立即继续下一个节点 | 连续多段运动拼接(Blending), 减少CPU停顿 |

---

## 10. 层级 PackML 状态机 (Master + Station)

### 10.1 设计原则

```
┌──────────────────────────────────────────────────────────┐
│                  Master (System) PackML                   │
│                  系统级状态机                              │
│                                                           │
│  STOPPED → RESETING → IDLE → STARTING → EXECUTE         │
│     ↑                    ↑         ↓         ↓            │
│     └──── 急停 ──────────┘    SUSPENDED    HOLDING        │
│                                   ↑          ↓            │
│                              UNSUSPENDING   HELD          │
│                                   ↓          ↓            │
│                                EXECUTE   UNHOLDING        │
│                                              ↓            │
│                                           EXECUTE         │
└──────────┬──────────────────┬───────────────────────────┘
           │ 委派 (Delegate)    │
           ▼                    ▼
┌──────────────────┐  ┌──────────────────┐
│ Station: 取料工位  │  │ Station: 放料工位  │
│ Station PackML    │  │ Station PackML    │
│                   │  │                   │
│ STOPPED           │  │ STOPPED           │
│   ↓ Master=IDLE   │  │   ↓               │
│ IDLE (手动模式)    │  │ IDLE              │
│   ├─ Jog/Test     │  │   ├─ Jog/Test     │
│   ├─ Cylinder     │  │   └─ Cylinder     │
│   └─ SensorCheck  │  │                   │
│   ↓ En_Homing     │  │   ↓ En_Homing     │
│ HOMING            │  │ HOMING            │
│   ↓ Homed         │  │   ↓ Homed         │
│ HOMED             │  │ HOMED             │
│   ↓ Master=EXECUTE│  │   ↓ Master=EXECUTE│
│ STARTING→EXECUTE  │  │ STARTING→EXECUTE  │
│   ├─ SINGLE_STEP  │  │   ↓               │
│   ↓ alarm         │  │ HOLDING→HELD     │
│ HOLDING→HELD      │  └──────────────────┘
└──────────────────┘
            ↓ alarm notify
    ┌─────────────────┐
    │ Master receives  │
    │ alarm from 取料   │
    │ → evaluates       │
    │ → stops all?      │
    │   or just 取料?   │
    └─────────────────┘
```

**核心原则：**
- Master 决定 **何时** 可以运行（EXECUTE 状态）
- Station 决定 **怎么** 运行（自己的 FlowGraph）
- Station 报警 → 通知 Master → Master 评估决定全局响应
- 每个 Station 有独立的手动 / 回零 / 自动三阶段

### 10.2 Station 状态枚举

```cpp
enum class StationState {
    STOPPED    = 0,   // 工位禁用 (伺服Off, 气缸复位)
    IDLE       = 10,  // 空闲 (手动模式: 可Jog, 可测试气缸/传感器)
    HOMING     = 20,  // 回零中 (执行回零流程)
    HOMED      = 25,  // 回零完成 (等待Master授权进入自动)
    STARTING   = 30,  // 启动检查 (参数加载, 条件确认)
    EXECUTE    = 40,  // 自动运行 (FlowGraph 执行中)
    SINGLE_STEP= 45,  // 单步调试 (执行一步后暂停)
    SUSPENDING = 50,  // 暂停中 (等待当前步安全完成)
    SUSPENDED  = 55,  // 已暂停 (可在此时更新流程)
    UNSUSPENDING=60,  // 恢复中
    HOLDING    = 70,  // 故障停止中
    HELD       = 75,  // 已故障停止
    UNHOLDING  = 80,  // 故障恢复中
    ABORTING   = 90,  // 急停中
    ABORTED    = 95,  // 已急停
};
```

### 10.3 Station 状态转移图

```mermaid
stateDiagram-v2
    direction TB

    [*] --> STOPPED: 工位创建 / 急停

    STOPPED --> IDLE: Master=IDLE + En_Station
    STOPPED --> IDLE: Master=RESETING + 轴初始化完成

    IDLE --> HOMING: 操作员触发回零
    IDLE --> IDLE: 手动 Jog / 气缸测试

    HOMING --> HOMING: 回零执行中...
    HOMING --> HOMED: 所有轴回零完成
    HOMING --> STOPPED: 回零失败 / 报警

    HOMED --> STARTING: Master=EXECUTE + 允许启动
    HOMED --> IDLE: 操作员取消 / 手动介入

    STARTING --> EXECUTE: 参数加载OK + 条件满足
    STARTING --> IDLE: 条件不满足

    EXECUTE --> SINGLE_STEP: 单步模式触发
    EXECUTE --> SUSPENDING: 操作员暂停 / Master命令
    EXECUTE --> HOLDING: 本工位报警

    SINGLE_STEP --> SUSPENDED: 当前步执行完成
    SINGLE_STEP --> EXECUTE: 取消单步模式

    SUSPENDING --> SUSPENDED: 安全点到达
    SUSPENDED --> UNSUSPENDING: 操作员恢复 + Master允许
    UNSUSPENDING --> EXECUTE: 恢复完成
    UNSUSPENDING --> SUSPENDED: 条件不满足

    HOLDING --> HELD: 故障停止完成
    HELD --> UNHOLDING: 报警清除 + Master允许
    UNHOLDING --> EXECUTE: 恢复完成
    UNHOLDING --> HELD: 报警未清除

    EXECUTE --> ABORTING: 急停信号
    SUSPENDED --> ABORTING: 急停信号
    HELD --> ABORTING: 急停信号
    ABORTING --> ABORTED
    ABORTED --> STOPPED
```

### 10.4 StationStateManager 类

```cpp
class StationStateManager : public QObject {
    Q_OBJECT
public:
    StationStateManager(const QString& stationName);

    // 状态查询
    StationState currentState() const;
    QString stateString() const;
    bool canAcceptManualCommand() const;   // IDLE 状态
    bool canAcceptFlowCommand() const;      // EXECUTE 状态
    bool canHotReloadFlow() const;          // SUSPENDED 状态

    // 命令（来自 UI 或 Master）
    void commandEnterIdle();        // 进入空闲(手动)模式
    void commandStartHoming();      // 开始回零
    void commandStartAuto();        // 进入自动运行 (需 Master=EXECUTE)
    void commandSingleStep();       // 单步执行
    void commandSuspend();          // 暂停
    void commandUnsuspend();        // 恢复
    void commandReset();            // 复位
    void reportAlarm(int code, const QString& msg);  // 上报告警
    void clearAlarm();              // 清除报警
    void commandImmediateStop();    // 急停

signals:
    void stateChanged(StationState oldState, StationState newState);
    void alarmReported(int alarmCode, const QString& stationName, const QString& msg);
    void alarmCleared(const QString& stationName);
    void homingCompleted();

private:
    void evaluate();
    QString m_stationName;
    StationState m_state = StationState::STOPPED;
    int m_statusCode = 0;
    bool m_bAlarm = false;
    int m_alarmCode = 0;
    QString m_alarmMsg;

    // 手动模式下的直接控制接口
    // (jog, cylinder, sensor check 直接操作 IMotionEngine)
};
```

### 10.5 Master ↔ Station 层级关系

```
                    Master SystemStateManager
                    ┌─────────────────────────┐
                    │  EXECUTE state           │
                    │  → delegates to stations  │
                    └────────┬───────┬────────┘
                             │       │
              ┌──────────────┘       └──────────────┐
              ▼                                      ▼
    StationStateManager (取料)              StationStateManager (放料)
    ┌─────────────────────────┐    ┌─────────────────────────┐
    │ EXECUTE→FlowGraph 运行   │    │ EXECUTE→FlowGraph 运行    │
    │                         │    │                          │
    │ 报警! → HOLDING→HELD    │    │                          │
    │ ↑ signal: alarmReported │    │                          │
    └───────────┬─────────────┘    └──────────────────────────┘
                │
                ▼ alarmReported(1001, "取料工位", "取料超时")
    ┌──────────────────────────────────────────┐
    │ Master 收到告警，评估:                      │
    │                                            │
    │ if alarmCode in CriticalAlarms:            │
    │   → 所有工位 commandSuspend()              │
    │   → Master HOLDING → HELD                 │
    │ else:                                      │
    │   → 仅取料工位已自行进入 HELD              │
    │   → 其他工位继续运行                       │
    │   → 但 Master bAutoCon=false              │
    └──────────────────────────────────────────┘
```

### 10.6 Master 评估告警等级

```cpp
// SystemStateManager 收到 Station 告警时的处理
void SystemStateManager::onStationAlarm(int code, 
                                         const QString& station, 
                                         const QString& msg) {
    AlarmLevel level = classifyAlarm(code);
    
    switch (level) {
    case AlarmLevel::CRITICAL:
        // 全局停止：急停、安全门打开、总线断开
        m_alarmList.append({station, code, msg});
        transitionTo(MachineState::HOLDING, 
            QString("工位[%1]严重告警: %2").arg(station).arg(msg));
        // → 所有工位立刻停止
        break;
        
    case AlarmLevel::STATION:
        // 仅该工位停止：超时、限位、伺服故障
        // 该工位已自进入 HELD，其他工位继续
        // 但标记 bAutoCon=false，不允许新的启动
        m_bAutoCon = false;
        m_alarmList.append({station, code, msg});
        qWarning() << "Station alarm:" << station << code << msg;
        // Master 保持在 EXECUTE，但禁止新工位启动
        break;
        
    case AlarmLevel::WARNING:
        // 仅警告，不停机
        m_warningList.append({station, code, msg});
        break;
    }
}
```

---

## 11. 工位三阶段流程模型 (手动/回零/自动)

### 11.1 三阶段总览

```mermaid
stateDiagram-v2
    direction LR

    state "手动控制" as MANUAL {
        [*] --> JOG: 点动轴
        JOG --> CYLINDER: 测试气缸
        CYLINDER --> SENSOR: 检查传感器
        SENSOR --> [*]
    }

    state "初始化回零" as HOMING {
        [*] --> HOME_AXIS0: 轴0回零
        HOME_AXIS0 --> HOME_AXIS1: 轴1回零
        HOME_AXIS1 --> HOME_AXIS2: 轴2回零
        HOME_AXIS2 --> HOME_ALL_OK: 全部回零完成
        HOME_ALL_OK --> [*]
    }

    state "自动运行" as AUTO {
        [*] --> FLOW_EXEC: FlowGraph 执行
        FLOW_EXEC --> SINGLE: 单步调试
        SINGLE --> FLOW_EXEC: 下一步
        FLOW_EXEC --> CYCLE_DONE: 循环完成
        CYCLE_DONE --> FLOW_EXEC: 下一循环
    }

    [*] --> MANUAL: IDLE 状态
    MANUAL --> HOMING: 触发回零
    HOMING --> AUTO: Master=EXECUTE
    AUTO --> MANUAL: 手动介入
    AUTO --> [*]: 生产完成
```

### 11.2 阶段一：手动控制 (IDLE 状态)

操作员在 IDLE 状态下可直接操作硬件：

| 操作 | 接口 | 说明 |
|------|------|------|
| 轴点动 (Jog+, Jog-) | `IMotionEngine::moveJog()` | 按住移动，松开停止 |
| 轴移动到指定位置 | `IMotionEngine::moveAbs()` | 手动定位 |
| 气缸伸出/缩回 | `IMotionEngine::setDO()` | IO 输出控制 |
| 传感器检查 | `IMotionEngine::getDI()` | 读取 IO 输入状态 |
| 伺服使能/去使能 | `IMotionEngine::setServo()` | 轴使能控制 |

```cpp
// 手动控制不经过 FlowGraph，直接操作 IMotionEngine
class StationManualController {
public:
    void jogPositive(int axis, double velocity);
    void jogNegative(int axis, double velocity);
    void jogStop(int axis);
    void moveTo(int axis, double target, double velocity);
    void setCylinder(int ioPort, bool extend);
    void setServo(int axis, bool on);
    bool readSensor(int ioPort);
    
    // 手动模式下的安全限制
    bool canJog() const {
        return m_stationSM->currentState() == StationState::IDLE;
    }
};
```

### 11.3 阶段二：初始化回零 (HOMING 状态)

回零流程可以是以下形式之一：

```
方式 A: 自动生成回零流程（推荐）
  ┌────────────────────────────────────────────────┐
  │  根据 Station 配置的 assignedAxes 自动生成       │
  │                                                  │
  │  Start → Home(0) → Home(1) → Home(2) → End      │
  │                                                  │
  │  回零参数从 StationParam 中读取:                  │
  │    param.homingSpeed_0 = 100                     │
  │    param.homingOffset_0 = 0                      │
  │    param.homingMode_0  = 1  (限位+Index)         │
  │                                                  │
  │  回零完成后自动设置 HOMED 状态                    │
  └────────────────────────────────────────────────┘

方式 B: 用户自定义回零流程
  ┌────────────────────────────────────────────────┐
  │  操作员在流程编辑器中编辑 homingFlow              │
  │                                                  │
  │  Start → Home(0) → Wait(500) →                   │
  │  Home(1) → SetOutput("homed") → End             │
  └────────────────────────────────────────────────┘
```

```cpp
// 自动生成回零流程
FlowGraphData StationHomingBuilder::buildDefaultHoming(
    const StationDef& station) {
    FlowGraphData graph;
    graph.name = station.name + "_Homing";
    
    QPointF pos(100, 100);
    
    // Start 节点
    FlowNode startNode = createNode("Start", pos);
    graph.nodes.append(startNode);
    pos.ry() += 100;

    QUuid prevId = startNode.id;
    
    // 为每个分配轴创建 Home 节点
    for (int i = 0; i < station.axes.size(); i++) {
        FlowNode homeNode = createNode("Home", pos);
        homeNode.parameters["axis"] = station.axes[i];
        homeNode.parameters["homingMode"] = station.homingMode;
        graph.nodes.append(homeNode);
        
        graph.connections.append(
            createConnection(prevId, 0, homeNode.id, 0));
        prevId = homeNode.id;
        pos.ry() += 100;
    }

    // End 节点
    FlowNode endNode = createNode("End", pos);
    graph.nodes.append(endNode);
    graph.connections.append(
        createConnection(prevId, 0, endNode.id, 0));

    return graph;
}
```

### 11.4 阶段三：自动运行 (EXECUTE 状态)

自动运行支持三种模式：

| 模式 | 行为 | 触发方式 |
|------|------|----------|
| **连续运行** | FlowGraph 完整执行 | 点击 ▶ "运行" |
| **单步调试** | 每点一次执行一个节点后暂停 | 点击 ⏭ "单步" |
| **断点运行** | 运行到标记断点的节点后暂停 | 在节点右键 "设置断点" |

```cpp
class FlowExecutor {
public:
    // 连续运行
    void startContinuous();
    
    // 单步调试
    void startSingleStep();
    void executeNextStep();  // 执行当前节点，然后暂停
    
    // 断点支持
    void setBreakpoint(const QUuid& nodeId);
    void clearBreakpoint(const QUuid& nodeId);
    QList<QUuid> breakpoints() const;

private:
    void executeNode(const FlowNode& node);
    void afterNodeComplete() {
        if (m_mode == ExecutionMode::SINGLE_STEP) {
            m_paused = true;
            // 通知 StationStateManager: SINGLE_STEP → SUSPENDED
            emit singleStepComplete(m_currentNodeId);
        } else if (m_mode == ExecutionMode::CONTINUOUS) {
            // 检查是否有断点
            if (m_breakpoints.contains(nextNodeId())) {
                m_paused = true;
                emit breakpointHit(nextNodeId());
            } else {
                executeNext(node);
            }
        }
    }
};
```

### 11.5 单步调试时序

```mermaid
sequenceDiagram
    actor Op as 操作员
    participant UI as FlowEditorView
    participant SSM as StationStateManager
    participant FE as FlowExecutor
    participant ME as IMotionEngine

    Op->>UI: 点击 "单步调试"
    UI->>SSM: commandSingleStep()
    SSM->>FE: startSingleStep()
    Note over SSM: EXECUTE→SINGLE_STEP

    loop 每点击一次 "下一步"
        Op->>UI: 点击 "下一步"
        UI->>FE: executeNextStep()

        FE->>ME: MoveAbs(0, 100, 500)
        FE->>ME: poll isMoving...
        ME-->>FE: isMoving=false

        FE-->>UI: stepComplete(Node#3)
        UI-->>Op: 高亮当前节点, 显示 "Node#3 完成"
        Note over SSM: SINGLE_STEP → 等待下一指令
    end

    Op->>UI: 点击 "连续运行"
    UI->>SSM: commandStartAuto()
    SSM->>FE: resumeContinuous()
    Note over SSM: → EXECUTE (连续运行)
```

---

## 12. 告警传播协议 (Station → Master)

### 12.1 告警等级

```cpp
enum class AlarmLevel {
    WARNING,   // 警告: 仅记录日志，不停机
    STATION,   // 工位级: 该工位停止，其他继续
    CRITICAL,  // 严重: 所有工位停止 (急停/安全)
};

enum class AlarmCategory {
    MOTION,       // 运动控制告警 (超时, 限位, 跟随误差)
    IO,           // IO 告警 (气缸不到位, 传感器异常)
    COMMUNICATION,// 通信告警 (总线断开, 从站丢失)
    SAFETY,       // 安全告警 (安全门, 光幕)
    SYSTEM,       // 系统告警 (参数异常, 配方错误)
};

struct AlarmInfo {
    int code;              // 告警码
    AlarmLevel level;      // 等级
    AlarmCategory category;// 类别
    QString station;       // 来源工位
    QString message;       // 描述
    qint64 timestamp;      // 时间戳
};
```

### 12.2 预定义告警码表

```cpp
const QMap<int, AlarmInfo> ALARM_TABLE = {
    // 运动类
    {1001, {WARNING,   MOTION, "*", "轴跟随误差超限"}},
    {1002, {STATION,   MOTION, "*", "轴运动超时"}},
    {1003, {STATION,   MOTION, "*", "轴正向限位触发"}},
    {1004, {STATION,   MOTION, "*", "轴负向限位触发"}},
    {1005, {CRITICAL,  MOTION, "*", "伺服驱动器故障"}},
    
    // IO 类
    {2001, {WARNING,   IO,     "*", "气缸到位超时"}},
    {2002, {STATION,   IO,     "*", "传感器异常"}},
    {2003, {STATION,   IO,     "*", "气缸未到位"}},
    
    // 通信类
    {3001, {CRITICAL,  COMMUNICATION, "*", "EtherCAT 总线断开"}},
    {3002, {CRITICAL,  COMMUNICATION, "*", "从站丢失"}},
    {3003, {STATION,   COMMUNICATION, "*", "通信超时"}},
    
    // 安全类
    {4001, {CRITICAL,  SAFETY,  "*", "急停按钮按下"}},
    {4002, {CRITICAL,  SAFETY,  "*", "安全门打开"}},
    {4003, {CRITICAL,  SAFETY,  "*", "光幕触发"}},
    
    // 系统类
    {5001, {STATION,   SYSTEM,  "*", "工位参数异常"}},
    {5002, {WARNING,   SYSTEM,  "*", "配方切换失败"}},
    {5003, {STATION,   SYSTEM,  "*", "流程执行异常"}},
};
```

### 12.3 告警路径图

```mermaid
sequenceDiagram
    participant AXIS as 硬件轴
    participant ME as IMotionEngine
    participant FE as FlowExecutor
    participant SSM as StationStateManager
    participant MSM as SystemStateManager<br/>(Master)
    participant UI as MainWindow

    rect rgb(255, 230, 230)
        Note over AXIS,UI: === 工位级告警 (STATION level) ===

        AXIS->>ME: 跟随误差2000 > 阈值1000
        ME->>FE: getAxisState(0).isAlarm=true

        FE->>SSM: reportAlarm(1001, "取料轴跟随误差超限")

        SSM->>SSM: m_bAlarm=true, evaluate()
        Note over SSM: EXECUTE→HOLDING→HELD

        SSM-->>MSM: alarmReported(1001, "取料工位", "跟随误差超限")

        MSM->>MSM: classifyAlarm(1001)→STATION
        Note over MSM: STATION级别: 仅取料停止, 其他工位继续
        MSM->>MSM: m_bAutoCon=false (禁止新启动)
        MSM-->>UI: 告警通知 (工位:取料, 码:1001)

        UI->>UI: 弹窗: "取料工位告警[1001]: 跟随误差超限"
    end

    rect rgb(255, 200, 200)
        Note over AXIS,UI: === 严重告警 (CRITICAL level) ===

        AXIS->>ME: 安全门信号=OFF
        ME->>FE: getAxisState() DI检测

        FE->>SSM: reportAlarm(4002, "安全门打开")

        SSM->>SSM: EXECUTE→HOLDING→HELD
        SSM-->>MSM: alarmReported(4002, "取料工位", "安全门打开")

        MSM->>MSM: classifyAlarm(4002)→CRITICAL
        Note over MSM: 严重: 所有工位停止!
        MSM->>MSM: EXECUTE→HOLDING→HELD
        MSM-->>MSM: 通知所有其他工位: commandSuspend()
    end
```

### 12.4 告警恢复流程

```
  工位: HELD 状态
    │
    │  操作员在 UI 确认 "清除告警"
    │  操作员检查并修复问题
    ▼
  clearAlarm()
    │
    │  StationStateManager: m_bAlarm=false
    │  → evaluate() → UNHOLDING
    │
    ▼
  Master: 收到 alarmCleared("取料工位")
    │
    │  evaluate(): 检查所有工位
    │  全部 HELD 已清除? → m_bAutoCon=true
    │
    ▼
  工位: UNHOLDING → (Master=EXECUTE) → EXECUTE
    │  工位从暂停点继续运行
    ▼
  ✅ 恢复正常生产
```

---

## 附录更新: 完整 C++ 类清单

| 层 | 类 | 文件 | 职责 |
|----|-----|------|------|
| **Master** | `SystemStateManager` | `core/SystemStateManager.h/cpp` | 全局 PackML 状态机 |
| **Master** | `AlarmManager` | `core/AlarmManager.h/cpp` | 告警登记/分级/清除 |
| **Station** | `StationStateManager` | `core/StationStateManager.h/cpp` | 单工位 PackML 状态机 |
| **Station** | `StationManualController` | `core/StationManualController.h/cpp` | 手动模式直接控制 |
| **Station** | `StationHomingBuilder` | `core/StationHomingBuilder.h/cpp` | 自动生成回零流程 |
| **Station** | `FlowExecutor` | `core/FlowExecutor.h/cpp` | 流程遍历执行(连续/单步/断点) |
| **Runtime** | `StationGroupExecutor` | `core/StationGroupExecutor.h/cpp` | 多工位并行调度 + 热更新 |
| **Runtime** | `StationRuntimeManager` | `core/StationRuntimeManager.h/cpp` | 参数表 + Input/Output 路由 |
| **Runtime** | `SignalChannel` | `core/SignalChannel.h/cpp` | 双握手通道 + 4种模式 |
| **Config** | `StationDef` / `StationGroupDef` | `core/StationDef.h` | 工位配置数据结构 |
| **Graph** | `FlowGraphData` / `FlowNode` | `core/FlowGraph.h` | 有向图数据结构 |
| **Graph** | `FlowCompiler` | `core/FlowCompiler.h/cpp` | 拓扑排序 + 流程验证 |
| **Graph** | `FlowSerializer` | `core/FlowSerializer.h/cpp` | JSON 序列化 |
| **UI** | `FlowEditorView` | `ui/flow/FlowEditorView.h/cpp` | 流程编辑器主组件 |
| **UI** | `StationTabBar` | `ui/flow/StationTabBar.h/cpp` | 工位切换标签(含状态指示灯) |
| **UI** | `StationConfigDialog` | `ui/flow/StationConfigDialog.h/cpp` | 工位参数/输入输出/配方配置 |
| **UI** | `StateIndicatorWidget` | `ui/widgets/StateIndicatorWidget.h/cpp` | PackML 状态可视化 |