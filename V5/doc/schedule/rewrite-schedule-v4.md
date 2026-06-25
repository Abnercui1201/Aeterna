# Aeterna V4 完整架构设计文档

## 一、需求汇总

### 1.1 核心需求
| 需求 | 说明 |
|------|------|
| 微内核架构 | ServiceBus + IService + TagEngine + CommandRouter |
| 服务依赖管理 | 拓扑排序 + 循环依赖检测（Kahn算法 + DFS三色标记） |
| 服务生命周期 | 7状态转换 Created→Initializing→Ready→Running→Stopping→Stopped→Error |
| 无锁原子数据看板 | TagEngine（alignas(64) + QAtomicInteger acquire-release） |
| 插件化架构 | HAL插件 + 业务插件，支持热更新 |
| 状态持久化 | 定时快照 + 自动恢复 + 备份回滚 |

### 1.2 分层架构需求
| 层次 | 职责 | 关键设计 |
|------|------|----------|
| UI层 | 人机交互 | 100ms降频刷新 |
| 工位层 | 工位级业务逻辑 | SmtStation, DieBonderStation |
| 工艺层 | 工艺执行和配方管理 | ProcessExecutor, RecipeManager |
| 转换层 | 工艺参数→功能参数映射 | ParamConverter, ComponentLibrary, NozzleMapping |
| 功能层 | 具体功能实现 | SoftLand, Placement, VisionAlignment |
| 核心服务层 | 基础设施 | ServiceBus, TagEngine, CommandRouter, PluginManager |
| HAL层 | 硬件抽象 | IAxis, IDigitalIO, ICrdChannel, ICardManager |

### 1.3 工业场景需求
| 场景 | 说明 |
|------|------|
| SMT贴装 | 元件库、吸嘴映射、视觉纠偏、参数转换 |
| 固晶机 | 晶圆取料、固晶、检测 |
| 热更新 | 更新工艺/工位逻辑不影响设备运行 |
| 状态恢复 | 重启后自动恢复到更新前状态 |
| 多硬件支持 | 汇川IMC、雷赛脉冲、雷赛EtherCAT、仿真 |
| 多线程安全 | 子任务并行运行、任务间交互 |

---

## 二、V4 完整目录结构

```
V4/
├── Aeterna.pro                        # Qt项目配置
├── main.cpp                           # 程序入口
├── architecture.md                    # 架构设计文档
│
├── core/                              # 核心类型和配置
│   ├── types/                         # 基础类型（8个文件）
│   │   ├── SystemTypes.h              # 系统模式和状态
│   │   ├── PackMLTypes.h              # PackML 18状态+11命令
│   │   ├── AlarmTypes.h               # 报警级别/记录
│   │   ├── AxisTypes.h                # 轴状态/参数
│   │   ├── StationTypes.h             # 工位类型/定义
│   │   ├── ChannelTypes.h             # 通道模式
│   │   ├── CoorSysTypes.h             # 坐标系映射/位置
│   │   └── FlowTypes.h               # 流程图数据
│   ├── config/
│   │   └── ConfigTypes.h              # 配置类型定义
│   ├── alarm/                         # [待实现]
│   ├── channel/                       # [待实现]
│   ├── flow/                          # [待实现]
│   ├── motion/                        # [待实现]
│   ├── scan/                          # [待实现]
│   └── state/                         # [待实现]
│
├── framework/                         # 框架层
│   ├── kernel/                        # 微内核
│   │   ├── IService.h                 # 服务纯虚接口
│   │   ├── ServiceLifecycle.h         # 服务7状态枚举
│   │   ├── ServiceBus.h              # 服务总线（拓扑排序+循环检测）
│   │   ├── TagEngine.h               # 无锁原子Tag看板
│   │   ├── CommandRouter.h           # 命令路由/分发
│   │   ├── IPlugin.h                 # 插件基接口
│   │   ├── IHALPlugin.h             # HAL插件接口
│   │   ├── IBusinessPlugin.h        # 业务插件接口
│   │   └── PluginManager.h/.cpp     # 插件管理器
│   │
│   ├── mvc/                          # MVC框架
│   │   ├── BaseModel.h              # 数据变化通知
│   │   ├── BaseView.h               # 100ms降频刷新
│   │   ├── BaseController.h         # 动作注册分发
│   │   └── MVCManager.h            # MVC注册管理
│   │
│   ├── transformation/              # 转换层
│   │   ├── ParamConverter.h         # 参数转换器
│   │   ├── ComponentLibrary.h       # 元件库
│   │   └── NozzleMapping.h         # 吸嘴映射表
│   │
│   └── function/                    # 功能层
│       ├── SoftLandFunction.h       # 软着陆功能
│       ├── PlacementFunction.h      # 贴装功能
│       └── VisionAlignment.h        # 视觉纠偏功能
│
├── business/                        # 业务层
│   ├── process/                     # 工艺层
│   │   ├── ProcessExecutor.h/.cpp   # 工艺执行器
│   │   └── RecipeManager.h         # 配方管理器
│   │
│   └── station/                     # 工位层
│       ├── StationBase.h/.cpp      # 工位基类
│       ├── SmtStation.h/.cpp       # SMT工位
│       └── DieBonderStation.h/.cpp # 固晶机工位
│
├── hal/                            # 硬件抽象层
│   ├── interface/                  # [待实现] HAL通用接口
│   └── plugins/                    # 硬件插件
│       ├── simulation/             # 仿真硬件
│       │   └── SimulationHardwarePlugin.h/.cpp
│       ├── imc/                    # 汇川IMC60G
│       │   └── ImcHardwarePlugin.h/.cpp
│       ├── leadshine_pulse/        # 雷赛脉冲型
│       │   └── LeadshinePulsePlugin.h/.cpp
│       └── leadshine_ecat/         # 雷赛EtherCAT
│           └── LeadshineEcatPlugin.h/.cpp
│
├── persistence/                    # 状态持久化
│   ├── StatePersistenceService.h/.cpp  # 状态快照/恢复
│   └── ConfigManager.h/.cpp           # 配置热加载
│
├── ui/                             # [待实现] UI层
└── tests/                          # [待实现] 测试
```

---

## 三、分层架构图

```mermaid
graph TD
    subgraph UI层
        A[MainWindow]
    end

    subgraph 工位层
        B[SmtStation]
        C[DieBonderStation]
    end

    subgraph 工艺层
        D[ProcessExecutor]
        E[RecipeManager]
    end

    subgraph 转换层
        F[ParamConverter]
        G[ComponentLibrary]
        H[NozzleMapping]
    end

    subgraph 功能层
        I[SoftLandFunction]
        J[PlacementFunction]
        K[VisionAlignment]
    end

    subgraph 核心服务层
        L[ServiceBus]
        M[TagEngine]
        N[CommandRouter]
        O[PluginManager]
        P[MVCManager]
    end

    subgraph HAL层
        Q[IAxis]
        R[IDigitalIO]
        S[ICrdChannel]
        T[ICardManager]
    end

    subgraph 持久化层
        U[StatePersistenceService]
        V[ConfigManager]
    end

    A --> B
    A --> C
    B --> D
    C --> D
    D --> E
    D --> F
    D --> G
    D --> H
    D --> I
    D --> J
    J --> K
    I --> Q
    J --> Q
    J --> R
    K --> Q
    L --> M
    L --> N
    L --> O
    L --> P
    U --> L
    V --> L
```

---

## 四、服务依赖关系

```mermaid
graph LR
    TagEngine --> ServiceBus
    CommandRouter --> ServiceBus
    PluginManager --> ServiceBus
    PluginManager --> TagEngine
    ParamConverter --> TagEngine
    ProcessExecutor --> ParamConverter
    ProcessExecutor --> PluginManager
    StatePersistenceService --> ServiceBus
    ConfigManager --> ServiceBus
```

---

## 五、数据流

### 5.1 SMT贴装数据流

```mermaid
sequenceDiagram
    participant Recipe as 配方管理器
    participant Process as 工艺执行器
    participant Converter as 参数转换器
    participant Placement as 贴装功能
    participant Vision as 视觉纠偏
    participant SoftLand as 软着陆
    participant HAL as 硬件抽象层

    Recipe->>Process: 加载配方(元件=电容0402, 下压力=1N)
    Process->>Converter: convert("SoftLand", {pressure: 1N})
    Converter-->>Process: {current: 0.1A, speed: 5mm/s}
    Process->>Placement: execute(component, targetPos)
    Placement->>HAL: moveTo(feederPos)
    Placement->>HAL: pickUp()
    Placement->>Vision: inspectComponent()
    Vision-->>Placement: {offsetX: 0.1, offsetY: -0.05}
    Placement->>SoftLand: execute({current: 0.1A})
    SoftLand->>HAL: setCurrent(0.1A)
    SoftLand->>HAL: move(speed)
    SoftLand-->>Placement: landCompleted
    Placement-->>Process: placementComplete
```

### 5.2 热更新数据流

```mermaid
sequenceDiagram
    participant User as 用户
    participant PM as PluginManager
    participant Old as 旧插件
    participant New as 新插件
    participant SP as StatePersistence

    User->>PM: reloadBusinessPlugin("process_logic")
    PM->>Old: saveState()
    Old-->>PM: stateData
    PM->>PM: 备份旧插件
    PM->>PM: 卸载旧插件
    PM->>PM: 加载新插件
    PM->>New: initialize()
    PM->>New: loadState(stateData)
    PM->>SP: saveSnapshot()
    PM-->>User: 热更新完成
```

---

## 六、每日开发计划

### Day 1: 基础类型系统 (core/types/)
- 创建8个类型头文件
- 学习要点：枚举定义、struct设计、无循环依赖

### Day 2: Service接口框架 (framework/kernel/)
- IService.h + ServiceLifecycle.h + ServiceBus.h
- 学习要点：接口设计、拓扑排序（Kahn算法）、循环检测（DFS三色标记）

### Day 3: TagEngine无锁看板 (framework/kernel/)
- TagEngine.h
- 学习要点：alignas(64)缓存行对齐、QAtomicInteger acquire-release、QMutex

### Day 4: MVC框架 (framework/mvc/)
- BaseModel/View/Controller + MVCManager
- 学习要点：MVC模式、信号槽、100ms降频刷新

### Day 5: CommandRouter + PluginManager (framework/kernel/)
- CommandRouter.h + PluginManager.h/.cpp
- 学习要点：命令模式、QLibrary动态加载、备份回滚

### Day 6: 转换层 (framework/transformation/)
- ParamConverter + ComponentLibrary + NozzleMapping
- 学习要点：工艺参数→功能参数转换、元件库管理、吸嘴映射

### Day 7: 功能层 (framework/function/)
- SoftLandFunction + PlacementFunction + VisionAlignment
- 学习要点：软着陆三段式、贴装流程、视觉纠偏

### Day 8: 工艺层 (business/process/)
- ProcessExecutor + RecipeManager
- 学习要点：工艺步骤执行、配方管理、暂停/恢复/中止

### Day 9: 工位层 (business/station/)
- StationBase + SmtStation + DieBonderStation
- 学习要点：工位基类设计、SMT贴装循环、固晶机流程

### Day 10: HAL层 (hal/)
- IAxis/IDigitalIO/ICrdChannel/ICardManager + 4厂商插件
- 学习要点：接口抽象、工厂模式、硬件适配

### Day 11: 状态持久化 (persistence/)
- StatePersistenceService + ConfigManager
- 学习要点：定时快照、JSON序列化、文件监控

### Day 12: Application整合 + UI层
- Application.h + main.cpp + MainWindow
- 学习要点：服务注册顺序、QTabWidget布局

### Day 13: 测试与验证
- 单元测试 + 集成测试
- 学习要点：Qt Test框架、mock对象

---

## 七、技术栈

| 技术 | 用途 |
|------|------|
| Qt 5/6 | GUI框架、信号槽、容器类 |
| C++17 | 语言标准 |
| QAtomicInteger | 无锁原子操作 |
| QMutex/QMutexLocker | 线程同步 |
| QLibrary | 动态库加载 |
| QVariantMap | 键值对数据 |
| QFile/QDir/QFileInfo | 文件系统 |
| QFileSystemWatcher | 配置热加载 |
| QThread | 多线程 |
| QTimer | 定时任务 |
| QJsonDocument | JSON序列化 |

---

## 八、V3 → V4 改进对比

| 维度 | V3 | V4 |
|------|----|----|
| 分层 | 5层（缺少转换层和功能层） | 7层（完整分层） |
| 转换层 | 无 | ParamConverter + ComponentLibrary + NozzleMapping |
| 功能层 | 无 | SoftLand + Placement + VisionAlignment |
| 工位层 | 无 | StationBase + SmtStation + DieBonderStation |
| 持久化 | 无 | StatePersistenceService + ConfigManager |
| SMT支持 | 无 | 完整SMT贴装流程 |
| 热更新 | 仅设计文档 | 完整实现 |
| HAL插件 | 扁平目录 | 按厂商分子目录 |
| 多线程 | 无保护 | QMutex + QAtomicInteger + 信号槽 |
