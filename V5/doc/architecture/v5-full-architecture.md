# Aeterna V5 — 全景架构设计

> 从框架骨架到业务场景落地，从功能抽象到工艺实现，一份文档贯通全部。
> 本文是 V5 的**顶层设计图纸**，所有模块开发以此为纲。

---

## 目录

```
第一部分：架构总览
  第1章  九层架构全景图
  第2章  设计哲学（5条核心原则）

第二部分：基础层（L1~L5，从类型到硬件）
  第3章  类型系统（L1）
  第4章  框架层（L2）— ServiceBus / MVC / DeviceList / Plugin
  第5章  核心引擎层（L3）— TaskScheduler / ScanEngine / FlowExecutor / 状态机 / 报警
  第6章  硬件驱动层（L4）— 倍福风格注册表 + DLL适配
  第7章  数据交换层（L5）— IOMap + TagEngine

第三部分：业务层（L6~L9，从设备到工艺）
  第8章  抽象设备层（L6）— ServoAxis / Cylinder / Vacuum / Camera
  第9章  功能层（L7）— Pick / Place / SoftLand / VisionAlign
  第10章 工站层（L8）— 状态机 + 流程执行器 + 设备集合
  第11章 工艺层（L9）— 固晶 / SMT / 分选完整工艺

第四部分：横切层（贯穿 L1~L9）
  第12章 调试工具层 — 示波器(QCustomPlot) / 变量监控 / 手动调试面板
  第13章 持久化层 — 配置管理 / 状态快照 / 配方管理
  第14章 配置文件体系 — 5层JSON配置

第五部分：性能与演进
  第15章 多核极致性能 — 双模式部署 / 跨核IOMap / RK3506 AMP
  第16章 超高速半导体优化 — 14项优化 / 时间预算
  第17章 业界对标分析 — 倍福/CODESYS/贝加莱/西门子/AB
  第18章 开发路线图 — 6阶段32步
  第19章 一页纸总结
```

---

# 第一部分：架构总览

---

## 第1章：九层架构全景图

### 1.1 分层视图（从底到顶）

```
┌─────────────────────────────────────────────────────────────────────┐
│ Layer 9 │ 工艺层 (Process)                                          │
│         │ 固晶工艺 / SMT贴片 / 分选 / 焊线                          │
│         │ DieBonderProcess / SmtProcess / SorterProcess             │
├─────────┼─────────────────────────────────────────────────────────┤
│ Layer 8 │ 工站层 (Station)                                          │
│         │ 取料工站 / 贴装工站 / 检测工站 / 上下料工站               │
│         │ 每个工站 = 状态机 + 流程执行器 + 设备集合                  │
├─────────┼─────────────────────────────────────────────────────────┤
│ Layer 7 │ 功能层 (Function)                                         │
│         │ 贴装/拾取/视觉对位/柔性着地/点胶/焊接/扫码                 │
│         │ 由多个原子动作组合而成                                     │
├─────────┼─────────────────────────────────────────────────────────┤
│ Layer 6 │ 抽象设备层 (Device)                                       │
│         │ ServoAxis / Cylinder / Sensor / Valve / Camera / Laser   │
│         │ 业务直接操作，背后读写 IOMap                               │
├─────────┼─────────────────────────────────────────────────────────┤
│ Layer 5 │ 数据交换层 (IOMap + TagEngine)                            │
│         │ IOMap: 批量硬件数据交换（纳秒级）                          │
│         │ TagEngine: 全局数据标签看板（类PLC的M/D区）                │
├─────────┼─────────────────────────────────────────────────────────┤
│ Layer 4 │ 硬件驱动层 (Driver)                                       │
│         │ Simulation / Leadshine / IMC / ZMotion / Beckhoff        │
│         │ 每个扫描周期批量 exchange                                  │
├─────────┼─────────────────────────────────────────────────────────┤
│ Layer 3 │ 核心引擎层 (Core Engine)                                  │
│         │ TaskScheduler → ScanEngine / MotionPlanner / FlowExecutor  │
│         │ StateMachine / AlarmManager / ScopeSampler / Watchdog      │
├─────────┼─────────────────────────────────────────────────────────┤
│ Layer 2 │ 框架层 (Framework)                                        │
│         │ ServiceBus / MVC / CommandRouter / DeviceList / Plugin    │
├─────────┼─────────────────────────────────────────────────────────┤
│ Layer 1 │ 类型系统 (Types)                                          │
│         │ PackMLTypes / AxisTypes / AlarmTypes / FlowTypes / ...   │
└─────────────────────────────────────────────────────────────────────┘

  ╔═══════════════════════════════════════════════════════════════╗
  ║          横切层：贯穿 L1~L9 所有层                              ║
  ║                                                               ║
  ║  ┌─ Debug & Diagnostics ──────────────────────────────────┐  ║
  ║  │ ScopeView (示波器)     — QCustomPlot多通道实时波形采样与回放  │  ║
  ║  │ VariableMonitor (变量表) — 所有变量实时监控             │  ║
  ║  │ DeviceMonitor (设备树)  — 设备状态可视化                │  ║
  ║  │ IOMonitor (IO面板)      — DI/DO/AI/AO 实时查看          │  ║
  ║  │ ManualDebugPanel(手动)  — 工站/轴选择+JOG+IO手动控制    │  ║
  ║  │ PerformanceProfiler     — 扫描周期耗时分析              │  ║
  ║  │ AlarmPanel (报警面板)   — 报警实时显示与历史            │  ║
  ║  │ FlowDebugger (流程调试) — 单步/断点/变量检查            │  ║
  ║  └──────────────────────────────────────────────────────────┘  ║
  ║                                                               ║
  ║  ┌─ Persistence & Config ─────────────────────────────────┐  ║
  ║  │ ConfigManager          — JSON 配置热加载                │  ║
  ║  │ StatePersistenceService — 运行时状态快照与回滚          │  ║
  ║  │ RecipeManager          — 产品配方管理                   │  ║
  ║  └──────────────────────────────────────────────────────────┘  ║
  ╚═══════════════════════════════════════════════════════════════╝
```

### 1.2 各层一句话定位

| 层 | 定位 | 类比 |
|----|------|------|
| L1 类型系统 | 全局数据字典 | 倍福的 Tc2_System |
| L2 框架层 | 骨架和血管 | 倍福的 TwinCAT 运行时 |
| L3 核心引擎 | 心脏（扫描循环+任务调度） | 倍福的 PLC Task |
| L4 驱动层 | 神经末梢 | 倍福的 EtherCAT Master |
| L5 数据交换 | 血液（数据流） | 倍福的 Process Data Image |
| L6 抽象设备 | 器官（功能单元） | 倍福的 FB_Motor |
| L7 功能层 | 动作（组合行为） | 倍福的 MC_MoveAbsolute |
| L8 工站层 | 工作站 | 倍福的一个 PLC Program |
| L9 工艺层 | 产品工艺 | 倍福的完整工程 |

---

## 第2章：设计哲学

```
1. 硬件无关性
   换控制卡 = 改 JSON 配置，零代码修改
   倍福ESI理念 → JSON设备描述
   CODESYS设备描述理念 → JSON驱动注册表

2. 数据驱动
   IOMap批量交换（纳秒级读写，每周期1次DLL调用）
   倍福Process Data Image理念

3. 扫描式执行
   非阻塞，每tick只推进一步
   无sleep等待，无线程切换
   倍福PLC Task理念

4. 静态所有权
   DeviceList拥有设备，工站借用指针
   运行期间设备地址不变，无需null检查
   不用shared_ptr，零开销

5. 化繁为简
   最小复杂度解决当前问题
   不做过早抽象，不为假设需求设计
   三行重复优于一个错误的抽象
```

---

# 第二部分：基础层（L1~L5）

---

## 第3章：类型系统（L1）

### 3.1 类型清单

| 类型文件 | 定义内容 |
|---------|---------|
| **SystemTypes** | SystemMode（空闲/手动/自动/半自动）、SystemState（6种含急停） |
| **AxisTypes** | AxisState（5种）、AxisParam（限位、线性/旋转标识） |
| **PackMLTypes** | PackMLState（17种ISA-88标准状态）、PackMLCommand（9种标准命令） |
| **StationTypes** | StationType（固晶/转塔分选/通用）、StationDef、ChannelDef |
| **ChannelTypes** | ChannelMode（直通/双握手/队列/请求响应） |
| **CoorSysTypes** | 坐标系轴映射（比例/偏移/反向）、坐标系定义 |
| **AlarmTypes** | AlarmLevel（Info/Warning/Error/Critical）、AlarmRecord |
| **FlowTypes** | FlowNodeType（14种）、FlowNode、FlowLink |
| **ConfigTypes** | SystemConfig、AxisHardwareConfig、HardwareConfig、ProcessConfig |

### 3.2 设计原则

```
- 全部为 POD 结构（Plain Old Data），无虚函数
- 支持JSON序列化/反序列化（QJsonDocument）
- 固定大小，启动时分配
- 所有层共享同一套类型定义
```

---

## 第4章：框架层（L2）

### 4.1 ServiceBus — 服务总线

```
职责：服务注册中心 + 依赖管理

服务生命周期（4阶段）：
  Created → Initialized → Started → Stopped → Destroyed

依赖管理：
  每个服务声明 dependencies()
  ServiceBus 使用 Kahn 拓扑排序确定初始化顺序
  检测循环依赖（DFS）→ 报错拒绝启动

服务注册：
  ServiceBus::registerService<MotionBridge>("MotionBridge", {"ServiceBus","TagEngine"})
  ServiceBus::initializeAll()  // 拓扑排序后依次调用 initialize()
  ServiceBus::startAll()       // 依次调用 start()
  ServiceBus::stopAll()        // 逆序调用 stop()
```

### 4.2 IService 接口

```cpp
class IService {
public:
    virtual ~IService() = default;
    virtual QString serviceName() const = 0;
    virtual QStringList dependencies() const { return {}; }
    virtual ServiceState lifecycleState() const = 0;
    virtual bool initialize() = 0;
    virtual bool start() = 0;
    virtual bool stop() = 0;
    virtual bool destroy() = 0;
};
```

### 4.3 DeviceList — 设备注册表

```
职责：倍福风格的硬件注册表

启动时：
  1. 读取 hardware-config.json
  2. 加载驱动 DLL（QLibrary）
  3. 创建驱动实例 → IHardwareDriver*
  4. 注册到 DeviceList

运行时查询：
  DeviceList::axis("PickAxis")  → ServoAxis*
  DeviceList::cylinder("PickCylinder") → Cylinder*
  DeviceList::dio("PickVacuum") → DigitalIO*

所有权：
  DeviceList 拥有所有设备（Qt parent-child）
  工站持有非拥有原始指针（借用）
  设备生命周期 ≥ 工站生命周期 → 无悬空风险
```

### 4.4 CommandRouter — 命令路由

```
职责：按名称注册和分发命令

  CommandRouter::registerCommand("MoveAbsolute", [](QVariantMap params) {
      auto axis = DeviceList::instance().axis(params["axis"].toString());
      axis->moveTo(params["target"].toDouble(), params["speed"].toDouble());
  });

  CommandRouter::dispatch("MoveAbsolute", {{"axis","PickAxis"},{"target",120.5}});

手动调试面板和自动流程都通过 CommandRouter 下发命令，走相同路径。
```

### 4.5 MVC 框架

| 模块 | 核心功能 |
|------|---------|
| **BaseModel** | 数据模型基类：dataChanged/stateChanged/errorOccurred 信号 |
| **BaseView** | 视图基类：自动订阅Model，内置100ms慢刷新定时器分离高频数据与UI渲染 |
| **BaseController** | 控制器基类：action→slot 映射表，QMetaObject反射分发用户动作 |
| **MVCManager** | MVC三元组注册中心，自动完成Model↔View↔Controller双向绑定 |

### 4.6 PluginManager — 插件管理

```
统一插件架构（3类）：
  IPlugin          — 基础接口（Utility类插件）
  IHALPlugin       — 硬件抽象插件（对应一套控制卡DLL）
  IBusinessPlugin  — 业务逻辑插件（对应一种工站逻辑）

支持：
  - 运行时动态加载/卸载（QLibrary）
  - 热更新（备份→卸载→加载→恢复状态）
  - HAL插件独占式（同时只激活一个HAL插件）
```

---

## 第5章：核心引擎层（L3）

### 5.1 TaskScheduler — 任务调度引擎（心脏起搏器）

> 精确控制每个任务的执行节奏。

**可配置任务三要素**：

```
┌──────────────────────────────────────────────┐
│ 1. 扫描周期（period_us）                      │
│    范围：50μs ~ 10,000,000μs(10s)             │
│    精度：±1μs（QueryPerformanceCounter）       │
├──────────────────────────────────────────────┤
│ 2. 优先级（priority）                         │
│    范围：0(空闲) ~ 99(紧急)                    │
│    Emergency=99 急停/看门狗                    │
│    HardRT=95   EtherCAT主站                    │
│    RealTime=80 运动规划                        │
│    High=60     逻辑扫描                        │
│    Normal=40   视觉处理                        │
│    Low=20      UI渲染                          │
│    Idle=0      日志                            │
├──────────────────────────────────────────────┤
│ 3. CPU核心亲和（coreAffinity）                │
│    -1 = 不绑定（系统调度）                     │
│    0~N = 绑定到指定核（独占）                   │
└──────────────────────────────────────────────┘
```

**标准任务调度表**：

| 任务 | 周期 | 优先级 | 核 | 职责 |
|------|------|--------|-----|------|
| Watchdog | 10ms | 99 | 0 | 急停检测+任务超时监控 |
| EtherCatMaster | 125μs | 95 | 0 | EtherCAT周期帧收发 |
| MotionPlanner | 250μs | 80 | 1 | S曲线插补+前馈补偿 |
| ForceSenseTask | 100μs | 90 | 1 | 高速力采样（柔性着地用） |
| ScanEngine | 1ms | 60 | 2 | 工站扫描(Input→Logic→Output) |
| StateMachine | 1ms | 59 | 2 | PackML状态机推进 |
| FlowExecutor | 1ms | 58 | 2 | 流程图节点推进 |
| AlarmChecker | 1ms | 57 | 2 | 报警条件检测 |
| ScopeSampler | 1ms | 55 | 2 | 示波器采样 |
| VisionProcessor | 5ms | 40 | 3 | 图像处理 |
| UiRenderer | 16ms | 20 | -1 | Qt 60Hz刷新 |
| NetworkCom | 50ms | 15 | -1 | OPC UA/MQTT |
| ConfigWatcher | 100ms | 10 | -1 | JSON配置热监控 |
| StateSnapshot | 10s | 5 | -1 | 状态快照 |
| Logger | 100ms | 0 | -1 | 日志落盘 |

**调度引擎核心逻辑**：

```
核0线程（EtherCAT + Watchdog，最高优先级）：
  每125μs：EtherCAT周期帧收发（写IOMap.Input，读IOMap.Output）
  每10ms：急停DI检测 + 任务超时检查

核1线程（运动规划，硬实时）：
  每250μs：检查运动指令队列 → S曲线计算 → 写IOMap.PlannedPos
  每100μs（可选）：高速ADC力采样（柔性着地时启用）

核2线程（逻辑层，软实时）：
  每1ms：ScanEngine三阶段（Exchange→Logic→Exchange）
         FlowExecutor节点推进 / StateMachine状态转换
         AlarmChecker条件检测 / ScopeSampler多通道采样

核-1（不绑核，系统调度）：
  UI 60Hz / 网络 20Hz / 配置 10Hz / 日志 10Hz / 快照 0.1Hz
```

### 5.2 ScanEngine — 扫描引擎（心脏）

```
每个扫描周期（默认 1ms）：
┌─────────────────────────────────────────────┐
│ Phase 1: Input Exchange           (~50μs)   │
│   driver->exchangeInput(&ioMap)             │
│   批量读硬件状态 → 写入 IOMap.InputArea      │
├─────────────────────────────────────────────┤
│ Phase 2: Logic Scan               (~300μs)  │
│   for each station:                         │
│     station->onExecuteScan()                │
│     ├── 读 IOMap（硬件状态，纳秒级）         │
│     ├── 状态机推进                          │
│     └── 写 IOMap（控制指令，纳秒级）         │
├─────────────────────────────────────────────┤
│ Phase 3: Output Exchange          (~50μs)   │
│   driver->exchangeOutput(&ioMap)            │
│   批量读 IOMap.OutputArea → 写入硬件         │
├─────────────────────────────────────────────┤
│ Phase 4: Watchdog                 (~1μs)    │
│   检查周期是否超时 + 检查急停信号            │
└─────────────────────────────────────────────┘
  总计 < 500μs（1ms 周期内充裕）
```

### 5.3 FlowExecutor — 流程执行器

```
职责：执行可视化流程图（类似倍福的流程图编程）

非阻塞执行模型：
  每个 tick 只推进一个节点，不等到位
  运动指令发送后立即推进到"等待到位"节点
  下一个 tick 检查到位状态

节点类型（14种）：
  Start / End / Action / Condition / Delay
  WaitDI / SetDO / MoveAbs / MoveRel / MoveCoorSys
  CallFlow / Parallel / Merge / Script

状态：
  Idle → Running → (Paused) → Completed
                   → (Aborted)
```

### 5.4 双层 PackML 状态机

```
系统级 (SystemStateManager)：
  Idle → Starting → Execute → Complete → Idle
               ↗ Hold → Unhold ↗
  Stopping → Stopped
  Aborting → Aborted → Resetting → Idle
  管理全局模式：Auto / Manual

工站级 (每个 Station 内含一个)：
  独立的 PackML 状态机
  接收系统级的命令转发
  报警传播到系统级
```

### 5.5 AlarmManager — 报警管理

```
报警生命周期：触发 → 活跃 → 确认 → 清除

报警分级与传播：
  Info:     记录日志，不影响运行
  Warning:  工站级 Hold（暂停当前工站）
  Error:    工站级 Stop + 系统级 Hold
  Critical: 系统级 Abort（急停全部）

报警存储：
  活跃表：当前未清除的报警
  历史表：最近 1000 条记录
```

---

## 第6章：硬件驱动层（L4）

> 详细设计见 [hardware-registry-design.md](hardware-registry-design.md) 和 [motion-card-architecture.md](motion-card-architecture.md)

### 6.1 倍福风格驱动注册表

```
                    hardware-config.json
                           │
                   ┌───────┴───────┐
                   │  DeviceList    │ ← 启动时加载配置
                   │  (设备注册表)   │
                   └───────┬───────┘
                           │ 创建
           ┌───────────────┼───────────────┐
           │               │               │
    ┌──────┴──────┐ ┌──────┴──────┐ ┌──────┴──────┐
    │ Leadshine   │ │ IMC Driver  │ │ Simulation  │
    │ Driver      │ │             │ │ Driver      │
    │ exchange()  │ │ exchange()  │ │ exchange()  │
    │ LTDMC.dll   │ │ IMC.lib     │ │ QTimer      │
    └──────┬──────┘ └──────┬──────┘ └──────┬──────┘
           │               │               │
           └───────┬───────┘───────────────┘
                   │
              ┌────┴────┐
              │ IOMap   │ ← 每周期批量交换
              └────┬────┘
                   │
              抽象设备层使用
```

### 6.2 IHardwareDriver 统一接口

```cpp
class IHardwareDriver {
public:
    virtual ~IHardwareDriver() = default;
    virtual bool initialize(const QVariantMap& config) = 0;
    virtual void exchangeInput(IOMap* ioMap) = 0;   // 硬件 → IOMap
    virtual void exchangeOutput(IOMap* ioMap) = 0;  // IOMap → 硬件
    virtual void shutdown() = 0;
    virtual QStringList capabilities() const = 0;    // 能力查询
};
```

### 6.3 已支持的驱动

| 驱动 | DLL | 轴数 | IO | 特色 |
|------|-----|------|-----|------|
| SimulationDriver | 无 | 8 | 32DI/32DO | QTimer物理仿真，开发测试 |
| LeadshinePulseDriver | LTDMC.dll | 4-8 | 16DI/16DO | 雷赛脉冲方向控制卡 |
| LeadshineEcatDriver | LTDMC.dll | 8 | 64DI/64DO | 雷赛EtherCAT总线 |
| ImcDriver | IMC_Library.dll | 8 | 32DI/32DO | IMC品牌控制卡 |
| ZMotionDriver | zauxdll.dll | 8+ | 64DI/64DO | 正运动EtherCAT(多轴插补/MoveOp/PSO) |

### 6.4 切换硬件 = 改 JSON

```json
{
  "drivers": [
    {
      "name": "MotionCard_A",
      "driver": "leadshine_pulse",      // ← 改这一行即可切换品牌
      "config": { "cardNo": 0, "axisCount": 8 }
    }
  ]
}
```

---

## 第7章：数据交换层（L5）

> 详细设计见 [iomap-device-design.md](iomap-device-design.md)

### 7.1 IOMap 内存布局

```
┌──────────────────────────────────────────────────────────────┐
│ Axis Data (每个轴 64 bytes = 1 cache line)                    │
├──────────────────────────────────────────────────────────────┤
│ Axis[0]  │ Input: actualPos, actualVel, statusWord, alarmCode │
│          │ Output: targetPos, targetVel, controlWord, mode     │
├──────────┼───────────────────────────────────────────────────┤
│ Axis[1]  │ ...                                                   │
│ ...      │                                                       │
│ Axis[N]  │                                                       │
├──────────┴───────────────────────────────────────────────────┤
│ DIO Data                                                     │
│ DI[0..127]  (4 × uint32)                                    │
│ DO[0..127]  (4 × uint32)                                    │
├──────────────────────────────────────────────────────────────┤
│ Analog Data                                                  │
│ AI[0..7]    (8 × double)                                    │
│ AO[0..7]    (8 × double)                                    │
└──────────────────────────────────────────────────────────────┘

特性：
  - alignas(64) 避免 CPU 缓存行伪共享
  - 连续内存布局提高 cache 命中率
  - 固定大小，启动时分配，运行时零分配
  - 无锁——扫描周期天然保证数据一致性
```

### 7.2 TagEngine — 全局数据标签

```
类PLC的数据共享机制（倍福的M/D区理念）：

  TagEngine::write("UPH", 18432);
  TagEngine::write("CycleCount", 1500);
  TagEngine::write("Mode", "Auto");

  int uph = TagEngine::read("UPH").toInt();

  变更通知（信号槽）：
  TagEngine::subscribe("UPH", [](QVariant value) {
      ui->uphLabel->setText(QString::number(value.toInt()));
  });

支持类型：Bool / Int / Double / String
```

---

# 第三部分：业务层（L6~L9）

---

## 第8章：抽象设备层（L6）

> 详细设计见 [device-lifecycle-design.md](device-lifecycle-design.md)

### 8.1 设备类型清单

| 设备类 | 操作 | 组合关系 |
|--------|------|---------|
| **ServoAxis** | moveTo/home/servoOn/position/isInPosition | — |
| **StepperAxis** | 同 ServoAxis 但无编码器反馈 | — |
| **Cylinder** | extend/retract/isExtended/isRetracted | = DO + 2×DI |
| **Valve** | on/off | = DO |
| **Sensor** | isOn/waitForOn | = DI |
| **Vacuum** | on/off/hasPart | = DO + DI |
| **Camera** | trigger/getResult | 独立（视觉SDK） |
| **Laser** | on/off/setPower | = AO + DO |
| **Heater** | setTemp/readTemp | = AO + AI + PID |

### 8.2 复合设备组合规则

```
原始设备（直接对应 IOMap 字段）：
  ServoAxis     → IOMap.axisData[id]
  DigitalInput  → IOMap.dioData.di[bank] bit
  DigitalOutput → IOMap.dioData.do[bank] bit
  AnalogInput   → IOMap.analogData.ai[ch]
  AnalogOutput  → IOMap.analogData.ao[ch]

复合设备（由原始设备组合）：
  Cylinder = DigitalOutput(阀门) + DigitalInput(伸出到位) + DigitalInput(缩回到位)
  Vacuum   = DigitalOutput(吸真空) + DigitalInput(吸到产品)
```

### 8.3 设备生命周期

```
启动时间线（保证安全）：
  T1: DeviceList 创建所有设备
  T2: Station.onInitialize() 获取指针      ← 此后地址固定不变
  T3: Station 运行（数小时/数天）          ← 指针永远有效，无需检查
  T4: Station.stop() 停止访问
  T5: DeviceList 析构                     ← Station已停止，无悬空风险

设计原则：静态所有权，运行期间设备地址不变，零开销。
```

---

## 第9章：功能层（L7）

### 9.1 功能 = 原子动作的组合

```
功能层不是"另一个抽象"，而是把"常用的动作序列"封装成可复用的方法

功能（Function）vs 流程（Flow）：
  Flow = 用户自定义的执行图（可可视化编辑）
  Function = 框架预置的标准动作序列（代码级封装）

功能可以被 Flow 调用，也可以被工站直接调用。
功能内部使用抽象设备，不接触 IOMap。
```

### 9.2 标准功能库

| 功能 | 输入 | 输出 | 内部设备 | 说明 |
|------|------|------|---------|------|
| **Pick** | 轴, 吸嘴, 高度 | 成功/失败 | ServoAxis+Vacuum | 拾取：下降→开真空→抬升→检查 |
| **Place** | 轴, 吸嘴, 高度 | 成功/失败 | ServoAxis+Vacuum | 贴放：下降→关真空→抬升 |
| **SoftLand** | 轴, 力阈值, 速度 | 接触位置 | ServoAxis+AnalogInput | 柔性着地：快移→微步→检测力突变 |
| **VisionAlign** | 相机, 参考坐标 | 偏移XY+角度 | Camera | 视觉对位：拍照→计算偏移→输出 |
| **Inspect** | 相机, 判定标准 | OK/NG | Camera | 质量检测：拍照→算法判定 |
| **Dispense** | 轴轨迹, 胶量 | 成功/失败 | ServoAxis+Valve | 点胶：按轨迹运动同时开/关胶阀 |
| **Scan** | 扫码器 | 条码字符串 | Camera/Scanner | 扫码：触发→读取→解码 |

### 9.3 功能实现示例：Pick（拾取）

```
Pick(ServoAxis& zAxis, Vacuum& nozzle, double pickHeight):
  Step 1: zAxis.moveTo(pickHeight, fastSpeed)     // 快速下降到取料高度
  Step 2: wait zAxis.isInPosition()
  Step 3: nozzle.on()                              // 开真空
  Step 4: delay(vacuumStableTime)                  // 等真空稳定
  Step 5: zAxis.moveTo(safeHeight, slowSpeed)     // 慢速抬升（防甩料）
  Step 6: wait zAxis.isInPosition()
  Step 7: return nozzle.hasPart()                  // 检查是否吸到

可以是阻塞式（waitForPosition）或扫描式（step machine）
```

---

## 第10章：工站层（L8）

### 10.1 工站内部结构

```
┌─ Station ──────────────────────────────────────────────┐
│                                                       │
│  ┌─ PackMLStateMachine ─┐  (工站级状态机)              │
│  │ Idle/Execute/Hold/... │                            │
│  └───────────┬───────────┘                            │
│              │                                        │
│  ┌───────────┴───────────────────────────────────────┐│
│  │ FlowExecutor (流程执行器)                          ││
│  │   执行该工站的工艺流程图                            ││
│  │   节点调用功能层或直接操作设备                       ││
│  └───────────┬───────────────────────────────────────┘│
│              │                                        │
│  ┌───────────┴───────────────────────────────────────┐│
│  │ Device Set (设备集合)                              ││
│  │   m_axes:    ServoAxis* × N                       ││
│  │   m_cylinders: Cylinder* × M                     ││
│  │   m_sensors:  Sensor* × K                        ││
│  │   m_camera:   Camera* (可选)                     ││
│  └───────────────────────────────────────────────────┘│
│                                                       │
│  ┌─ StationModel ──────┐  ┌─ Counters ──────────┐   │
│  │ 当前状态/步骤/参数   │  │ goodCount/badCount  │   │
│  └─────────────────────┘  │ cycleTime/uph       │   │
│                           └─────────────────────┘   │
└───────────────────────────────────────────────────────┘
```

### 10.2 工站三阶段模型

```
阶段 1: Manual（手动）
  ├── 轴点动 (Jog+/Jog-)
  ├── 轴绝对/相对移动
  ├── IO 手动控制
  └── 回零操作

阶段 2: Homing（回零）
  ├── 所有轴依次回零
  ├── 回零顺序由配置决定
  └── 所有轴回零完成后才能进入 Auto

阶段 3: Auto（自动）
  ├── FlowExecutor 执行工艺流程图
  ├── 每个周期：取料→对位→贴装→检测→计数
  └── 支持 Hold（暂停）/ Resume（恢复）
```

### 10.3 标准工站类型

| 工站 | 设备 | 工艺流程 | 应用 |
|------|------|---------|------|
| **取料工站** | Z轴 + 真空 + 传感器 | 拾取晶圆/元件 | 固晶/SMT |
| **贴装工站** | XYZ轴 + 真空 + 视觉 | 对位+贴装 | 固晶/SMT |
| **检测工站** | 相机 + 光源 | 拍照+判定 | 固晶/SMT |
| **上下料工站** | 传送带 + 传感器 | 产品进出 | 通用 |
| **点胶工站** | XYZ轴 + 胶阀 | 轨迹点胶 | 封装 |

---

## 第11章：工艺层（L9）

### 11.1 固晶工艺完整流程

```
固晶机（Die Bonder）完整工艺：

┌─────────┐   ┌─────────┐   ┌─────────┐   ┌─────────┐   ┌─────────┐
│  晶圆   │   │  取料   │   │ 视觉    │   │  贴装   │   │  检测   │
│  上料   │──→│  拾取   │──→│ 对位    │──→│  贴装   │──→│  判定   │
│         │   │         │   │         │   │         │   │         │
│ Wafer   │   │ Pick    │   │ Vision  │   │ Place   │   │ Inspect │
│ Loading │   │ Die     │   │ Align   │   │ Die     │   │ Quality │
└─────────┘   └─────────┘   └─────────┘   └─────────┘   └─────────┘
     │                                                         │
     │                    ┌──────────┐                         │
     │                    │  计数    │                         │
     └───────────────────→│  统计    │←────────────────────────┘
                          │ good/bad │
                          │  UPH     │
                          └──────────┘

详细步骤分解：

  1. 晶圆上料
     ├── 传送臂从晶圆盒取晶圆
     ├── 展开到工作台
     └── 晶圆图（Wafer Map）标记 good/bad Die

  2. 取料（Pick）
     ├── 顶针从底部顶起晶圆
     ├── Z轴下降到取料高度
     ├── 开真空吸嘴
     ├── Z轴抬升（慢速，防甩料）
     └── 记录取料位置

  3. 视觉对位（Vision Align）
     ├── 相机拍照取料后的元件
     ├── 计算与目标位置的偏移（X/Y/θ）
     └── 将偏移补偿到贴装位置

  4. 贴装（Place）
     ├── XY轴移动到贴装位（含偏移补偿）
     ├── Z轴下降到基板高度
     ├── SoftLand（柔性着地，防止压碎芯片）
     ├── 关真空
     ├── Z轴抬升
     └── 记录贴装位置

  5. 检测（Inspect）
     ├── 相机拍照贴装结果
     ├── 判定：偏移/角度/缺胶/损伤
     └── 记录 good/bad
```

### 11.2 SMT 贴片工艺

```
SMT 贴片机完整工艺：

┌─────────┐  ┌─────────┐  ┌─────────┐  ┌─────────┐  ┌─────────┐
│ PCB     │  │ 元件    │  │ 视觉    │  │ 贴装    │  │ 检测    │
│ 上料    │  │ 拾取    │  │ 对位    │  │ 贴装    │  │ 判定    │
│         │→│         │→│         │→│         │→│         │
│ PCB     │  │ Pick    │  │ Vision  │  │ Place   │  │ Inspect │
│ Index   │  │ Feeder  │  │ Align   │  │ PCB     │  │ AOI     │
└─────────┘  └─────────┘  └─────────┘  └─────────┘  └─────────┘

与固晶的差异：
  - 元件来源：供料器（Feeder / Tape / Tray）而非晶圆
  - 基板：PCB 而非基板/引线框架
  - 对位精度：±0.05mm（固晶 ±0.01mm）
  - 速度更快：UPH 可达 100,000+
```

### 11.3 数据流全链路

```
操作员点击"启动"
  │
  ├── Controller 收到 → Model.setState(Running)
  │
  ├── FlowExecutor 开始执行
  │   节点: MoveAbs(PickAxis, 120.5, 100)
  │     │
  │     ├── 解析参数：axis="PickAxis", pos=120.5, vel=100
  │     ├── 查找设备：DeviceList::axis("PickAxis") → ServoAxis&
  │     ├── 调用：pickAxis.moveTo(120.5, 100)
  │     │   └── 写 IOMap: axisData[0].targetPos = 120.5（非阻塞，立即返回）
  │     └── 推进到下一个节点：WaitCondition(PickAxis.isInPosition)
  │
  ├── 下一个扫描周期（1ms 后）
  │   ├── Phase 1: exchangeInput → dmc_get_position → ioMap.axisData[0].actualPos
  │   ├── Phase 2: station->onExecuteScan() → isInPosition() → false（还在移动）
  │   └── Phase 3: exchangeOutput
  │
  ├── ...（持续 ~3ms 的物理运动）...
  │
  ├── 第 N 个扫描周期
  │   ├── exchangeInput: actualPos = 120.499mm
  │   ├── isInPosition() → true！（到位！）
  │   └── FlowExecutor 推进到下一个节点
  │
  └── UI 更新（100ms 定时器）
      └── StationDashboard 显示 PickAxis.position = 120.499mm
```

---

# 第四部分：横切层（贯穿 L1~L9）

---

## 第12章：调试工具层

> 详细设计见 [debug-tools-design.md](debug-tools-design.md)

### 12.1 调试工具在架构中的位置

```
调试工具是"横切层"——它可以访问 L1~L9 所有层的数据，但不被任何层依赖。

  L9 工艺层     ────┐
  L8 工站层     ────┤
  L7 功能层     ────┤
  L6 设备层     ────┤  调试工具只读访问这些层的数据
  L5 IOMap      ────┤  （单向依赖：调试层→各层，各层不→调试层）
  L4 驱动层     ────┤
  L3 引擎层     ────┤
  L2 框架层     ────┤
  L1 类型系统   ────┘
                    │
           ┌────────┴────────┐
           │ Debug Tool Layer │  ← 横切，只读
           └─────────────────┘
```

### 12.2 工具套件一览

| 工具 | 对标 | 核心能力 | 刷新率 |
|------|------|---------|--------|
| **ScopeView** | 倍福 Scope View | 多通道实时波形、触发、游标、录制回放 | 扫描周期内采样 |
| **VariableMonitor** | 倍福 Watch | 任意变量实时值表 | 100ms |
| **DeviceMonitor** | 倍福 System Manager | 设备状态树形可视化 | 100ms |
| **IOMonitor** | 倍福 I/O Dialog | DI/DO/AI/AO 实时查看 | 50ms |
| **ManualDebugPanel** | 倍福 Manual Mode | 工站/轴选择+JOG+IO手动控制 | 50ms |
| **PerformanceProfiler** | 倍福 Task Time Chart | 扫描周期耗时分解 | 每周期 |
| **AlarmPanel** | 倍福 Message Logger | 报警实时显示、历史查询 | 事件驱动 |
| **FlowDebugger** | 倍福 PLC Debug | 流程图单步/断点/变量检查 | 调试模式 |

### 12.3 示波器（ScopeView）— 基于 QCustomPlot

**选型理由**：

| 特性 | QCustomPlot | Qwt | 自绘 | QtCharts |
|------|-------------|-----|------|----------|
| 实时性能 | ★★★★★ | ★★★★ | ★★★★★ | ★★★ |
| OpenGL | 内置 | 需配置 | 手动 | 无 |
| 多Y轴 | 8轴 | 支持 | 手动 | 无 |
| 游标 | 内置 | 支持 | 手动 | 无 |
| 集成成本 | 极低(2文件) | 中 | 高 | 中 |

**采样集成**：

```
示波器采样嵌入 ScanEngine 的扫描周期：

  ScanEngine.onScanTick():
    Phase 1: exchangeInput(&ioMap)         // 硬件→IOMap
    Phase 2: scopeSampler->onScanTick()     // ★ 示波器采样（读IOMap, 纳秒级）
    Phase 3: station->onExecuteScan()       // 工站逻辑
    Phase 4: exchangeOutput(&ioMap)         // IOMap→硬件

  采样开销 < 0.05ms/周期 → 可忽略
```

**采样源**：IOMap（轴/IO） / Tag（UPH/计数） / Device（Cylinder/Vacuum） / 任意C++变量

**渲染**：60Hz QCustomPlot replot，OpenGL模式 0.3ms/帧

### 12.4 手动调试面板（ManualDebugPanel）

```
┌─ 手动调试面板 ─────────────────────────────────────────────────────┐
│                                                                    │
│  工站选择: [▼ 固晶工站]    模式: ● 手动  ○ 自动                   │
│                                                                    │
│  ┌─ 轴选择 ────┐  ┌─ 轴状态(50ms刷新) ──────────────────┐        │
│  │ ● BondAxis  │  │ 位置: 120.503mm  速度: 0.0mm/s     │        │
│  │ ○ PickAxis  │  │ 伺服: ●已使能  到位: ●是           │        │
│  └─────────────┘  └────────────────────────────────────┘        │
│                                                                    │
│  ┌─ JOG点动 ───────────────────────────────────────────────┐     │
│  │  速度:[──●──]50mm/s   [◄ JOG-]    [JOG+ ►]            │     │
│  └─────────────────────────────────────────────────────────┘     │
│                                                                    │
│  ┌─ 定量运动 ──────────────────────────────────────────────┐     │
│  │  绝对: [50.000]mm [执行]   相对: [10.0]mm [执行]       │     │
│  └─────────────────────────────────────────────────────────┘     │
│                                                                    │
│  ┌─ 轴操作 ──┐  ┌─ IO控制(该工站关联) ─────────────────────┐    │
│  │ [使能][失能]│  │ DI: PickSensor●ON  BondSensor○OFF       │    │
│  │ [回零][停止]│  │ DO: PickVacuum[ON/OFF] BondVacuum[...]  │    │
│  │ [清除报警]  │  └─────────────────────────────────────────┘    │
│  └────────────┘                                                    │
│                                                                    │
│  安全: ●就绪 ●使能 ●无报警 ●门关 ○急停OK  模式:手动             │
└────────────────────────────────────────────────────────────────────┘
```

**安全联锁6项检查**：
1. 系统模式 = Manual
2. 急停未触发
3. 安全门已关闭
4. 无活跃报警
5. 目标在软限位范围
6. 轴已使能

**JOG 实现**：按住按钮→持续移动，松开→立即停止（pressure-release安全机制）

**命令路由**：ManualDebugPanel → CommandRouter → MotionBridge → IOMap → Driver（与自动模式完全相同路径）

---

## 第13章：持久化层

| 模块 | 核心功能 |
|------|---------|
| **ConfigManager** | JSON配置管理：嵌套键值（点分隔路径）、QFileSystemWatcher文件监听+防抖自动重载 |
| **StatePersistenceService** | 运行时状态快照：StateProvider回调注册、定时快照（10s）、回滚N步、自动清理（上限10份） |
| **RecipeManager** | 配方管理：名称/版本/元件列表/参数表，JSON持久化，热切换 |

---

## 第14章：配置文件体系

```
config/
├── system.json                  — 系统配置（扫描周期/看门狗/UI刷新率）
├── hardware-config.json         — 硬件配置（驱动注册表）
├── device-config.json           — 设备映射（逻辑名→IOMap）
├── station-config.json          — 工站配置（设备集合/参数/通道）
├── flow/                        — 流程图定义
│   ├── pick-flow.json
│   ├── place-flow.json
│   └── inspect-flow.json
├── recipe/                      — 配方
│   ├── default-recipe.json
│   └── product-xxx.json
└── alarm-config.json            — 报警规则
```

**配置链路**：

```
system.json → 扫描周期=1ms, UI刷新=100ms, 看门狗=1000ms

hardware-config.json → drivers:[LeadshineDriver], resources:[Card0]

device-config.json → PickAxis→Card0/axis0, PickVacuum→Card0/DO0.0

station-config.json → PickStation: axes=[PickAxis], devices=[PickCylinder]

flow/pick-flow.json → Start→MoveAbs→WaitDI→Place→End

recipe/default-recipe.json → pickHeight:0.5mm, placeSpeed:50mm/s
```

---

# 第五部分：性能与演进

---

## 第15章：多核极致性能架构

> 详细设计见 [task-scheduler-and-semiconductor-optimization.md](task-scheduler-and-semiconductor-optimization.md)

### 15.1 双模式部署

```
┌──────────────────────────────────────────────────────────────────────┐
│  模式 A：PC + 运动控制卡（当前）          模式 B：RK3506 AMP 直驱（未来）│
│  ┌──────────────────────────┐           ┌──────────────────────────┐│
│  │      IPC (x86)           │           │     RK3506 SoC           ││
│  │  ┌─ Core0 ──────────┐   │           │  ┌────────────────────┐  ││
│  │  │ ScanEngine        │   │           │  │ Core-A0: Linux+Qt  │  ││
│  │  │ FlowExecutor      │   │           │  │ (UI + 业务逻辑)     │  ││
│  │  └───────────────────┘   │           │  └────────────────────┘  ││
│  │  ┌─ Core1~N ────────┐   │           │  ┌────────────────────┐  ││
│  │  │ UI渲染 (Qt)       │   │           │  │ Core-A1: 运动规划   │  ││
│  │  └───────────────────┘   │           │  └────────────────────┘  ││
│  │       │ PCIe             │           │  ┌────────────────────┐  ││
│  │  ┌────┴──────────────┐  │           │  │ Core-M: DSMC直驱   │  ││
│  │  │ 雷赛/汇川/正运动卡  │  │           │  │ (PWM+编码器+IO)    │  ││
│  │  └───────────────────┘  │           │  └────────────────────┘  ││
│  └──────────────────────────┘           └──────────────────────────┘│
│  特点：1ms软实时                         特点：<100μs硬实时           │
└──────────────────────────────────────────────────────────────────────┘
```

### 15.2 多核任务分配

```
核0: EtherCAT主站(125μs/p95) + Watchdog(10ms/p99)
核1: 运动规划(250μs/p80) + 力采样(100μs/p90)
核2: 逻辑扫描(1ms/p60) + 流程(1ms/p58) + 状态机(1ms/p59) + 报警(1ms/p57) + 示波器(1ms/p55)
核3: 视觉处理(5ms/p40)
核-1: UI(16ms/p20) + 网络(50ms/p15) + 配置(100ms/p10) + 日志(100ms/p0)
```

### 15.3 跨核数据交换

```
核间通信唯一通道：共享内存 IOMap（零拷贝、无锁、cache-line对齐）

  核0(EtherCAT) ──→ IOMap.InputArea(只写) ──→ 核2(逻辑层只读)
  核1(运动规划) ──→ IOMap.PlannedPos(只写) ──→ 核0(读取输出到硬件)
  核2(逻辑层)   ──→ IOMap.OutputArea(只写) ──→ 核1(读取运动指令)

  无锁——时序保证一致性（类似EtherCAT周期同步）
  alignas(64) 避免 cache-line 伪共享
```

### 15.4 统一抽象层

```
同一套业务代码，两种部署模式：

  业务层：Station → FlowExecutor → Function → ServoAxis（完全相同）
     ↓ IHardwareDriver 统一接口

  PC模式:  exchangeInput() → dmc_get_position() [DLL调用]
  AMP模式: exchangeInput() → 读取共享内存 [DSMC核已写入]
  业务层无法感知差异！
```

### 15.5 性能对比

| 指标 | PC+控制卡 | RK3506 AMP | 倍福 TwinCAT |
|------|----------|------------|-------------|
| 扫描周期 | 1ms 软实时 | 100~250μs 硬实时 | 50~100μs 硬实时 |
| 运动规划 | 1ms（同频） | 250μs（独立核） | 50μs~1ms |
| 电流环 | N/A（驱动器内） | 50μs（DSMC直驱） | 50μs（驱动器内） |
| 核间延迟 | N/A（同进程） | <1μs（共享内存） | <1μs |
| 抖动 | ~50μs | <5μs | <1μs |
| 成本 | 中 | **低** | 高 |

---

## 第16章：超高速半导体设备优化

### 16.1 性能目标

```
固晶机 20K UPH = 180ms/颗
SMT贴片机 100K CPH = 36ms/片
引线键合 60 wires/s = 17ms/线

V5 目标：通过14项优化将固晶机从 180ms/颗 → 90ms/颗（理论40K UPH）
```

### 16.2 十四项关键优化

| # | 优化项 | 分类 | 传统 | V5优化 | 收益 |
|---|--------|------|------|--------|------|
| 1 | 运动指令预队列(FIFO) | 运动 | 段间~1ms | ~0ms | 10段省9ms |
| 2 | 硬件触发器(到位触发IO) | 运动 | ~1ms延迟 | <1μs | 1000× |
| 3 | PSO位置同步输出 | 运动 | ~1mm误差 | ~1μm | 1000× |
| 4 | S曲线运动规划 | 运动 | 梯形曲线 | jerk限制 | 时间-25% |
| 5 | 柔性着地Turbo | 感知 | ~15ms | ~3ms | 5× |
| 6 | 视觉飞拍(运动中拍照) | 感知 | 停止+拍照 ~15ms | 飞拍 ~0ms | -15ms |
| 7 | 零拷贝视觉数据 | 感知 | 25MB拷贝 ~5ms | 共享内存 0ms | 消除 |
| 8 | 高速力采样(100μs) | 感知 | 1ms采1次 | 100μs采10次 | 10× |
| 9 | IOMap cache预取 | 系统 | miss ~3μs | 预取 0μs | 消除 |
| 10 | 内存池预分配 | 系统 | new 1-10μs | 零分配 | 消除 |
| 11 | 批量DLL调用 | 系统 | 每操作1次 | 每周期1次 | 90%↓ |
| 12 | CPU性能模式锁定 | 系统 | 动态降频 | 锁定最高频 | 消除抖动 |
| 13 | 多工站流水线并行 | 并行 | 串行 | N工站并行 | 吞吐×N |
| 14 | 急停极速响应 | 安全 | ~1ms | <10μs | 100× |

### 16.3 固晶机时间预算对比

```
动作                 传统(ms)    V5优化(ms)    优化手段
────────────────────────────────────────────────────────
XY运动到取料位          15          12         预队列FIFO
Z下降到取料高度         20          15         S曲线规划
取料(真空+等待)         15           8         硬件触发器
Z上升                   15          10         S曲线规划
XY运动到对位            20          12         预队列FIFO
视觉对位                25           5         视觉飞拍
XY运动到贴装位          20          12         预队列FIFO
Z下降(柔性着地)         30           8         着地Turbo+高速力采样
贴装(关真空)            10           3         硬件触发器
Z上升                   10           5         S曲线规划
────────────────────────────────────────────────────────
总计                   180          90         50%时间节省 → 理论40K UPH
```

### 16.4 扫描周期内时间预算

```
1ms (1000μs) 扫描周期分配：

  Input Exchange:    ~30μs    (3.0%)
  Scope Sampling:     ~5μs    (0.5%)
  Logic Scan:       ~220μs    (22%)
  Output Exchange:   ~20μs    (2.0%)
  ────────────────────────────────────
  总使用:            ~275μs   (27.5%)
  余量:              ~725μs   (72.5%) → 可缩短到500μs(2kHz)或支持更多工站
```

---

## 第17章：业界对标分析

### 17.1 对标平台概览

| 平台 | 厂商 | 市场定位 | V5 借鉴点 |
|------|------|---------|----------|
| **TwinCAT 3** | 倍福 | PC-based #1 | IOMap/示波器/设备描述/扫描引擎 |
| **CODESYS** | 3S | 软PLC #1 | 功能块/设备描述/现场总线抽象 |
| **Automation Studio** | 贝加莱 | 包装/印刷领先 | 分层线程模型/PackML |
| **TIA Portal** | 西门子 | PLC全球#1 | PLC扫描模型/诊断 |
| **Studio 5000** | AB | 北美#1 | PackML深度集成/标签系统 |
| **MotionWorks** | 安川 | 运动控制领先 | 运动控制功能块 |

### 17.2 核心能力对比矩阵

| 能力 | 倍福 | CODESYS | 贝加莱 | 西门子 | AB | **V5** |
|------|------|---------|--------|--------|-----|--------|
| 扫描式执行 | PLC Task | Task | Runtime | OB1/OB35 | Task | **ScanEngine** |
| 硬件抽象 | ESI+PDO | 设备描述 | 驱动 | GSD | EDS | **JSON注册表** |
| 数据交换 | PDI | 全局变量 | 映射 | DB | Tag | **IOMap无锁** |
| 调试示波器 | Scope View | Trace | Scope | Trace | Trend | **QCustomPlot** |
| 状态机 | 用户实现 | 用户实现 | PackML | 用户实现 | Add-On | **PackML内置** |
| 热加载 | Online Change | Online Change | 部分 | 部分 | 不支持 | **流程图热更新** |

### 17.3 V5 差异化优势

```
V5 = 倍福IOMap + CODESYS功能块 + 贝加莱PackML + Qt原生UI + 流程图编程
   + 多核极致性能 + 可配置任务调度 + 半导体14项极速优化

  ┌──────────────────────────────────────────────────────────┐
  │ 1. 借鉴倍福的 Process Data Image（IOMap）              │
  │ 2. 借鉴 CODESYS 的功能块抽象（抽象设备层）              │
  │ 3. 借鉴贝加莱的 PackML 状态机深度集成                   │
  │ 4. 借鉴倍福的 Scope View（调试示波器）                  │
  │ 5. 借鉴CODESYS的设备描述文件（JSON配置）                │
  │ 6. 原生 Qt/C++ — UI 能力远超传统PLC                    │
  │ 7. 原生流程图编程 — 工艺工程师友好                     │
  │ 8. 原生热更新 — 换工艺不重启                           │
  └──────────────────────────────────────────────────────────┘

对比传统PLC：
  UI能力:   弱(HMI外接) → 强(Qt原生)
  工艺定制: 难(梯形图) → 易(流程图JSON)
  硬件成本: 高(专用PLC) → 低(IPC+运动卡)
  开发效率: 低(梯形图) → 高(C+++流程图)
  半导体:   弱 → 强(SoftLand等)
```

---

## 第18章：开发路线图

### Phase 1：骨架（L1~L3）

| 步骤 | 产出 | 验收 |
|------|------|------|
| 1 | 类型系统（9个头文件） | 全部编译通过 |
| 2 | ServiceBus + IService | 注册3个服务，拓扑排序初始化 |
| 3 | IOMap 数据结构 | 预分配+读写测试 |
| 4 | SimulationDriver | exchangeInput/Output 仿真 |
| 5 | ScanEngine + TaskScheduler | 三阶段扫描周期运行 |
| 6 | AlarmManager | 触发/确认/清除 |

### Phase 2：设备层（L4~L6）

| 步骤 | 产出 | 验收 |
|------|------|------|
| 7 | IHardwareDriver 接口 | exchangeInput/Output 定义 |
| 8 | DeviceList + JSON加载 | 配置创建设备 |
| 9 | ServoAxis | moveTo/position/isInPosition |
| 10 | DigitalInput / DigitalOutput | 读写IO |
| 11 | Cylinder / Vacuum | 复合设备 |
| 12 | 200次/秒运动测试 | 性能达标 |

### Phase 3：引擎层（L3 续）

| 步骤 | 产出 | 验收 |
|------|------|------|
| 13 | PackMLStateMachine | 17状态+9命令完整转换 |
| 14 | FlowExecutor | 14种节点+条件分支 |
| 15 | 阻塞式等待 | waitForPosition() |
| 16 | 扫描式执行 | onExecuteScan() |

### Phase 4：功能+工站（L7~L8）

| 步骤 | 产出 | 验收 |
|------|------|------|
| 17 | StationBase 模板 | 三阶段模型 |
| 18 | Pick/Place/SoftLand 功能 | 可独立测试 |
| 19 | VisionAlignment 功能 | 偏移计算 |
| 20 | DieBonderStation | 完整工艺循环 |
| 21 | RecipeManager | JSON 配方 |
| 22 | 工站间通信 | IOMap DI/DO 信号 |

### Phase 5：UI + 调试工具

| 步骤 | 产出 | 验收 |
|------|------|------|
| 23 | MVC 框架 | Model/View/Controller |
| 24 | MainWindow | 菜单/工具栏/标签页 |
| 25 | StationDashboard | UPH/状态/报警 |
| 26 | ManualDebugPanel | 工站选择/JOG/IO控制 |
| 27 | ScopeView (QCustomPlot) | 多通道实时波形 |
| 28 | AlarmPanel | 报警显示 |
| 29 | 完整系统联调 | 端到端 |

### Phase 6：真实硬件

| 步骤 | 产出 | 验收 |
|------|------|------|
| 30 | LeadshinePulseDriver | LTDMC.dll 封装 |
| 31 | ImcDriver + ZMotionDriver | DLL 封装 |
| 32 | 配置热切换 | JSON 修改后 reload |
| 33 | 硬件降级 | DLL 缺失→仿真 |

---

## 第19章：一页纸总结

```
Aeterna V5 = 倍福IOMap + CODESYS功能块 + 贝加莱PackML + Qt原生UI + 流程图编程
            + 多核极致性能 + 可配置任务调度 + 半导体14项极速优化

━━━ 架构总览 ━━━

九层分层 + 横切层：
  L1 类型 → L2 框架 → L3 引擎(TaskScheduler/ScanEngine) → L4 驱动 → L5 IOMap
  → L6 设备 → L7 功能 → L8 工站 → L9 工艺
                                                    ↕
  横切层：调试工具(示波器/手动调试/变量监控/设备树/IO面板) + 持久化(配置/快照/配方)

━━━ 任务调度 ━━━

可配置三要素：周期(50μs~10s) + 优先级(0~99) + CPU核心亲和(-1~N)
  核0: EtherCAT(125μs) + Watchdog(10ms)
  核1: 运动规划(250μs) + 力采样(100μs)
  核2: 逻辑扫描(1ms) + 流程(1ms) + 状态机(1ms) + 报警(1ms) + 示波器(1ms)
  核3: 视觉(5ms)
  核-1: UI(16ms) + 网络(50ms) + 日志(100ms)

━━━ 双模式部署 ━━━

  PC+控制卡（当前）↔ RK3506 AMP直驱（未来）→ IHardwareDriver 统一接口，业务零修改

━━━ 半导体14项优化 ━━━

  运动：FIFO预队列 + 硬件触发器 + PSO + S曲线
  感知：视觉飞拍 + 柔性着地Turbo + 零拷贝 + 高速力采样
  系统：cache预取 + 内存池 + 批量DLL + CPU锁定
  并行：多工站流水线 + 急停<10μs

  固晶机：180ms→90ms/颗（理论40K UPH）
  1ms周期内只用27.5%，余量72.5%

━━━ 四个零代码切换 ━━━

  切换硬件：改 JSON 配置（控制卡/AMP/EtherCAT 统一接口）
  切换工艺：改流程图 JSON（FlowExecutor热加载）
  切换配方：改 recipe JSON（RecipeManager热切换）
  切换平台：PC↔AMP（IHardwareDriver接口不变）
```

---

## 相关文档索引

| 文档 | 内容 |
|------|------|
| [hardware-registry-design.md](hardware-registry-design.md) | 倍福风格硬件注册表详细设计 |
| [iomap-device-design.md](iomap-device-design.md) | IOMap + 抽象设备层高性能设计 |
| [device-lifecycle-design.md](device-lifecycle-design.md) | 设备生命周期与所有权设计 |
| [motion-card-architecture.md](motion-card-architecture.md) | 控制卡架构对标（雷赛/汇川/正运动/ACS/Aerotech） |
| [task-scheduler-and-semiconductor-optimization.md](task-scheduler-and-semiconductor-optimization.md) | 任务调度引擎+半导体14项优化 |
| [debug-tools-design.md](debug-tools-design.md) | 调试工具详细设计（示波器+手动调试面板） |
| [function-block-architecture.md](function-block-architecture.md) | 倍福风格功能块架构 |
| [design-philosophy-v5.md](../design/design-philosophy-v5.md) | 27条设计哲学 |
| [requirements-v5.md](../requirements-v5.md) | 综合需求文档 |
| [development-guide.md](../development-guide.md) | 开发指南（48步） |
