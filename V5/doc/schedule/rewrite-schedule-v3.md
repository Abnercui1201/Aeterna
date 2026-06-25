# Aeterna v2 重写计划 V3

> 核心理念：**骨架先行**。微内核+TagEngine+MVC是"先设计的骨"，不是"后加的壳"。
> 开发顺序：从核心到外围，按天推进，每天可独立完成。

---

## 一、开发路线图

### 正确的开发顺序（从上到下，从核心到外围）

| Phase | 天数 | 模块 | 核心文件 | 状态 |
|-------|------|------|----------|------|
| 0 | 1天 | 基础类型系统 | core/types/*.h | ✅ 已完成 |
| 1 | 1天 | Service接口框架 | IService/ServiceBus | ✅ 已完成 |
| 2 | 1天 | TagEngine无锁看板 | TagEngine.h | ✅ 已完成 |
| 3 | 1天 | MVC框架 | BaseModel/View/Controller | ✅ 已完成 |
| 4 | 1天 | CommandRouter | CommandRouter.h | ✅ 已完成 |
| 5 | 半天 | Application整合 | Application.h + main.cpp | ✅ 已完成 |
| 6 | 2天 | 核心功能模块 | 状态机/通道/扫描/流程/运动 | 待开发 |
| 7 | 2天 | HAL硬件抽象层 | IHwInterface + 4厂商实现 | 待开发 |
| 8 | 2天 | UI层 | MainWindow + 工位视图 | 待开发 |
| 9 | 1天 | 测试与示例 | Unit tests + examples | 待开发 |

---

## 二、每日开发计划

### Day 1: 基础类型系统 (core/types)

**目标**：定义所有基础枚举和数据结构，无循环依赖

**创建文件：**
- `SystemTypes.h` - SystemMode, SystemState
- `PackMLTypes.h` - PackMLState(18), PackMLCommand(11)
- `AlarmTypes.h` - AlarmLevel, AlarmRecord
- `AxisTypes.h` - AxisState, AxisParam
- `StationTypes.h` - StationType, StationDef
- `ChannelTypes.h` - ChannelMode
- `CoorSysTypes.h` - CoorSysAxisMapping, CoorSysPosition
- `FlowTypes.h` - FlowGraphData（前向声明）

**类关系：**
```mermaid
classDiagram
    class SystemMode { Idle, Manual, Auto, SemiAuto }
    class SystemState { Initializing, Ready, Running, Paused, Error, EmergencyStop }
    class PackMLState { Idle, Running, Aborted, ... }
    class PackMLCommand { Start, Stop, Reset, Hold, ... }
    class AlarmLevel { Info, Warning, Error, Critical }
    class AxisState { Idle, Moving, Homing, Error, Disabled }
    class ChannelMode { Passthrough, DoubleHandshake, Queue, RequestResponse }
```

**学习要点：** 枚举设计、字符串转换、纯数据结构

---

### Day 2: Service接口框架 (framework/kernel)

**目标**：搭建服务总线骨架，实现生命周期管理

**创建文件：**
- `ServiceLifecycle.h` - ServiceState 7状态枚举
- `IService.h` - 纯虚接口契约
- `ServiceBus.h` - 单例、拓扑排序、循环检测

**类关系：**
```mermaid
classDiagram
    class ServiceState { Created, Initializing, Ready, Running, Stopping, Stopped, Error }
    
    class IService {
        <<interface>>
        +serviceName()
        +dependencies()
        +lifecycleState()
        +initialize()
        +start()
        +stop()
        +destroy()
    }
    
    class ServiceBus {
        +registerService(IService*)
        +getService(name)
        +initializeAll()
        +startAll()
        +shutdownAll()
        -topologicalSort()
        -hasCircularDependency()
    }
    
    IService <|.. ServiceBus : uses
```

**时序（服务启动）：**
```mermaid
sequenceDiagram
    participant App as Application
    participant Bus as ServiceBus
    participant Svc1 as Service1
    participant Svc2 as Service2 (依赖Svc1)
    
    App->>Bus: registerService(Svc1)
    App->>Bus: registerService(Svc2)
    App->>Bus: initializeAll()
    Bus->>Bus: topologicalSort() → [Svc1, Svc2]
    Bus->>Svc1: initialize()
    Bus->>Svc2: initialize()
    Bus->>Bus: startAll()
```

**学习要点：** 接口设计、拓扑排序(Kahn)、循环检测(DFS)

---

### Day 3: TagEngine无锁原子看板 (framework/kernel)

**目标**：实现纳秒级读写的无锁数据存储

**创建文件：**
- `TagEngine.h` - alignas(64) + atomic acquire-release

**类关系：**
```mermaid
classDiagram
    class TagType { Bool, Int, Double, String }
    
    class TagValue {
        <<struct>>
        -timestamp: atomic~qint64~
        -intValue: atomic~int~
        -doubleValue: atomic~double~
        -boolValue: atomic~bool~
        -stringValue: QString
        -type: atomic~TagType~
    }
    
    class TagEngine {
        <<singleton>>
        +registerTag(name, type)
        +setInt(name, value)
        +getInt(name)
        +setDouble(name, value)
        +getDouble(name)
    }
    
    TagEngine *-- TagValue
```

**时序（多线程读写）：**
```mermaid
sequenceDiagram
    participant Writer as Writer Thread
    participant Reader as Reader Thread
    participant Engine as TagEngine
    participant Tag as TagValue
    
    Writer->>Engine: setInt("Axis0.Position", 1000)
    Engine->>Tag: intValue.storeRelease(1000)
    
    Reader->>Engine: getInt("Axis0.Position")
    Engine->>Tag: intValue.loadAcquire()
    Tag-->>Engine: 1000
```

**学习要点：** alignas(64)缓存行对齐、atomic语义、无锁编程

---

### Day 4: MVC框架 (framework/mvc)

**目标**：实现Model-View-Controller三层架构

**创建文件：**
- `BaseModel.h` - 数据变化通知
- `BaseView.h` - 100ms降频刷新
- `BaseController.h` - 动作注册和分发
- `MVCManager.h` - 自动连线

**类关系：**
```mermaid
classDiagram
    class BaseModel {
        +notifyDataChanged(key, old, new)
        +signals: dataChanged, stateChanged
    }
    
    class BaseView {
        -m_model: BaseModel*
        -m_controller: BaseController*
        +setModel(model)
        +updateView()
        +onSlowRefresh()
        +signals: userAction
    }
    
    class BaseController {
        -m_actionMap: Map~action, slot~
        +registerAction(action, slot)
        +handleUserAction(action, params)
    }
    
    class MVCManager {
        <<singleton>>
        +registerMVC(name, model, view, controller)
    }
```

**时序（用户操作）：**
```mermaid
sequenceDiagram
    participant User as 用户
    participant View as BaseView
    participant Controller as BaseController
    participant Model as BaseModel
    
    User->>View: 点击按钮
    View->>Controller: emit userAction("start")
    Controller->>Model: 执行业务逻辑
    Model->>View: emit dataChanged
    View->>View: updateView()
```

**学习要点：** MVC模式、信号槽、依赖注入

---

### Day 5: CommandRouter命令路由 (framework/kernel)

**目标**：实现命令分发路由系统

**创建文件：**
- `CommandRouter.h` - 命令注册、分发、状态检查

**类关系：**
```mermaid
classDiagram
    class CommandRouter {
        <<singleton>>
        -m_handlers: Map~cmd, handler~
        +registerCommand(cmd, handler)
        +routeCommand(cmd, params)
        +signals: commandSucceeded, commandFailed
    }
    
    CommandRouter ..|> IService : implements
```

**时序（命令分发）：**
```mermaid
sequenceDiagram
    participant App as Application
    participant Router as CommandRouter
    participant Handler as CommandHandler
    
    App->>Router: routeCommand("Motion.MoveAbs", {"axis":0, "pos":1000})
    Router->>Handler: invoke(handler)
    Handler-->>Router: true
    Router-->>App: emit commandSucceeded
```

**学习要点：** 命令模式、std::function回调

---

### Day 6: Application整合 (framework/kernel)

**目标**：整合所有服务，创建程序入口

**创建文件：**
- `Application.h` - 主应用类
- `main.cpp` - 程序入口
- `Aeterna.pro` - qmake项目配置

**类关系：**
```mermaid
classDiagram
    class Application {
        <<singleton>>
        +initialize()
        +start()
        +shutdown()
    }
    
    Application --> ServiceBus
    ServiceBus *-- TagEngine
    ServiceBus *-- CommandRouter
    ServiceBus *-- MVCManager
```

**时序（应用启动）：**
```mermaid
sequenceDiagram
    participant main as main.cpp
    participant App as Application
    participant Bus as ServiceBus
    
    main->>App: initialize()
    App->>Bus: registerService(TagEngine)
    App->>Bus: registerService(CommandRouter)
    App->>Bus: initializeAll()
    App->>Bus: startAll()
    main->>App: exec()
```

**学习要点：** 单例模式、服务注册顺序

---

### Day 7-8: 核心功能模块 (core/*)

**目标**：实现状态机、通道通信、扫描引擎、流程引擎、运动抽象

**创建文件：**

| 模块 | 文件 | 核心职责 |
|------|------|----------|
| state | `MicroStateMachine.h` | 单周期多步闪击 |
| state | `PackMLStateMachine.h` | 18状态转换表 |
| state | `SystemStateMachine.h` | 聚合PackML+SystemMode |
| channel | `ChannelSlot.h` | 原子通道槽(alignas64) |
| channel | `ChannelTable.h` | 编译期固定大小(256) |
| channel | `ChannelRouter.h` | 路由写入+传播 |
| channel | `RingBuffer.h` | 无锁SPSC环形缓冲 |
| scan | `ScanEngine.h` | 50μs硬实时扫描 |
| scan | `ComputeEngine.h` | Tier1.5触发驱动 |
| scan | `SoftTimerScheduler.h` | Tier2软定时器 |
| scan | `ScanConfig.h` | 4级任务分层 |
| flow | `FlowExecutor.h` | 流程执行器(12种节点) |
| flow | `FlowScheduler.h` | FlowExecutor生命周期 |
| motion | `MotionBridge.h` | 双模式(仿真/硬件) |
| motion | `CoorSysManager.h` | 坐标系管理 |
| alarm | `AlarmManager.h` | 报警注册/触发/确认 |
| config | `ConfigLoader.h` | JSON加载/保存 |
| station | `StationOrchestrator.h` | 组合模式递归编排 |

**类关系（状态机）：**
```mermaid
classDiagram
    class MicroStateMachine {
        +bindAxis(IAxis*)
        +bindCrdChannel(ICrdChannel*)
        +executeCycle()
    }
    
    class PackMLStateMachine {
        +handleCommand(cmd)
        +autoAdvance()
        +transitionTable
    }
    
    class SystemStateMachine {
        <<singleton>>
        +packML: PackMLStateMachine
        +systemMode: SystemMode
    }
    
    MicroStateMachine <|-- PackMLStateMachine
```

**学习要点：** 状态机模式、硬实时编程、无锁队列

---

### Day 9-10: HAL硬件抽象层 (hal/*)

**目标**：定义硬件接口和多厂商实现

**创建文件：**

| 文件 | 类 | 核心职责 |
|------|-----|----------|
| `IHwInterface.h` | IAxis | 20+运动方法 |
| | IDigitalIO | getDi/getDo/setDo |
| | ICrdChannel | lineMove/waitInPos |
| | ICardManager | 工厂模式创建设备 |
| `SimulationHardware.h` | SimulationAxis/IO/Crd | 仿真实现 |
| `ImcHardware.h` | ImcAxis/IO/Crd/CardManager | 汇川IMC60G |
| `LeadshinePulseHardware.h` | LeadshinePulseAxis/IO/Crd | 雷赛脉冲型 |
| `LeadshineEcatHardware.h` | LeadshineEcatAxis/IO/Crd | 雷赛EtherCAT |

**类关系：**
```mermaid
classDiagram
    class IAxis {
        <<interface>>
        +servoOn()
        +moveAbs(pos)
        +isArrived()
        +getPosition()
    }
    
    class IDigitalIO {
        <<interface>>
        +getDi(ch)
        +getDo(ch)
        +setDo(ch, value)
    }
    
    class ICrdChannel {
        <<interface>>
        +lineMove(x,y,z)
        +waitInPos()
    }
    
    class ICardManager {
        <<interface>>
        +openCard()
        +getAxis(id)
        +getDigitalIO(id)
        +getCrdChannel(id)
    }
    
    IAxis <|.. SimulationAxis
    IAxis <|.. ImcAxis
```

**学习要点：** 接口抽象、工厂模式、硬件适配

---

### Day 11-12: UI层 (ui/*)

**目标**：实现主窗口和工位视图

**创建文件：**

| 文件 | 类 | 核心职责 |
|------|-----|----------|
| `MainWindow.h` | MainWindow | QTabWidget+Mode菜单 |
| `models/StationModel.h` | StationModel | 强类型+TagEngine集成 |
| `controllers/StationController.h` | StationController | registerAction+订阅 |
| `views/StationDashboardWidget.h` | StationDashboardWidget | updateView+onSlowRefresh |
| `views/DieBonderWidget.h` | DieBonderWidget | 固晶机UI |
| `views/TurretSorterWidget.h` | TurretSorterWidget | 转塔UI |

**类关系：**
```mermaid
classDiagram
    class MainWindow {
        +addStationTab(widget)
        +setStatusText(text)
    }
    
    class StationModel {
        <<extends BaseModel>>
        -uph: double
        -cycleTime: double
    }
    
    class StationController {
        <<extends BaseController>>
        +onActionStart()
        +onActionStop()
    }
    
    class StationDashboardWidget {
        <<extends BaseView>>
        +updateView()
    }
    
    MainWindow *-- StationDashboardWidget
```

**学习要点：** Qt Widget、MVC实践、实时更新

---

### Day 13: 测试与示例 (tests/examples)

**目标**：建立测试体系，验证功能

**创建文件：**

| 文件 | 测试内容 |
|------|----------|
| `tests/tst_tagengine.cpp` | TagEngine原子读写性能 |
| `tests/tst_servicebus.cpp` | 拓扑排序+环检测 |
| `tests/tst_scanengine.cpp` | 50μs周期精度 |
| `tests/tst_microsm.cpp` | 状态机执行 |
| `tests/tst_packml.cpp` | 18状态转换验证 |
| `examples/main.cpp` | 双Tab示例窗口 |
| `examples/DieBonder.h` | 固晶机例程 |
| `examples/TurretSorter.h` | 转塔例程 |

---

## 三、架构总览

### MKMS五层架构

```mermaid
graph TD
    subgraph VIEW层 (100ms降频)
        A[MainWindow] --> B[DieBonderWidget]
        A --> C[TurretSorterWidget]
    end
    
    subgraph CONTROLLER层
        D[BaseController] --> E[StationController]
        E --> F[CommandRouter]
    end
    
    subgraph MODEL层 (TagEngine + ServiceBus)
        G[TagEngine]
        H[ServiceBus]
        I[BaseModel]
    end
    
    subgraph DOMAIN层
        J[MicroStateMachine]
        K[PackMLStateMachine]
        L[StationOrchestrator]
    end
    
    subgraph HAL层
        M[IAxis]
        N[IDigitalIO]
        O[ICrdChannel]
        P[ICardManager]
    end
    
    A --> D
    D --> I
    B --> I
    C --> I
    E --> G
    F --> H
    J --> K
    L --> J
    L --> M
    L --> N
    L --> O
    M --> P
    N --> P
    O --> P
```

### 四层任务调度

| Tier | 名称 | 周期/特性 | 用途 |
|------|------|----------|------|
| Tier1 | 硬实时 | 50μs忙等+QPC+绑核 | 工位扫描 |
| Tier1.5 | 计算实时 | 触发驱动+独占核 | 视觉检测 |
| Tier2 | 软实时 | QTimer(PreciseTimer) | Modbus轮询 |
| Tier3 | 事件驱动 | Qt事件循环 | TCP/相机/卡初始化 |

---

## 四、关键技术决策

| # | 决策 | 原因 |
|---|------|------|
| D1 | IAxis从4方法扩展到20+ | 对齐汇川IMC60G/雷赛完整API |
| D2 | 新增ICrdChannel | 插补缓冲区是核心功能 |
| D3 | 雷赛脉冲/EtherCAT拆分为两插件 | 不同DLL(LTDMC vs LTSMC) |
| D4 | ICardManager工厂模式 | 切换硬件只换CardManager |
| D5 | TagEngine无锁原子看板 | alignas(64)+atomic，纳秒级读写 |
| D6 | MicroStateMachine单周期多步 | while循环穿透纯软件步 |
| D7 | 四层任务调度 | Windows非实时系统最优方案 |

---

## 五、目录结构

```
rewrite/
├── core/
│   ├── types/          # Day1
│   ├── state/          # Day7
│   ├── channel/        # Day7
│   ├── scan/           # Day7
│   ├── flow/           # Day7
│   ├── motion/         # Day8
│   ├── alarm/          # Day8
│   ├── config/         # Day8
│   └── station/        # Day8
├── framework/
│   ├── kernel/         # Day2-6
│   │   ├── IService.h
│   │   ├── ServiceBus.h
│   │   ├── TagEngine.h
│   │   ├── CommandRouter.h
│   │   └── Application.h
│   └── mvc/            # Day4
│       ├── BaseModel.h
│       ├── BaseView.h
│       ├── BaseController.h
│       └── MVCManager.h
├── hal/                # Day9-10
│   ├── IHwInterface.h
│   ├── simulation/
│   ├── imc/
│   ├── leadshine_pulse/
│   └── leadshine_ecat/
├── ui/                 # Day11-12
│   ├── MainWindow.h
│   ├── models/
│   ├── controllers/
│   └── views/
├── tests/              # Day13
├── examples/           # Day13
├── main.cpp
└── Aeterna.pro
```

---

## 六、编译环境

| 项目 | 值 |
|------|------|
| Qt版本 | 5.14.0 (mingw73_64) |
| 编译器 | MinGW 7.3 64-bit (C++17) |
| 构建系统 | qmake + Makefile |
| 关键依赖 | -lwinmm |
| 编译命令 | `qmake Aeterna.pro && mingw32-make -j1` |

---

## 七、学习建议

1. **每日目标**：当天完成，当天编译通过
2. **理解优先**：先理解接口契约，再实现细节
3. **测试驱动**：写代码前先写测试用例
4. **画图辅助**：用Mermaid画类关系和时序
5. **记录笔记**：记录遇到的难点和解决方案

按照这个顺序学习，您将逐步掌握整个架构的设计思想！
