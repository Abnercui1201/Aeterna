# Aeterna v2 重写计划 V2

> 核心理念：**骨架先行**。微内核+TagEngine+MVC是"先设计的骨"，不是"后加的壳"。
> 编译状态：Aeterna.exe ✅ | examples.exe ✅

---

## 一、项目现状

### 1.1 完成度统计

| 指标 | 数值 |
|------|------|
| 源文件(.h) | 58 |
| 类/结构体 | 80+ |
| 有真实逻辑 | 96%（55/58文件） |
| 纯接口文件 | 3（IService/IHwInterface/IDevice） |
| 空壳代码 | 0 |
| 有独立.cpp实现的 | 3（PackMLStateMachine/FlowExecutor/StationOrchestrator） |
| 其余.cpp | 6个（仅含1行`#include`，逻辑内联在.h中） |

### 1.2 已完成模块（Phase 0-12）

| Phase | 模块 | 核心类 | 状态 |
|-------|------|--------|------|
| 0 | 微内核 | ServiceBus / TagEngine / IService / CommandRouter / SignalWiring / Application | ✅ |
| 1 | MVC框架 | BaseModel / BaseView / BaseController / MVCManager | ✅ |
| 2 | 基础类型 | PackMLTypes / AlarmTypes / ChannelTypes / SystemTypes / AxisTypes / StationTypes / CoorSysTypes / FlowTypes | ✅ |
| 3 | 状态机 | MicroStateMachine / PackMLStateMachine / SystemStateMachine | ✅ |
| 4 | 通道通信 | ChannelSlot / ChannelTable / ChannelRouter / RingBuffer | ✅ |
| 5 | 流程引擎 | FlowNodeTypes / DelayerTimer / EdgeDetector / FlowExecutor / FlowScheduler | ✅ |
| 6 | 运动抽象 | SimulationEngine / MotionBridge / CoorSysManager | ✅ |
| 7 | 工位编排 | StationOrchestrator / CommandRouter / ConfigLoader / AlarmManager | ✅ |
| 8 | MVC实现 | StationModel / StationController / StationDashboardWidget | ✅ |
| 9 | UI集成 | MainWindow / SignalWiring / Application完整初始化 | ✅ |
| 10 | 实时扫描引擎 | ScanEngine / ComputeEngine / SoftTimerScheduler / ScanConfig / ScanStatistics | ✅ |
| 11 | 工业例程 | DieBonderStation / TurretStation / DieBonderWidget / TurretSorterWidget | ✅ |
| 12 | HAL硬件抽象 | IAxis / IDigitalIO / ICrdChannel / ICardManager + 4厂商插件 | ✅ |

### 1.3 技术债务清单

| # | 问题 | 严重度 | 位置 | 说明 |
|---|------|--------|------|------|
| T1 | ImcDigitalIO 3方法返回false | 🔴高 | hal/imc/ImcHardware.h | getDi/getDo/setDo未实现，IMC SDK的DI/DO通过轴扩展接口访问 |
| T2 | examples/未同步ICardManager | 🟡中 | examples/DieBonder.h, TurretSorter.h | 使用旧版构造函数，无ICardManager参数 |
| T3 | HAL编译时链接 | 🟡中 | Aeterna.pro | 厂商插件编译时链接，无法运行时切换 |
| T4 | 无单元测试 | 🟡中 | — | 0个测试文件 |
| T5 | VirtualSimulationAxis与SimulationAxis重复 | 🟢低 | shared/VirtualSimulationAxis.h | 功能与SimulationAxis重叠，保留兼容 |
| T6 | ScanConfig硬编码 | 🟢低 | Application.h | 应从JSON配置加载 |
| T7 | Modbus_Poll空lambda | 🟢低 | Application.h | `registerTask("Modbus_Poll", 50, [](){})` |
| T8 | 无统一日志框架 | 🟢低 | 全局 | 使用qInfo/qWarning直接输出 |

---

## 二、架构总览

### 2.1 MKMS五层 + 四层调度 + HAL插件

```
┌──────────────────────────────────────────────────────────────────────┐
│ VIEW层 (100ms降频)                                                   │
│   MainWindow → DieBonderWidget / TurretSorterWidget                 │
│   BaseView::onSlowRefresh() 200ms轮询 TagEngine 原子看板             │
├──────────────────────────────────────────────────────────────────────┤
│ CONTROLLER层                                                         │
│   BaseController → StationController → CommandRouter                 │
│   registerAction + handleUserAction 分发                             │
├──────────────────────────────────────────────────────────────────────┤
│ MODEL层 (TagEngine + ServiceBus)                                     │
│   TagEngine: alignas(64) + atomic acquire-release 纳秒级读写         │
│   ServiceBus: Kahn's拓扑排序 + DFS环检测 + 生命周期管理               │
│   BaseModel: notifyDataChanged 信号驱动                              │
├──────────────────────────────────────────────────────────────────────┤
│ DOMAIN层 (MicroStateMachine + PackMLStateMachine)                     │
│   DieBonderStation: 9步状态机 while循环穿透纯软件步                   │
│   TurretStation: 6步状态机 7工位转塔45°索引                           │
│   StationOrchestrator: 组合模式递归编排                               │
├──────────────────────────────────────────────────────────────────────┤
│ HAL层 — 硬件抽象插件 (ICardManager工厂模式)                           │
│   ┌──────────────┐ ┌──────────────────┐ ┌──────────────────┐        │
│   │ 汇川IMC60G    │ │ 雷赛脉冲型        │ │ 雷赛EtherCAT型   │        │
│   │ IMC_Library   │ │ LTDMC.dll        │ │ LTSMC.dll        │        │
│   └──────────────┘ └──────────────────┘ └──────────────────┘        │
│   ┌──────────────────────────────────────────────────────┐          │
│   │ 仿真 SimulationCardManager (SimulationAxis/IO/Crd)   │          │
│   └──────────────────────────────────────────────────────┘          │
│   IAxis(20+方法) / IDigitalIO / ICrdChannel / ICardManager           │
└──────────────────────────────────────────────────────────────────────┘

┌──────────────────────────────────────────────────────────────────────┐
│ 四层任务调度                                                          │
├──────────────────────────────────────────────────────────────────────┤
│ Tier1   硬实时    ScanEngine         50μs忙等+QPC+绑核+YieldProcessor│
│ Tier1.5 计算实时  ComputeEngine      触发驱动+独占核+SwitchToThread  │
│ Tier2   软实时    SoftTimerScheduler  QTimer(PreciseTimer)           │
│ Tier3   事件驱动  Qt事件循环          TCP/Modbus/相机/卡初始化        │
└──────────────────────────────────────────────────────────────────────┘
```

### 2.2 外设通信策略

| 外设类型 | 通信方式 | 调度层级 | 说明 |
|---------|---------|---------|------|
| PCIe运动卡 | IAxis轮询 | Tier1(50μs) | isArrived()/position() |
| 插补运动 | ICrdChannel预装载 | Tier1 | lineMove()/waitInPos()预装载到缓冲区 |
| 工业相机 | 事件触发+RingBuffer | Tier1.5 | 2ms-60ms可变处理时间 |
| TCP外设 | 事件驱动 | Tier3 | QTcpSocket异步收发 |
| Modbus外设 | 混合 | Tier2轮询+Tier3异常 | 50ms轮询，异常事件驱动 |
| 卡初始化/EtherCAT | 阻塞调用 | Tier3 | IMC_ScanCardEcat(40s)/smc_connect |

---

## 三、文件清单与类映射

### 3.1 framework/kernel/ — 微内核（7个类）

| 文件 | 类 | 类型 | 核心职责 |
|------|-----|------|---------|
| IService.h | `IService` | 纯虚接口 | serviceName/dependencies/lifecycleState/initialize/start/stop/destroy |
| ServiceLifecycle.h | — | 枚举 | ServiceState 7状态: Created→Initializing→Ready→Running→Stopping→Stopped→Error |
| ServiceBus.h/.cpp | `ServiceBus` | 单例,QObject | 拓扑排序+环检测+生命周期管理 |
| TagEngine.h | `TagValue` | struct,alignas(64) | 原子Tag值: type+value+timestamp |
| | `TagEngine` | 单例,QObject,IService | 无锁原子看板: registerTag/get/set, acquire-release |
| CommandRouter.h | `CommandRouter` | 单例,QObject,IService | 命令路由: routeCommand+模式检查+状态检查 |
| SignalWiring.h | `SignalWiring` | 工具类 | wireCore/wireMVC/wireUI 三段式连线 |
| Application.h/.cpp | `Application` | 单例,QObject | 集成所有IService+ScanEngine+DieBonder/TurretSorter+2ms视觉触发 |

### 3.2 framework/mvc/ — MVC框架（4个类）

| 文件 | 类 | 类型 | 核心职责 |
|------|-----|------|---------|
| BaseModel.h/.cpp | `BaseModel` | 基类,QObject | notifyDataChanged(key)信号驱动，无m_data |
| BaseView.h/.cpp | `BaseView` | 基类,QWidget | updateView()+onSlowRefresh(100ms降频)，m_model为protected |
| BaseController.h/.cpp | `BaseController` | 基类,QObject | registerAction+handleUserAction分发 |
| MVCManager.h/.cpp | `MVCManager` | 单例,QObject | registerMVC自动连线3条链 |

### 3.3 core/types/ — 基础类型（8个文件）

| 文件 | 类/枚举 | 核心职责 |
|------|---------|---------|
| PackMLTypes.h | PackMLState(18) + PackMLCommand(11) | ISA-TR88 PackML标准 |
| AlarmTypes.h | `AlarmCodeInfo` | 报警码信息 |
| ChannelTypes.h | ChannelMode | 通道模式枚举 |
| SystemTypes.h | SystemMode/SystemState | 系统模式/状态 |
| AxisTypes.h | `AxisParam`(18字段) | 轴参数 |
| StationTypes.h | `StationChannelDef`/`StationParamDef`/`StationDef`/`StationGroupDef` | 工位定义 |
| CoorSysTypes.h | `CoorSysAxisMapping`/`CoorSysPosition`/`CoorSysDef` | 坐标系定义 |
| FlowTypes.h | FlowNode/FlowConnection/FlowGraphData 前向声明 | 流程图类型 |

### 3.4 core/state/ — 状态机（3个类）

| 文件 | 类 | 类型 | 核心职责 |
|------|-----|------|---------|
| MicroStateMachine.h | `MicroStateMachine` | 基类,IService,IScannable | 单周期多步闪击+bindAxis(IAxis*)+bindCrdChannel(ICrdChannel*) |
| PackMLStateMachine.h/.cpp | `PackMLStateMachine` | QObject,IService | 18状态11命令+转换表+autoAdvance瞬态推进 |
| SystemStateMachine.h | `SystemStateMachine` | 单例,QObject,IService | 聚合PackML+SystemMode |

### 3.5 core/channel/ — 通道通信（4个类）

| 文件 | 类 | 类型 | 核心职责 |
|------|-----|------|---------|
| ChannelSlot.h | `ChannelSlot` | struct,alignas(64) | 原子通道槽，4种模式(Passthrough/DoubleHandshake/Queue/RequestResponse) |
| ChannelTable.h | `ChannelTable` | 模板类 | 编译期固定大小(256)通道表 |
| ChannelRouter.h | `ChannelRouter` | 单例,IService | 路由写入+传播 |
| RingBuffer.h | `RingBuffer` | 模板类 | 无锁SPSC环形缓冲区(256元素) |

### 3.6 core/flow/ — 流程引擎（5个文件，18个类/struct）

| 文件 | 类/struct | 核心职责 |
|------|-----------|---------|
| FlowNodeTypes.h | 13个参数struct + CompiledFlowStep + CompiledFlow | MoveAbs/MoveRel/WaitTime/WaitCondition/IOOutput/Cylinder/Homing/Condition/ForLoop/WhileLoop/TaskCmd等 |
| DelayerTimer.h | `DelayerTimer` | 非阻塞延时 |
| EdgeDetector.h | `EdgeDetector` | 上升沿/下降沿检测 |
| FlowExecutor.h/.cpp | `FlowExecutor` | QThread流程执行器，12种节点执行，暂停/恢复/中止 |
| FlowScheduler.h | `FlowScheduler` | 单例,IService | FlowExecutor生命周期管理 |

### 3.7 core/motion/ — 运动抽象（3个类）

| 文件 | 类 | 类型 | 核心职责 |
|------|-----|------|---------|
| SimulationEngine.h | `SimulationEngine` | 单例,IService | 仿真轴管理+QTimer异步回放 |
| MotionBridge.h | `MotionBridge` | 单例,IService | 双模式(仿真/硬件)+回调+信号 |
| CoorSysManager.h | `CoorSysManager` | 单例,IService | 坐标系管理+轴映射+位置解析 |

### 3.8 core/alarm/ — 报警管理

| 文件 | 类 | 核心职责 |
|------|-----|---------|
| AlarmManager.h | `AlarmManager` | registerAlarmCode/raiseAlarm/acknowledge/clearAlarm |

### 3.9 core/station/ — 工位编排

| 文件 | 类 | 核心职责 |
|------|-----|---------|
| StationOrchestrator.h/.cpp | `StationOrchestrator` | 组合模式递归编排 |

### 3.10 core/config/ — 配置系统

| 文件 | 类 | 核心职责 |
|------|-----|---------|
| ConfigLoader.h | `ConfigLoader` | JSON加载/保存 |

### 3.11 core/scan/ — 四层任务调度（7个类/struct）

| 文件 | 类/struct | 类型 | 核心职责 |
|------|-----------|------|---------|
| ScanEngine.h | `IScannable` | 纯虚接口 | Tier1工位扫描接口 |
| | `ScanGroup` | struct | 扫描组(线程+统计+绑核) |
| | `ScanEngine` | 单例,IService | Tier1硬实时: 50μs忙等+QPC+绑核+YieldProcessor |
| ComputeEngine.h | `IComputeTask` | 纯虚接口 | Tier1.5计算任务接口 |
| | `ComputeGroup` | struct | 计算组(线程+触发) |
| | `ComputeEngine` | 单例,IService | Tier1.5触发驱动: SwitchToThread等待 |
| SoftTimerScheduler.h | `SoftTimerScheduler` | 单例,IService | Tier2软实时: QTimer(PreciseTimer) |
| ScanConfig.h | `ScanTaskConfig`/`ScanConfig` | struct | 4级任务分层+JSON序列化+tasksByTier/tasksByCore |
| ScanStatistics.h | `ScanStatistics` | struct | lock-free CAS扫描统计 |

### 3.12 hal/ — 硬件抽象层（4个插件，16个类）

| 文件 | 类 | 继承 | DLL | 核心职责 |
|------|-----|------|-----|---------|
| IHwInterface.h | `IAxis` | 纯虚 | — | 20+方法: 伺服/运动/状态/位置/报警 |
| | `IDigitalIO` | 纯虚 | — | getDi/getDo/setDo |
| | `ICrdChannel` | 纯虚 | — | lineMove/arcMove/waitInPos/waitTime/waitDi/start/stop |
| | `ICardManager` | 纯虚 | — | openCard/closeCard/scanEcat/getAxis/getDigitalIO/getCrdChannel |
| imc/ImcHardware.h | `ImcAxis` | IAxis | IMC_Library.dll | IMC_StartPtpMove/IMC_GetAxSts/IMC_GetAxPrfPos |
| | `ImcDigitalIO` | IDigitalIO | | ⚠️getDi/getDo/setDo返回false(T1) |
| | `ImcCrdChannel` | ICrdChannel | | IMC_CrdLineMove/IMC_CrdWaitInPos/IMC_CrdWaitTimeDI |
| | `ImcCardManager` | ICardManager | | IMC_OpenCard/IMC_ScanCardEcat(⚠️阻塞40s) |
| leadshine_pulse/LeadshinePulseHardware.h | `LeadshinePulseAxis` | IAxis | LTDMC.dll | dmc_pmove_unit/dmc_check_done/dmc_write_sevon_pin |
| | `LeadshinePulseDigitalIO` | IDigitalIO | | dmc_read_inbit/dmc_write_outbit |
| | `LeadshinePulseCrdChannel` | ICrdChannel | | dmc_line_move_unit/dmc_conti_wait_inpos |
| | `LeadshinePulseCardManager` | ICardManager | | dmc_board_init (无EtherCAT) |
| leadshine_ecat/LeadshineEcatHardware.h | `LeadshineEcatAxis` | IAxis | LTSMC.dll | smc_pmove_unit/smc_check_done/smc_set_servo_on |
| | `LeadshineEcatDigitalIO` | IDigitalIO | | smc_read_inbit/smc_write_outbit |
| | `LeadshineEcatCrdChannel` | ICrdChannel | | smc_line_move_unit/smc_conti_wait_inpos |
| | `LeadshineEcatCardManager` | ICardManager | | smc_board_init+smc_connect(⚠️阻塞) |
| simulation/SimulationHardware.h | `SimulationAxis` | IAxis | — | simulateTick(dtMs)模拟运动 |
| | `SimulationDigitalIO` | IDigitalIO | — | QVector<bool>仿真IO |
| | `SimulationCrdChannel` | ICrdChannel | — | 空操作仿真插补 |
| | `SimulationCardManager` | ICardManager | — | 工厂模式创建仿真设备 |

### 3.13 shared/ — 共享业务逻辑（5个文件，7个类）

| 文件 | 类 | 继承 | 核心职责 |
|------|-----|------|---------|
| VirtualSimulationAxis.h | `VirtualSimulationAxis` | IAxis | 旧版仿真轴(兼容)，推荐用SimulationAxis |
| IDevice.h | `IDevice`/`ITcpDevice`/`IModbusDevice` | 纯虚 | Tier3事件驱动外设接口 |
| VisionInspectTask.h | `VisionInspectTask` | IComputeTask | 视觉检测任务基类 |
| DieBonder.h | `DieBonderStation` | IScannable | 固晶机9步状态机，构造函数接受ICardManager* |
| | `DieBonderVision` | IComputeTask | 固晶机视觉对齐 |
| TurretSorter.h | `TurretStation` | IScannable | 转塔6步状态机，构造函数接受ICardManager* |
| | `TurretVision` | IComputeTask | 转塔视觉分类 |

### 3.14 ui/ — UI层（6个文件）

| 文件 | 类 | 核心职责 |
|------|-----|---------|
| MainWindow.h | `MainWindow` | QTabWidget+Mode菜单+addStationTab(QWidget*)+setStatusText() |
| models/StationModel.h | `StationModel` | 强类型+TagEngine集成 |
| controllers/StationController.h | `StationController` | registerAction+Orchestrator订阅 |
| views/StationDashboardWidget.h | `StationDashboardWidget` | updateView+onSlowRefresh+userAction |
| views/DieBonderWidget.h | `DieBonderWidget` | 固晶机UI: UPH进度条/周期/步骤/位置/视觉/扫描统计 |
| views/TurretSorterWidget.h | `TurretSorterWidget` | 转塔UI: UPH/索引/分选/7工位状态表 |

### 3.15 examples/ — 独立例程

| 文件 | 类 | 说明 |
|------|-----|------|
| main.cpp | — | QApplication + ExampleWindow |
| ExampleWindow.h | `ExampleWindow` | 双Tab+Start/Stop+2ms视觉触发 |
| DieBonder.h | `DieBonderStation` | ⚠️旧版，无ICardManager参数(T2) |
| TurretSorter.h | `TurretStation` | ⚠️旧版，无ICardManager参数(T2) |
| DieBonderWidget.h | `DieBonderWidget` | 固晶机UI |
| TurretSorterWidget.h | `TurretSorterWidget` | 转塔UI |
| ExampleRunner.h | `ExampleRunner` | 例程运行器 |
| examples.pro | — | QT += core gui widgets, LIBS += -lwinmm |

---

## 四、HAL层详细设计

### 4.1 三厂商API对比

| 功能 | 汇川IMC60G | 雷赛脉冲型 | 雷赛EtherCAT型 |
|------|-----------|-----------|---------------|
| DLL | IMC_Library.dll | LTDMC.dll | LTSMC.dll |
| 函数前缀 | `IMC_*` | `dmc_*` | `smc_*` |
| PTP运动 | `IMC_StartPtpMove` | `dmc_pmove_unit` | `smc_pmove_unit` |
| 速度设置 | `IMC_SetAxMvPara` | `dmc_set_profile_unit` | `smc_set_profile_unit` |
| 到位检查 | `IMC_GetAxSts→ARRIVE_BIT` | `dmc_check_done` | `smc_check_done` |
| 位置读取 | `IMC_GetAxPrfPos` | `dmc_get_position_unit` | `smc_get_axis_pos` |
| 伺服使能 | `IMC_SetEcatAxMode` | `dmc_write_sevon_pin` | `smc_set_servo_on` |
| 报警检查 | `IMC_GetAxSts→ALARM_BIT` | `dmc_get_alarm_input` | `smc_read_axis_err_code` |
| 直线插补 | `IMC_CrdLineMove` | `dmc_line_move_unit` | `smc_line_move_unit` |
| 等待到位 | `IMC_CrdWaitInPos` | `dmc_conti_wait_inpos` | `smc_conti_wait_inpos` |
| 等待DI | `IMC_CrdWaitTimeDI` | `dmc_conti_wait_di` | `smc_conti_wait_di` |
| 卡初始化 | `IMC_OpenCard` | `dmc_board_init` | `smc_board_init` |
| EtherCAT扫描 | `IMC_ScanCardEcat` ⚠️40s | 不支持 | `smc_connect` ⚠️ |

### 4.2 阻塞函数映射

| 阻塞函数 | 厂商 | 阻塞时间 | 必须在Tier3 |
|---------|------|---------|-----------|
| `IMC_ScanCardEcat(card, 40)` | 汇川 | 最长40秒 | ✅ |
| `IMC_OpenCard(card)` | 汇川 | 数秒 | ✅ |
| `dmc_board_init()` | 雷赛脉冲 | 数秒 | ✅ |
| `smc_board_init()` | 雷赛EtherCAT | 数秒 | ✅ |
| `smc_connect(card, timeout)` | 雷赛EtherCAT | timeout秒 | ✅ |

### 4.3 插补Wait函数说明

`IMC_CrdWaitInPos`/`IMC_CrdWaitTimeDI`等**不阻塞调用线程**。它们是预装载到插补缓冲区的指令，等待发生在硬件/固件侧。但缓冲区满时可能背压阻塞，可通过`getSpace()`/`getBufSpace()`提前检查避免。

---

## 五、关键技术决策

| # | 决策 | 原因 |
|---|------|------|
| D1 | IAxis从4方法扩展到20+方法 | 对齐汇川IMC60G/雷赛DMC5X10完整API |
| D2 | 新增ICrdChannel接口 | 汇川/雷赛插补缓冲区API是核心功能 |
| D3 | 雷赛脉冲/EtherCAT拆分为两个插件 | 实际是两个不同DLL(LTDMC.dll vs LTSMC.dll) |
| D4 | ICardManager工厂模式 | 切换硬件只换CardManager实例 |
| D5 | 插补Wait预装载不阻塞 | 等待发生在硬件/固件侧 |
| D6 | MicroStateMachine单周期多步闪击 | while循环穿透纯软件步，物理等待步挂起 |
| D7 | 四层任务调度 | Windows非实时系统的最优妥协方案 |
| D8 | TagEngine无锁原子看板 | alignas(64)+atomic acquire-release，纳秒级读写 |

### 固晶机UPH 120K时序分解

```
30ms/颗 = 50μs扫描 × 600 tick/颗

DieBonderStation 9步状态机:
  GotoWafer(纯软件,穿透) → WaitWaferArr(物理等待,挂起) →
  PickDie(触发视觉,穿透) → GotoSubstrate(等视觉结果,挂起) →
  WaitSubArr(物理等待,挂起) → BondDie(纯软件,穿透) →
  GotoHome(纯软件,穿透) → WaitHomeArr(物理等待,挂起) →
  Done(计数+重启,穿透)
```

---

## 六、待完成Phase规划

### Phase 13: 技术债务清理 + HAL运行时插件化

**目标**：修复所有技术债务，实现HAL运行时插件加载

#### 13.1 修复ImcDigitalIO（T1）

| 文件 | 修改 | 新增类/方法 |
|------|------|-----------|
| hal/imc/ImcHardware.h | ImcDigitalIO实现 | `getDi()` → 调用`IMC_GetEcatAxDi` |
| | | `getDo()` → 调用`IMC_GetEcatAxDi`解析DO位 |
| | | `setDo()` → 调用`IMC_SetEcatAxDo` |

#### 13.2 同步examples/（T2）

| 文件 | 修改 |
|------|------|
| examples/DieBonder.h | 构造函数改为`(QString, int, ICardManager*)`，移除直接new VirtualSimulationAxis |
| examples/TurretSorter.h | 构造函数改为`(QString, StationType, int, ICardManager*)`，移除直接new VirtualSimulationAxis |
| examples/examples.pro | 添加hal/INCLUDEPATH和HEADERS |
| examples/ExampleWindow.h | 使用SimulationCardManager替代VirtualSimulationAxis |

#### 13.3 HAL运行时插件加载（T3）

| 文件 | 新增类 | 核心职责 |
|------|--------|---------|
| hal/HalPluginLoader.h | `HalPluginLoader` | QLibrary动态加载厂商DLL，运行时创建ICardManager实例 |
| hal/HalPluginLoader.h | `HalPluginFactory` | 插件工厂：根据JSON配置选择CardManager |

**HalPluginLoader设计**：

```cpp
class HalPluginFactory {
public:
    static ICardManager* create(const QString& vendor) {
        if (vendor == "simulation") return &SimulationCardManager::instance();
        if (vendor == "imc")        return loadPlugin<ImcCardManager>("IMC_Library.dll");
        if (vendor == "ls_pulse")   return loadPlugin<LeadshinePulseCardManager>("LTDMC.dll");
        if (vendor == "ls_ecat")    return loadPlugin<LeadshineEcatCardManager>("LTSMC.dll");
        return &SimulationCardManager::instance();
    }
private:
    template<typename T>
    static ICardManager* loadPlugin(const QString& dllName);
};
```

#### 13.4 ScanConfig JSON加载（T6）

| 文件 | 修改 |
|------|------|
| core/scan/ScanConfig.h | 添加`static ScanConfig fromJson(const QString& path)` |
| core/config/ConfigLoader.h | 添加`loadScanConfig()`/`saveScanConfig()` |
| framework/kernel/Application.h | 从JSON加载ScanConfig替代硬编码 |

#### 13.5 Modbus外设骨架（T7）

| 文件 | 新增类 | 核心职责 |
|------|--------|---------|
| shared/ModbusDevice.h | `ModbusDevice` | IModbusDevice实现，QModbusClient轮询 |

---

### Phase 14: 集成测试 + 性能基准

**目标**：建立测试体系，验证50μs扫描精度

#### 14.1 测试框架搭建

| 文件 | 类 | 核心职责 |
|------|-----|---------|
| tests/tests.pro | — | QtTest测试项目 |
| tests/tst_tagengine.cpp | `TestTagEngine` | TagEngine原子读写性能测试 |
| tests/tst_servicebus.cpp | `TestServiceBus` | 拓扑排序+环检测+生命周期 |
| tests/tst_scanengine.cpp | `TestScanEngine` | 50μs周期精度+绑核+统计 |
| tests/tst_computeengine.cpp | `TestComputeEngine` | 触发延迟+超时检测 |
| tests/tst_microsm.cpp | `TestMicroStateMachine` | 单周期多步闪击+物理等待挂起 |
| tests/tst_packml.cpp | `TestPackMLStateMachine` | 18状态11命令转换验证 |
| tests/tst_channel.cpp | `TestChannelRouter` | 通道分配+路由+RingBuffer |
| tests/tst_hal.cpp | `TestHalInterface` | IAxis/ICrdChannel接口一致性 |
| tests/tst_simulation.cpp | `TestSimulationHardware` | SimulationAxis物理仿真 |

#### 14.2 性能基准

| 测试项 | 目标 | 方法 |
|--------|------|------|
| ScanEngine 50μs周期精度 | 抖动<10μs | QueryPerformanceCounter统计 |
| TagEngine读写延迟 | <100ns | 高频循环读写计时 |
| ComputeEngine触发延迟 | <500μs | trigger到onTrigger计时 |
| ChannelSlot原子读写 | <50ns | SPSC压力测试 |
| ScanStatistics CAS更新 | <100ns | 多线程并发更新 |

#### 14.3 内存检查

| 工具 | 检查项 |
|------|--------|
| Valgrind/Dr.Memory | 内存泄漏 |
| cppcheck | 静态分析 |
| clang-tidy | 代码规范 |

---

### Phase 15: 诊断监控面板

**目标**：实时波形显示、生产统计、报警历史

#### 15.1 示波器Widget

| 文件 | 新增类 | 核心职责 |
|------|--------|---------|
| ui/views/OscilloscopeWidget.h | `OscilloscopeWidget` | 实时波形显示，TagEngine数据源 |
| ui/views/OscilloscopeWidget.h | `OscilloscopeChannel` | 波形通道：tagKey+颜色+缩放 |
| ui/views/OscilloscopeWidget.h | `OscilloscopeDataBuffer` | 环形数据缓冲区，固定深度 |

**OscilloscopeWidget设计要点**：
- 数据源：TagEngine原子读取，Tier2 1ms采样
- 绘制：QPainter双缓冲，避免闪烁
- 通道：最多8通道同屏，可独立缩放
- 触发：上升沿/下降沿/自动/单次
- 游标：时间/幅值测量

#### 15.2 生产统计Service

| 文件 | 新增类 | 核心职责 |
|------|--------|---------|
| core/stats/ProductionStatsService.h | `ProductionStatsService` | 单例,IService：UPH/OEE/良率统计 |
| core/stats/ProductionStatsService.h | `ProductionStats` | struct：totalCount/goodCount/failCount/uph/oee/cycleTime |
| ui/views/ProductionStatsWidget.h | `ProductionStatsWidget` | 生产统计面板：UPH趋势图/良率饼图/OEE仪表盘 |

#### 15.3 报警历史

| 文件 | 新增类 | 核心职责 |
|------|--------|---------|
| ui/views/AlarmHistoryWidget.h | `AlarmHistoryWidget` | 报警历史列表：时间/码/级别/确认/清除 |
| core/alarm/AlarmManager.h | 扩展 | 添加alarmHistory()方法，QList<AlarmRecord> |

#### 15.4 ScanEngine统计仪表板

| 文件 | 新增类 | 核心职责 |
|------|--------|---------|
| ui/views/ScanStatsWidget.h | `ScanStatsWidget` | 扫描统计：Min/Max/Avg/Overrun/Cycles实时曲线 |

---

### Phase 16: 流程编辑器

**目标**：可视化流程图编辑，编译到CompiledFlow执行

#### 16.1 节点注册表

| 文件 | 新增类 | 核心职责 |
|------|--------|---------|
| core/flow/NodeRegistry.h | `NodeRegistry` | 单例：注册可用节点类型，提供元信息 |
| core/flow/NodeRegistry.h | `NodeMetaInfo` | struct：类型/名称/输入端口/输出端口/参数定义 |

#### 16.2 流程编辑器Widget

| 文件 | 新增类 | 核心职责 |
|------|--------|---------|
| ui/views/FlowEditorWidget.h | `FlowEditorWidget` | 流程图编辑画布 |
| ui/views/FlowEditorWidget.h | `FlowNodeWidget` | 单个节点UI：图标+端口+参数 |
| ui/views/FlowEditorWidget.h | `FlowConnectionWidget` | 节点间连线 |
| ui/views/FlowEditorWidget.h | `FlowEditorScene` | QGraphicsScene管理节点和连线 |
| ui/views/FlowEditorWidget.h | `FlowPaletteWidget` | 节点面板：拖拽创建节点 |

**FlowEditorWidget设计要点**：
- 基于QGraphicsView/QGraphicsScene
- 节点拖拽创建（从FlowPaletteWidget拖入）
- 端口连线（输出→输入）
- 参数编辑（双击节点弹出属性对话框）
- 编译：FlowGraphData → CompiledFlow
- 保存/加载：JSON序列化

#### 16.3 编译器

| 文件 | 新增类 | 核心职责 |
|------|--------|---------|
| core/flow/FlowCompiler.h | `FlowCompiler` | FlowGraphData → CompiledFlow 编译器 |
| core/flow/FlowCompiler.h | `FlowCompileError` | struct：错误类型+节点ID+描述 |

---

### Phase 17: 生产化打磨

**目标**：统一日志、错误处理、代码规范、性能优化

#### 17.1 日志框架

| 文件 | 新增类 | 核心职责 |
|------|--------|---------|
| core/log/LogManager.h | `LogManager` | 单例：分级日志(DEBUG/INFO/WARN/ERROR) |
| core/log/LogManager.h | `LogEntry` | struct：时间/级别/模块/消息 |
| core/log/LogManager.h | `ILogSink` | 纯虚接口：日志输出目标 |

#### 17.2 错误处理统一

| 文件 | 新增类 | 核心职责 |
|------|--------|---------|
| core/error/ErrorCode.h | `AeternaError` | enum：统一错误码 |
| core/error/ErrorCode.h | `ErrorCategory` | enum：HAL/Motion/Scan/Flow/Config分类 |
| core/error/Result.h | `Result<T>` | 模板：返回值+错误码，替代bool返回 |

#### 17.3 代码规范

| 项目 | 工具 | 目标 |
|------|------|------|
| 静态分析 | cppcheck + clang-tidy | 0 warning |
| 内存检查 | Dr.Memory | 0 leak |
| 编译优化 | -O2 -Wall -Wextra | 0 warning |
| 命名规范 | 统一检查 | 类PascalCase/方法camelCase/变量m_prefix |

---

## 七、编译环境

| 项目 | 值 |
|------|------|
| Qt版本 | 5.14.0 (mingw73_64) |
| 编译器 | MinGW 7.3 64-bit (C++14) |
| 构建系统 | qmake + Makefile |
| 关键依赖 | -lwinmm (Windows多媒体定时器) |
| 编译命令 | `qmake Aeterna.pro -spec win32-g++ && mingw32-make -j1` |
| 注意事项 | PATH中Qt MinGW必须在Strawberry Perl之前; -j2可能OOM |

### 编译修复记录

| 问题 | 修复 |
|------|------|
| QList不支持初始化列表赋值 | 给ScanTaskConfig添加显式构造函数 |
| _mm_pause()编译失败 | 改用Windows原生YieldProcessor() |
| Strawberry Perl链接器干扰 | PATH中Qt MinGW路径优先 |
| ScanStatistics含atomic不可拷贝 | 返回const指针替代值拷贝 |
| QVector<bool>::resize两参数 | 改为单参数resize |

---

## 八、Phase优先级与依赖关系

```
Phase 13 (技术债务+HAL插件化)
    │
    ├──→ Phase 14 (集成测试+性能基准)
    │         │
    │         └──→ Phase 17 (生产化打磨)
    │
    └──→ Phase 15 (诊断监控面板) ──→ 可与Phase 16并行
    │
    └──→ Phase 16 (流程编辑器) ──→ 可与Phase 15并行
```

**关键路径**：Phase 13 → Phase 14 → Phase 17

**可并行**：Phase 15 和 Phase 16 互不依赖，可同时开发

---

## 九、新增文件汇总

| Phase | 新增文件 | 新增类 |
|-------|---------|--------|
| 13 | hal/HalPluginLoader.h | HalPluginFactory |
| 13 | shared/ModbusDevice.h | ModbusDevice |
| 14 | tests/tests.pro | — |
| 14 | tests/tst_tagengine.cpp | TestTagEngine |
| 14 | tests/tst_servicebus.cpp | TestServiceBus |
| 14 | tests/tst_scanengine.cpp | TestScanEngine |
| 14 | tests/tst_computeengine.cpp | TestComputeEngine |
| 14 | tests/tst_microsm.cpp | TestMicroStateMachine |
| 14 | tests/tst_packml.cpp | TestPackMLStateMachine |
| 14 | tests/tst_channel.cpp | TestChannelRouter |
| 14 | tests/tst_hal.cpp | TestHalInterface |
| 14 | tests/tst_simulation.cpp | TestSimulationHardware |
| 15 | ui/views/OscilloscopeWidget.h | OscilloscopeWidget / OscilloscopeChannel / OscilloscopeDataBuffer |
| 15 | core/stats/ProductionStatsService.h | ProductionStatsService / ProductionStats |
| 15 | ui/views/ProductionStatsWidget.h | ProductionStatsWidget |
| 15 | ui/views/AlarmHistoryWidget.h | AlarmHistoryWidget |
| 15 | ui/views/ScanStatsWidget.h | ScanStatsWidget |
| 16 | core/flow/NodeRegistry.h | NodeRegistry / NodeMetaInfo |
| 16 | ui/views/FlowEditorWidget.h | FlowEditorWidget / FlowNodeWidget / FlowConnectionWidget / FlowEditorScene / FlowPaletteWidget |
| 16 | core/flow/FlowCompiler.h | FlowCompiler / FlowCompileError |
| 17 | core/log/LogManager.h | LogManager / LogEntry / ILogSink |
| 17 | core/error/ErrorCode.h | AeternaError / ErrorCategory |
| 17 | core/error/Result.h | Result<T> |

**新增总计**：22个文件，30+个类
