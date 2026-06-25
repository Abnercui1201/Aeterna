# Aeterna 架构设计图 (Mermaid)

## 1. 平台架构总览图

```mermaid
graph TB
    subgraph Bootstrap["引导层 Bootstrap"]
        APP["Application<br/>单例·服务提供者"]
        SB["ServiceBus<br/>单例·DI容器"]
    end

    subgraph CoreEngine["核心引擎层"]
        SGE["StationGroupExecutor<br/>组合模式·任务单元"]
        FE["FlowExecutor<br/>流程执行器"]
        FC["FlowCompiler<br/>BFS编译器"]
        PML["PackMLStateMachine<br/>ISA-TR88状态机"]
        SSM["SystemStateManager<br/>单例·系统级状态机"]
        CR["CommandRouter<br/>命令路由器"]
        AM["AlarmManager<br/>报警管理器"]
        CSM["CoorSysManager<br/>坐标系管理器"]
    end

    subgraph DataLayer["数据层"]
        ACT["AtomicChannelTable<br/>无锁通道·DoubleHandshake"]
        FPT["FixedParamTable&lt;64&gt;<br/>固定参数表·原子操作"]
        VR["VariableResolver<br/>$param/$Recipe/$Channel/$Global"]
        CSD["CoorSysDef<br/>轴映射+命名位置"]
        SAD["StationAxisDef<br/>18字段轴参数"]
        AB["ArrayBuffer<br/>产品缓冲·矩阵式"]
    end

    subgraph PluginLayer["插件层 SPI"]
        IME["«interface»<br/>IMotionEngine"]
        ITC["«interface»<br/>ITaskCmd"]
        TCR["TaskCmdRegistry<br/>策略注册器"]
        PM["PluginManager<br/>插件加载器"]
    end

    subgraph UtilLayer["工具层"]
        DT["DelayerTimer<br/>非阻塞延时"]
        ED["EdgeDetector<br/>边沿检测"]
        TP["TrajectoryPlanner<br/>七段速S曲线"]
        OSM["OscilloscopeManager<br/>示波器采集"]
        PSS["ProductionStatsService<br/>生产统计"]
    end

    subgraph AdapterLayer["适配层"]
        MHB["MotionHandlerBridge<br/>仿真/硬件双模式"]
    end

    subgraph MVCLayer["MVC框架层"]
        BM["BaseModel"]
        BV["BaseView"]
        BC["BaseController"]
        SM["StationModel"]
        SDW["StationDashboardWidget"]
        SC["StationController"]
        MVCM["MVCManager"]
    end

    subgraph UILayer["UI层"]
        MWC["MainWindow"]
        FEW["FlowEditorWidget"]
        NR["NodeRegistry<br/>15+节点类型"]
        MCP["ManualControlPanel"]
        RCP["RunControlPanel"]
        STW["StationTreeWidget"]
    end

    APP --> SB
    APP --> SGE
    APP --> SSM
    APP --> MHB
    APP --> CR
    APP --> CSM
    APP --> MVCM

    SGE --> PML
    SGE --> FE
    SGE --> AM
    SGE --> ACT
    SGE --> FPT
    SGE --> AB
    SGE --> MHB
    SGE --> TCR

    FE --> VR
    FE --> DT
    FE --> ED
    FE --> TCR

    MHB --> IME
    MHB --> CSM
    MHB --> TP
    MHB --> SAD

    IME -.->|实现| SE["SimulationEngine"]

    BM --> SM
    BV --> SDW
    BC --> SC
    SM --> FPT
    SC --> SGE
    SDW --> SM

    MWC --> CR
    MWC --> SDW
    MWC --> FEW
    MWC --> MCP
    FEW --> NR
    FEW --> SGE

    SSM --> PML
    SGE -->|alarmRaised| SSM

    classDef interface fill:#e1f5fe,stroke:#0288d1,stroke-dasharray: 5 5
    classDef singleton fill:#fff3e0,stroke:#ef6c00
    classDef core fill:#e8f5e9,stroke:#2e7d32
    classDef data fill:#f3e5f5,stroke:#7b1fa2
    classDef ui fill:#fce4ec,stroke:#c62828
    classDef util fill:#f5f5f5,stroke:#616161

    class IME,ITC interface
    class APP,SB,SSM singleton
    class SGE,FE,FC,PML,CR,AM,CSM,MHB core
    class ACT,FPT,VR,CSD,SAD,AB data
    class MWC,FEW,NR,MCP,RCP,STW,SDW,SM,SC ui
    class DT,ED,TP,OSM,PSS util
```

## 2. 核心类图

```mermaid
classDiagram
    direction TB

    class IMotionEngine {
        <<interface>>
        +initialize(config) bool
        +release()
        +moveAbs(axis, pos, vel) bool
        +moveRel(axis, dist, vel) bool
        +moveJog(axis, dir) bool
        +stop(axis) bool
        +home(axis) bool
        +getAxisState(axis) AxisState
        +setServo(axis, on) bool
        +clearAlarm(axis) bool
        +lineInterpolation(axes, targets, vel) bool
        +arcInterpolation(...) bool
    }

    class SimulationEngine {
        -QMap~int,SimAxisState~ m_axes
        -QMap~int,PlaybackState~ m_playbacks
        -QReadWriteLock m_axesLock
        -QTimer* m_jogTimer
        -QTimer* m_playbackTimer
        +moveAbs(axis, pos, vel) bool
        +moveRel(axis, dist, vel) bool
        +moveJog(axis, dir) bool
        +stop(axis) bool
        +home(axis) bool
        +getAxisState(axis) AxisState
        +simulateMotion(axis, target, vel, acc, jerk)
        +playbackTrajectory(axis, result)
    }

    class ITaskCmd {
        <<interface>>
        +nodeType() QString
        +caption() QString
        +execute(step, executor) bool
    }

    class TaskCmdRegistry {
        -QMap~QString,ITaskCmd*~ m_cmds
        +registerCmd(cmd)
        +unregisterCmd(nodeType)
        +findCmd(nodeType) ITaskCmd*
        +hasCmd(nodeType) bool
        +registeredTypes() QStringList
    }

    class PackMLStateMachine {
        -atomic~PackMLState~ m_currentState
        -recursive_mutex m_mutex
        -StateChangeCallback m_callback
        +transition(cmd) bool
        +canTransition(cmd) bool
        +autoAdvance(targetState) bool
        +changeState(newState)
        +isRunning() bool
        +isSuspended() bool
        +isHeld() bool
        +getState() PackMLState
    }

    class StationGroupExecutor {
        -PackMLStateMachine m_stateMachine
        -QList~StationGroupExecutor*~ m_children
        -QMap~QString,FlowExecutor*~ m_flowExecutors
        -QMap~QString,RecipeManager*~ m_recipeManagers
        -QMap~QString,FixedParamTable~64~*~* m_paramTables
        -QMap~QString,ArrayBuffer*~ m_productBuffers
        -AlarmManager* m_alarmMgr
        -MotionHandlerBridge* m_motionBridge
        -TaskCmdRegistry* m_cmdRegistry
        -AtomicChannelTable m_channelTable
        -StationGroupDef m_groupDef
        +configure(groupDef)
        +initialize() bool
        +shutdown()
        +startAll() / stopAll() / abortAll()
        +holdAll() / unholdAll()
        +loadFlowForStation(name, flow)
        +startStation(name) bool
        +writeChannel(station, channel, val)
        +axisId(station, axisName) int
        +axisDef(station, axisName) StationAxisDef
        +paramTable(station) FixedParamTable~64~*
        +productBuffer(station) ArrayBuffer*
    }

    class FlowExecutor {
        -PackMLStateMachine* m_stateMachine
        -TaskCmdRegistry* m_cmdRegistry
        -VariableResolver m_resolver
        -CompiledFlow m_compiledFlow
        -MotionStepHandler m_motionHandler
        -WaitConditionHandler m_waitHandler
        -IOHandler m_ioHandler
        -QThread* m_workerThread
        +loadFlow(flow)
        +start() / requestPause() / requestResume()
        +requestStop() / requestAbort()
        +bindResolver(table, channels, recipeMgr)
        +setMotionHandler(handler)
        +setWaitHandler(handler)
        +setIOHandler(handler)
        +setTaskCmdRegistry(registry)
        -executeLoop()
        -executeStep(step) bool
        -resolveNextStep(idx, step) int
        -resolveStepVars(step) CompiledFlowStep
    }

    class MotionHandlerBridge {
        -IMotionEngine* m_engine
        -AlarmManager* m_alarmMgr
        -StationGroupExecutor* m_executor
        -CoorSysManager* m_coorSysMgr
        -QMap~int,double~ m_simPositions
        +handleMotionStep(step)
        +handleWaitCondition(step) bool
        +handleIOOutput(step)
        +setStationGroupExecutor(executor)
        +setCoorSysManager(mgr)
        +isSimulationMode() bool
        -handleSimulationStep(step)
        -handleHardwareStep(step)
        -handleCoorSysMove(step)
        -resolveAxisId(step) int
        -resolveAxisIdByName(name) int
    }

    class VariableResolver {
        -FixedParamTable~64~* m_paramTable
        -QMap~QString,ChannelSlot*~ m_channels
        -RecipeManager* m_recipeMgr
        -QMap~QString,QVariant~ m_globalVars
        +bindStation(table, channels, recipeMgr)
        +parse(expr) QVariant
        +resolveDouble(expr) double
        +resolveInt(expr) int
        +resolveBool(expr) bool
        +isVariable(expr) bool
        +hasChannel(name) bool
    }

    class AlarmManager {
        -QMap~int,AlarmCodeInfo~ m_alarmCodes
        -QList~AlarmRecord~ m_records
        +registerAlarmCode(code, level, msg)
        +raiseAlarm(code, station, detail) int64_t
        +acknowledge(alarmId, user)
        +clearAlarm(alarmId)
        +clearAlarmByCode(code)
        +activeAlarms() QList~AlarmRecord~
        +hasActiveStopAlarm() bool
    }

    class SystemStateManager {
        -PackMLStateMachine m_stateMachine
        -StationGroupExecutor* m_executor
        -SystemMode m_currentMode
        -atomic~bool~ m_maintenanceMode
        +instance() SystemStateManager&
        +reset() / start() / stop() / abort()
        +hold() / unhold() / suspend() / unsuspend()
        +setStationGroupExecutor(executor)
        +onStationAlarm(station, code, msg, level)
        +onStationAlarmCleared(station, code)
    }

    class CommandRouter {
        +routeCommand(source, command, params)
        -checkMode(command) bool
        -checkState(command) bool
        -systemStateMgr() SystemStateManager*
        -stationExecutor() StationGroupExecutor*
    }

    class CoorSysManager {
        -QMap~QString,QMap~QString,CoorSysDef~~ m_coorsys
        +addCoorSys(def)
        +coorSys(station, name) CoorSysDef
        +resolvePosition(station, coorSys, posName) QMap
        +toJson() / fromJson()
    }

    class ArrayBuffer {
        -int m_rows, m_cols
        -QVector~ProductSlot~ m_slots
        +findEmpty() int
        +findByState(state) int
        +setState(index, state)
        +setSlotData(index, data)
        +isFull() / isEmpty() bool
        +toJson() / fromJson()
    }

    class FixedParamTable {
        <<template> MaxParams : size_t
        -ParamSlot m_slots[MaxParams]
        -atomic~uint32_t~ m_version
        +define(name, type, unit, default) int
        +set(index, value) bool
        +get(index) QVariant
        +isDirty(index) bool
        +toJson() / fromJson()
    }

    class AtomicChannelTable {
        -ChannelSlot m_slots[256]
        +find(station, name) ChannelSlot*
        +allocate(station, name, mode) ChannelSlot*
        +reset()
    }

    IMotionEngine <|.. SimulationEngine : implements
    ITaskCmd <|.. UserTaskCmd : implements

    StationGroupExecutor *-- PackMLStateMachine : m_stateMachine
    StationGroupExecutor o-- FlowExecutor : m_flowExecutors
    StationGroupExecutor o-- AlarmManager : m_alarmMgr
    StationGroupExecutor o-- MotionHandlerBridge : m_motionBridge
    StationGroupExecutor o-- TaskCmdRegistry : m_cmdRegistry
    StationGroupExecutor *-- AtomicChannelTable : m_channelTable
    StationGroupExecutor o-- FixedParamTable : m_paramTables
    StationGroupExecutor o-- ArrayBuffer : m_productBuffers
    StationGroupExecutor "parent" o-- "children" StationGroupExecutor : m_children

    FlowExecutor *-- VariableResolver : m_resolver
    FlowExecutor o-- PackMLStateMachine : m_stateMachine
    FlowExecutor o-- TaskCmdRegistry : m_cmdRegistry

    MotionHandlerBridge o-- IMotionEngine : m_engine
    MotionHandlerBridge o-- AlarmManager : m_alarmMgr
    MotionHandlerBridge o-- StationGroupExecutor : m_executor
    MotionHandlerBridge o-- CoorSysManager : m_coorSysMgr

    VariableResolver o-- FixedParamTable : m_paramTable
    VariableResolver o-- ChannelSlot : m_channels

    SystemStateManager *-- PackMLStateMachine : m_stateMachine

    TaskCmdRegistry o-- ITaskCmd : m_cmds
```

## 3. MVC 类图

```mermaid
classDiagram
    direction TB

    class BaseModel {
        <<abstract>>
        #QMap~QString,QVariant~ m_data
        #QMap~QString,Validator~ m_validators
        #QTimer* m_autoSaveTimer
        +setData(key, value)
        +getData(key) QVariant
        +setDataBatch(data)
        +clearData()
        +setValidator(key, validator)
        +enableAutoSave(interval)
        +saveData() / loadData()
        signal: dataChanged()
        signal: dataBatchChanged()
        signal: dataValidationFailed(key, error)
    }

    class BaseView {
        <<abstract>>
        #BaseModel* m_model
        #BaseController* m_controller
        #QMap m_dataBindings
        +setModel(model)
        +setController(controller)
        +bindData(key, widget, property)
        +updateView()*
        signal: userAction(action, params)
        signal: viewEvent(event, params)
        slot: onModelDataChanged()
    }

    class BaseController {
        <<abstract>>
        #BaseModel* m_model
        #BaseView* m_view
        #ThreadManager* m_threadManager
        +setModel(model)
        +setView(view)
        +handleUserAction(action, params)*
        +executeBusinessLogic()*
        signal: actionCompleted()
        signal: errorOccurred(error)
        slot: onViewEvent(event, params)
        slot: onModelDataChanged()
    }

    class StationModel {
        -PackMLState m_currentState
        -FixedParamTable~64~* m_paramTable
        -QHash~int,AxisStateData~ m_axisStates
        +setState(state)
        +setParamValue(name, value)
        +syncToParamTable()
        +syncFromParamTable()
        signal: stationStateChanged()
        signal: packMLStateChanged()
        signal: paramValueChanged(name, value)
        signal: axisStateChanged(axis, data)
    }

    class StationDashboardWidget {
        -StationModel* m_model
        -QPushButton* m_btnStart/Stop/Abort/Reset
        -QLabel* m_lblState/Station/Step
        +updateView()
        +setStationModel(model)
        signal: startRequested()
        signal: stopRequested()
        signal: abortRequested()
        signal: resetRequested()
        signal: paramValueChanged(name, value)
        slot: onStartClicked()
        slot: onStopClicked()
        slot: onParamValueChanged()
    }

    class StationController {
        -StationGroupExecutor* m_executor
        -QTimer* m_updateTimer
        +onStart()
        +onStop()
        +onAbort()
        +onReset()
        +onClearAlarm()
        +setParamValue(name, value)
        +loadFlowForStation(station, flow)
        +compileAndLoadFlow(station, graphData)
        signal: commandSent(cmd)
        signal: paramChanged(name, value)
        signal: flowLoaded(station)
        slot: onExecutorStateChanged()
        slot: onStationAlarm()
        slot: onStationAlarmCleared()
    }

    class MVCManager {
        -QMap~QString,MVCTriple~ m_triples
        +registerMVC(name, model, view, controller)
        +connectMVC(name)
        +getTriple(name) MVCTriple
    }

    BaseModel <|-- StationModel
    BaseView <|-- StationDashboardWidget
    BaseController <|-- StationController

    StationModel : FixedParamTable~64~* m_paramTable
    StationController : StationGroupExecutor* m_executor
    StationDashboardWidget : StationModel* m_model

    MVCManager --> BaseModel : manages
    MVCManager --> BaseView : manages
    MVCManager --> BaseController : manages
```

## 4. 流程执行时序图

```mermaid
sequenceDiagram
    actor User
    participant FEW as FlowEditorWidget
    participant FC as FlowCompiler
    participant SC as StationController
    participant SGE as StationGroupExecutor
    participant FE as FlowExecutor
    participant VR as VariableResolver
    participant MHB as MotionHandlerBridge
    participant CSM as CoorSysManager
    participant IME as IMotionEngine
    participant DT as DelayerTimer
    participant ED as EdgeDetector

    User->>FEW: 点击"编译并运行"
    FEW->>FC: compile(flowGraphData)
    FC->>FC: BFS拓扑排序 + 环检测
    FC-->>FEW: CompiledFlow

    FEW->>SC: compileAndLoadFlow(station, graphData)
    SC->>SGE: loadFlowForStation(station, compiledFlow)
    SGE->>FE: new FlowExecutor()
    SGE->>FE: loadFlow(compiledFlow)
    SGE->>FE: setMotionHandler(bridge)
    SGE->>FE: setWaitHandler(bridge)
    SGE->>FE: setIOHandler(bridge)
    SGE->>FE: setTaskCmdRegistry(registry)
    SGE->>FE: bindResolver(paramTable, channels, recipeMgr)

    SC->>SGE: startStation(station)
    SGE->>FE: start()
    FE->>FE: executeLoop() [while循环]

    loop 每个步骤
        FE->>VR: resolveStepVars(step) 解析$param/$Channel变量
        VR-->>FE: resolvedStep

        alt WaitTime / CylinderCtrl
            FE->>DT: start(duration)
            loop 轮询直到完成
                DT->>DT: isElapsed()?
                FE->>FE: 检查暂停/中止请求
            end
            DT-->>FE: 延时完成

        else WaitCondition (edge=rising)
            FE->>ED: update(conditionResult)
            ED-->>FE: RisingEdge / NoEdge
            loop 等待边沿触发
                FE->>MHB: handleWaitCondition(step)
                MHB->>SGE: findChannel(station, chName)
                SGE-->>MHB: ChannelSlot*
                MHB->>MHB: 读取slot值 + 比较运算符
                MHB-->>FE: conditionMet
                FE->>ED: update(conditionMet)
            end

        else MoveAbs / MoveRel
            FE->>MHB: handleMotionStep(step)
            MHB->>SGE: axisId(station, axisName)
            SGE-->>MHB: axisId
            MHB->>SGE: axisDef(station, axisName)
            SGE-->>MHB: StationAxisDef (默认速度/加速度)
            alt 仿真模式
                MHB->>MHB: handleSimulationStep(step)
                MHB->>MHB: TrajectoryPlanner生成轨迹
                MHB->>MHB: QTimer异步回放
            else 硬件模式
                MHB->>IME: moveAbs(axis, pos, vel)
                IME-->>MHB: 非阻塞返回
                MHB->>IME: waitForHardwareMotionDone(axis)
            end

        else MoveCoorSys
            FE->>MHB: handleMotionStep(step)
            MHB->>CSM: resolvePosition(station, coorSys, posName)
            CSM-->>MHB: QMap<物理轴, 位置>
            MHB->>MHB: handleCoorSysMoveSimulation/Hardware
            loop 每个物理轴
                MHB->>IME: moveAbs(axis, pos, vel)
            end

        else IOOutput
            FE->>MHB: handleIOOutput(step)
            MHB->>SGE: writeChannel(station, channel, value)
            SGE->>SGE: 路由到目标slot

        else ITaskCmd插件
            FE->>FE: m_cmdRegistry->findCmd(nodeType)
            FE->>FE: cmd->execute(step, this)
        end

        FE->>FE: resolveNextStep(currentIdx, step)
        alt 分支节点
            FE->>FE: evaluateCondition → 跳转目标步骤
        else 循环节点
            FE->>FE: 计数器/条件判断 → 回跳
        else 顺序节点
            FE->>FE: currentIdx++
        end
    end

    FE-->>SGE: flowCompleted(station, success, error)
    SGE-->>SC: flowCompleted signal
    SC-->>User: 更新StationModel → UI刷新
```

## 5. 报警传播时序图

```mermaid
sequenceDiagram
    participant FE as FlowExecutor
    participant MHB as MotionHandlerBridge
    participant AM as AlarmManager
    participant SGE as StationGroupExecutor
    participant SSM as SystemStateManager
    participant SC as StationController
    participant SM as StationModel
    participant SDW as StationDashboardWidget

    FE->>MHB: handleMotionStep(step) 返回异常
    MHB->>AM: raiseAlarm(code, station, detail)
    AM-->>SGE: alarmRaised(alarmId, code, level, station, msg)

    SGE->>SGE: handleStationAlarm()
    SGE->>SGE: m_stateMachine.transition(Abort/Stop)

    alt 报警级别 = Warning
        SGE->>SSM: alarmPropagationToSystem(station, code, msg, Warning)
        SSM->>SSM: 仅记录日志
    else 报警级别 = Error
        SGE->>SSM: alarmPropagationToSystem(station, code, msg, Error)
        SSM->>SSM: 自动触发Stop
        SSM->>SGE: stopAll()
    else 报警级别 = Critical
        SGE->>SSM: alarmPropagationToSystem(station, code, msg, Critical)
        SSM->>SSM: 自动触发Abort
        SSM->>SGE: abortAll()
    end

    SGE-->>SC: alarmRaised(station, code, msg, level)
    SC->>SM: setState(Aborted/Stopped)
    SM-->>SDW: stationStateChanged()
    SDW->>SDW: updateView() 显示报警信息

    Note over SDW: 操作员点击ClearAlarm
    SDW->>SC: clearAlarmRequested()
    SC->>SGE: clearStationAlarm(code)
    SGE->>AM: clearAlarmByCode(code)
    AM-->>SGE: alarmCleared(alarmId)
    SGE-->>SSM: alarmCleared(station, code)
    SSM->>SSM: 检查是否还有活跃报警

    SGE-->>SC: alarmCleared(station, code)
    SC->>SM: 更新报警状态
    SM-->>SDW: alarmChanged()
    SDW->>SDW: updateView() 清除报警显示
```

## 6. 命令路由时序图

```mermaid
sequenceDiagram
    actor Operator as 操作员
    participant UI as UI按钮
    participant IO as 硬件IO
    participant CR as CommandRouter
    participant SB as ServiceBus
    participant SSM as SystemStateManager
    participant SGE as StationGroupExecutor
    participant PML as PackMLStateMachine

    par UI命令
        Operator->>UI: 点击Start
        UI->>CR: routeCommand("ui", "Start", {})
    and IO命令
        IO->>CR: routeCommand("io", "Start", {})
    end

    CR->>SB: getService("SystemStateManager")
    SB-->>CR: SSM
    CR->>SSM: currentMode()
    SSM-->>CR: Auto / Manual

    alt Auto模式 + Start命令
        CR->>SB: getService("StationGroupExecutor")
        SB-->>CR: SGE
        CR->>SSM: getState()
        SSM-->>CR: Idle
        CR->>PML: canTransition(Start)
        PML-->>CR: true
        CR->>SGE: startAll()
        SGE->>PML: transition(Start)
        CR-->>UI: commandRouted("ui", "Start", true)
    else Manual模式 + Start命令
        CR-->>UI: commandRejected("ui", "Start", "Auto模式才允许Start")
    else Auto模式 + Jog命令
        CR-->>UI: commandRejected("ui", "Jog", "Manual模式才允许Jog")
    else 当前状态不允许
        CR-->>UI: commandRejected("io", "Start", "当前状态Stopped不允许Start")
    end
```

## 7. 类关系调用图

```mermaid
graph LR
    subgraph 应用层
        APP["Application"]
        MWC["MainWindow"]
    end

    subgraph 引擎层
        SGE["StationGroupExecutor"]
        FE["FlowExecutor"]
        FC["FlowCompiler"]
        PML["PackMLStateMachine"]
        SSM["SystemStateManager"]
        CR["CommandRouter"]
    end

    subgraph 桥接层
        MHB["MotionHandlerBridge"]
    end

    subgraph 数据层
        ACT["AtomicChannelTable"]
        FPT["FixedParamTable"]
        VR["VariableResolver"]
        CSM["CoorSysManager"]
        AB["ArrayBuffer"]
    end

    subgraph 插件层
        IME["IMotionEngine"]
        SE["SimulationEngine"]
        ITC["ITaskCmd"]
        TCR["TaskCmdRegistry"]
    end

    subgraph MVC层
        SM["StationModel"]
        SDW["StationDashboardWidget"]
        SC["StationController"]
    end

    subgraph 工具层
        DT["DelayerTimer"]
        ED["EdgeDetector"]
        TP["TrajectoryPlanner"]
        AM["AlarmManager"]
    end

    APP -->|创建并持有| SGE
    APP -->|创建并持有| SSM
    APP -->|创建并持有| MHB
    APP -->|创建并持有| CR
    APP -->|创建并持有| CSM
    APP -->|创建并持有| SM
    APP -->|创建并持有| SC
    APP -->|创建并持有| SDW

    MWC -->|获取服务| CR
    MWC -->|持有| SDW
    MWC -->|持有| MHB

    SGE -->|内含| PML
    SGE -->|持有多个| FE
    SGE -->|持有| AM
    SGE -->|持有| ACT
    SGE -->|持有多个| FPT
    SGE -->|持有多个| AB
    SGE -->|持有| MHB
    SGE -->|持有| TCR
    SGE -->|组合模式| SGE

    FE -->|引用| PML
    FE -->|内含| VR
    FE -->|引用| TCR
    FE -->|使用| DT
    FE -->|使用| ED
    FE -->|回调| MHB

    MHB -->|引用| IME
    MHB -->|引用| SGE
    MHB -->|引用| CSM
    MHB -->|引用| AM
    MHB -->|使用| TP

    IME -.->|实现| SE

    VR -->|引用| FPT
    VR -->|引用| ACT

    CSM -->|定义| CSD["CoorSysDef"]

    SC -->|引用| SGE
    SC -->|引用| SM
    SDW -->|引用| SM
    SDW -->|信号| SC

    SGE -->|alarmRaised| SSM
    SGE -->|stateChanged| SC

    CR -->|懒加载| SSM
    CR -->|懒加载| SGE

    classDef engine fill:#e8f5e9,stroke:#2e7d32
    classDef bridge fill:#fff8e1,stroke:#f57f17
    classDef data fill:#f3e5f5,stroke:#7b1fa2
    classDef plugin fill:#e1f5fe,stroke:#0288d1,stroke-dasharray: 5 5
    classDef mvc fill:#fce4ec,stroke:#c62828
    classDef util fill:#f5f5f5,stroke:#616161

    class SGE,FE,FC,PML,SSM,CR engine
    class MHB bridge
    class ACT,FPT,VR,CSM,AB,CSD data
    class IME,SE,ITC,TCR plugin
    class SM,SDW,SC mvc
    class DT,ED,TP,AM util
```

## 8. 数据流图

```mermaid
flowchart TB
    subgraph 配置加载
        CL["ConfigLoader"] -->|loadStationGroup| SGE["StationGroupExecutor"]
        CL -->|loadChannelMap| ACT["AtomicChannelTable"]
        CL -->|loadAllFlows| FE["FlowExecutor"]
        CL -->|loadCoorSys| CSM["CoorSysManager"]
    end

    subgraph 流程执行
        FEW["FlowEditorWidget"] -->|exportToJson| FS["FlowSerializer"]
        FS -->|FlowGraphData| FC["FlowCompiler"]
        FC -->|CompiledFlow| SGE
        SGE -->|loadFlowForStation| FE
        FE -->|resolveStepVars| VR["VariableResolver"]
    end

    subgraph 变量解析
        VR -->|$param.xxx| FPT["FixedParamTable"]
        VR -->|$Recipe.xxx| RM["RecipeManager"]
        VR -->|$Channel.xxx| ACT
        VR -->|$Global.xxx| GV["GlobalVars"]
    end

    subgraph 运动控制
        FE -->|MotionStepHandler| MHB["MotionHandlerBridge"]
        MHB -->|仿真模式| SE["SimulationEngine"]
        MHB -->|硬件模式| IME["IMotionEngine<br/>(Leadshine/Inovance)"]
        MHB -->|MoveCoorSys| CSM
        CSM -->|resolvePosition| MHB
        MHB -->|resolveAxisId| SGE
        MHB -->|axisDef默认参数| SGE
    end

    subgraph 通道通信
        SGE -->|writeChannel| ACT
        ACT -->|路由映射| ACT2["目标Station的ChannelSlot"]
        SGE -->|m_inputChannels| SRC["源Station Slot指针"]
    end

    subgraph 报警传播
        FE -->|执行异常| MHB
        MHB -->|raiseAlarm| AM["AlarmManager"]
        AM -->|alarmRaised| SGE
        SGE -->|alarmPropagation| SSM["SystemStateManager"]
        SSM -->|systemAlarmRaised| SC["StationController"]
        SC -->|更新| SM["StationModel"]
        SM -->|dataChanged| SDW["StationDashboardWidget"]
    end

    subgraph 产品流转
        SGE -->|productBuffer| AB["ArrayBuffer"]
        AB -->|findEmpty| AB
        AB -->|setState| AB
    end

    classDef config fill:#e3f2fd,stroke:#1565c0
    classDef exec fill:#e8f5e9,stroke:#2e7d32
    classDef resolve fill:#fff3e0,stroke:#ef6c00
    classDef motion fill:#fce4ec,stroke:#c62828
    classDef channel fill:#f3e5f5,stroke:#7b1fa2
    classDef alarm fill:#ffebee,stroke:#b71c1c
    classDef product fill:#e0f2f1,stroke:#00695c

    class CL,FS,FC config
    class FE,SGE,FEW exec
    class VR,FPT,RM,GW resolve
    class MHB,SE,IME,CSM motion
    class ACT,ACT2,SRC channel
    class AM,SSM,SC,SM,SDW alarm
    class AB product
```

## 9. 组合模式递归结构图

```mermaid
graph TD
    ROOT["StationGroupExecutor<br/>(Root·主任务)"]
    ROOT --> PML1["PackMLStateMachine"]
    ROOT --> FE1["FlowExecutor<br/>(Unload流程)"]
    ROOT --> AB1["ArrayBuffer<br/>(2×3)"]
    ROOT --> FPT1["FixedParamTable&lt;64&gt;"]

    CHILD1["StationGroupExecutor<br/>(Child·Winding)"]
    CHILD1 --> PML2["PackMLStateMachine"]
    CHILD1 --> FE2["FlowExecutor<br/>(Winding流程)"]
    CHILD1 --> AB2["ArrayBuffer<br/>(1×1)"]
    CHILD1 --> FPT2["FixedParamTable&lt;64&gt;"]

    CHILD2["StationGroupExecutor<br/>(Child·Weld_N)"]
    CHILD2 --> PML3["PackMLStateMachine"]
    CHILD2 --> FE3["FlowExecutor<br/>(Weld_N流程)"]
    CHILD2 --> AB3["ArrayBuffer<br/>(1×1)"]

    ROOT --> CHILD1
    ROOT --> CHILD2

    ROOT -->|startAll| ROOT
    ROOT -->|startAll| CHILD1
    ROOT -->|startAll| CHILD2
    CHILD1 -->|startAll| CHILD1

    ROOT -->|writeChannel| ACT["AtomicChannelTable"]
    ACT -->|路由| ACT2["目标Slot"]

    classDef root fill:#c8e6c9,stroke:#2e7d32,stroke-width:3px
    classDef child fill:#e8f5e9,stroke:#2e7d32
    classDef component fill:#fff9c4,stroke:#f9a825
    classDef data fill:#e1bee7,stroke:#7b1fa2

    class ROOT root
    class CHILD1,CHILD2 child
    class PML1,PML2,PML3,FE1,FE2,FE3 component
    class AB1,AB2,AB3,FPT1,FPT2,ACT,ACT2 data
```

## 10. PackML状态机流转图

```mermaid
stateDiagram-v2
    [*] --> Undefined

    Undefined --> Stopped : Enable
    Stopped --> Resetting : Reset
    Resetting --> Idle : autoAdvance

    Idle --> Starting : Start
    Starting --> Execute : autoAdvance

    Execute --> Holding : Hold
    Holding --> Held : autoAdvance
    Held --> Unholding : Unhold
    Unholding --> Execute : autoAdvance

    Execute --> Suspending : Suspend
    Suspending --> Suspended : autoAdvance
    Suspended --> Unholding : Unsuspend

    Execute --> Complete : 流程完成
    Complete --> Stopped : Stop

    Stopped --> Stopping : Stop
    Execute --> Stopping : Stop
    Held --> Stopping : Stop
    Suspended --> Stopping : Stop

    Stopping --> Stopped : autoAdvance

    Undefined --> Aborting : Abort
    Stopped --> Aborting : Abort
    Idle --> Aborting : Abort
    Execute --> Aborting : Abort
    Held --> Aborting : Abort
    Suspended --> Aborting : Abort
    Stopping --> Aborting : Abort

    Aborting --> Aborted : autoAdvance
    Aborted --> Clearing : Clear
    Clearing --> Stopped : autoAdvance

    note right of Execute
        FlowExecutor在此状态执行步骤
        支持 Hold/Suspend/Stop/Abort
    end note

    note right of Aborted
        报警传播目标状态
        Warning → 仅记录
        Error → 自动Stop
        Critical → 自动Abort
    end note
```
