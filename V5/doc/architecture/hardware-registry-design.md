# Aeterna V5 — 倍福风格硬件注册表开发规划

> 核心目标：借鉴倍福 TwinCAT 的 IO 设备添加机制，设计一套**硬件注册表（HardwareRegistry）**，
> 让任意品牌的硬件设备都可以通过统一的 `add()` 方法注册到表中，
> 业务层代码永远只操作逻辑名称，**更换硬件厂商时业务代码零修改**。

---

## 一、当前痛点深度分析

### 1.1 现有两套 HAL 接口

| 体系 | 接口 | 硬件切换方式 | 痛点 |
|------|------|------------|------|
| V4 | `IHALPlugin→ICardManager→IAxis/IDigitalIO/ICrdChannel` | 改 .pro + 重新编译 | 全是仿真，插件静态编译，无真实硬件能力 |
| 260510 | `IMotionEngine`（18个虚函数） | QPluginLoader 动态加载 | 配置链断裂，hardwareMap 注册了但不消费 |

### 1.2 当前硬件清单

| 品牌 | 型号 | SDK文件 | 通信方式 | 调用方式 |
|------|------|--------|---------|---------|
| 雷赛 | LT1000-8000 脉冲卡 | LTDMC.dll | 脉冲方向 | 编译期 #include + 静态链接 |
| 雷赛 | EtherCAT 总线卡 | LTDMC.dll (nmc_函数) | EtherCAT | 编译期 #include + 静态链接 |
| 汇川 | IMC60G 二代卡 | IMC_Library.h | EtherCAT | 编译期 #include + 静态链接 |
| 仿真 | 纯软件 | 无 | — | QTimer 驱动 |

### 1.3 核心问题

```
当前：换硬件 → 改插件代码 → 改业务逻辑 → 重新编译 → 全量测试

问题根因：
1. 业务层直接调用 IAxis::moveAbs() / IMotionEngine::moveAbs()
2. 不同厂商的 API 参数和返回值不同
3. 没有一张"设备表"把硬件抽象为统一的数据项
4. 配置文件 hardwareMap 注册了但没有代码去消费它
```

---

## 二、倍福 TwinCAT IO 机制分析

### 2.1 倍福是怎么做的

倍福 TwinCAT 的硬件添加流程：

```
步骤1：扫描总线 → 自动发现所有 EtherCAT 从站
步骤2：加载 ESI 文件 → 每个从站有标准化的设备描述
步骤3：PDO 映射 → 将从站的物理数据映射到符号名
步骤4：PLC 程序 → 直接操作符号名（如 Axis1.Position）
```

**倍福的核心抽象**：

| 层 | 倍福概念 | 说明 |
|---|---------|------|
| **符号层** | Symbol | `MAIN.Axis1.Position` — 逻辑名称 |
| **映射层** | PDO Mapping | 符号 ↔ 物理地址的映射表 |
| **设备层** | ESI (EtherCAT Slave Information) | XML 描述设备的IO数据格式 |
| **传输层** | EtherCAT / Profibus / CANopen | 实际通信协议 |

### 2.2 关键启示

倍福能做到"添加任意品牌设备"的原因：

1. **设备描述标准化**：不管什么品牌，都有统一的 ESI/XML 描述文件
2. **数据交换区域化**：所有设备共享一块 Process Data 区，按偏移读写
3. **符号映射解耦**：PLC 程序只认符号名，不接触物理地址
4. **驱动接口统一**：不管什么协议（EtherCAT/Profinet/CANopen），都实现相同的 IDataChannel 接口

---

## 三、V5 硬件注册表架构设计

### 3.1 核心思想

```
业务层：station.pickDie() → "PickAxis".moveTo(120.5)
                                    ↓ 查注册表
注册表：HardwareRegistry.find("PickAxis") → HardwareHandle
                                    ↓ 透明转发
驱动层：LeadshineDriver.moveAbs(0, 120.5)  或  ImcDriver.moveAbs(2, 120.5)
```

**业务层永远只认 `"PickAxis"` 这个逻辑名称，不关心底层是哪个品牌的卡。**

### 3.2 三层架构

```
┌──────────────────────────────────────────────────────────┐
│              业务层 (Station / Process / Flow)            │
│                                                          │
│   通过逻辑名称访问硬件：                                     │
│   hw("PickAxis").moveTo(120.5)                           │
│   hw("PickVacuum").set(true)                             │
│   hw("BondForce").read()                                 │
├──────────────────────────────────────────────────────────┤
│           硬件注册表 (HardwareRegistry)                    │
│                                                          │
│   ┌──────────────────────────────────────────────────┐   │
│   │  逻辑名称        │ 类型     │ 句柄(驱动实例)       │   │
│   ├──────────────────┼──────────┼────────────────────┤   │
│   │ "PickAxis"       │ Axis     │ Leadshine.Axis[0]  │   │
│   │ "BondAxis"       │ Axis     │ Leadshine.Axis[1]  │   │
│   │ "PickVacuum"     │ DIO_Out  │ Leadshine.DO[0.0]  │   │
│   │ "PickSensor"     │ DIO_In   │ Leadshine.DI[0.3]  │   │
│   │ "BondForce"      │ Analog   │ IMC.AI[2]          │   │
│   │ "Camera1"        │ Vision   │ Basler.Camera[0]   │   │
│   └──────────────────────────────────────────────────┘   │
│                                                          │
│   配置文件：hardware-config.json                          │
├──────────────────────────────────────────────────────────┤
│              驱动层 (Hardware Drivers)                    │
│                                                          │
│   ┌────────────┐ ┌────────────┐ ┌────────────┐          │
│   │ 雷赛脉冲卡  │ │ 汇川IMC    │ │ 仿真引擎    │  ...     │
│   │ LTDMC.dll  │ │ IMC.lib    │ │ (纯软件)    │          │
│   └────────────┘ └────────────┘ └────────────┘          │
│                                                          │
│   每个驱动实现 IHardwareDriver 接口                       │
└──────────────────────────────────────────────────────────┘
```

### 3.3 倍福对照

| 倍福 TwinCAT | Aeterna V5 | 说明 |
|-------------|-----------|------|
| ESI 设备描述文件 | hardware-config.json | 描述设备类型、资源数量、IO布局 |
| PDO Process Data | HardwareRegistry 注册表 | 统一的数据交换表 |
| Symbol（`MAIN.Axis1`）| 逻辑名（`"PickAxis"`） | 业务层操作的名称 |
| TwinCAT System Manager | HardwareRegistry.initialize() | 启动时加载配置+创建驱动 |
| EtherCAT/Profinet/CANopen | 雷赛/汇川/仿真/未来品牌 | 传输层/驱动层 |
| Box（物理设备）| Driver 实例 | 一个物理设备的驱动对象 |

---

## 四、数据模型设计

### 4.1 硬件条目（HardwareEntry）

类比倍福的 Box + Symbol：

```
HardwareEntry = 逻辑名称 + 类型 + 设备定位 + 参数

示例：
{
  "name": "PickAxis",          // 业务层用的逻辑名
  "type": "axis",              // 资源类型：axis/dio_in/dio_out/analog/vision
  "driver": "leadshine_pulse", // 驱动名
  "deviceIndex": 0,            // 卡号
  "channel": 0,                // 轴号/IO端口号
  "params": {                  // 硬件相关参数
    "pulseEquiv": 0.001,
    "speed": 100,
    "homeSpeed": 10,
    "limitPositive": 200,
    "limitNegative": -5
  }
}
```

### 4.2 资源类型分类

| 类型 | 说明 | 操作接口 | 倍福对应 |
|------|------|---------|---------|
| `axis` | 伺服轴 | moveTo/home/servoOn/isInPosition/getPosition | MC_Axis |
| `dio_in` | 数字输入 | read() → bool | Digital Input |
| `dio_out` | 数字输出 | set(true/false)/read() | Digital Output |
| `analog_in` | 模拟输入 | read() → double | Analog Input |
| `analog_out` | 模拟输出 | write(value) | Analog Output |
| `vision` | 视觉 | trigger()/getResult() | Camera |
| `serial` | 串口设备 | send()/receive() | Serial |
| `tcp` | TCP设备 | send()/receive() | TCP Endpoint |

### 4.3 硬件配置文件（hardware-config.json）

类比倍福的 TwinCAT 项目配置：

```json
{
  "drivers": [
    {
      "name": "leadshine_pulse",
      "type": "LeadshinePulseDriver",
      "dll": "LTDMC.dll",
      "cardCount": 1,
      "axesPerCard": 4,
      "dioPerCard": 16
    },
    {
      "name": "imc",
      "type": "ImcDriver",
      "dll": "IMC_Library.dll",
      "cardCount": 1,
      "axesPerCard": 8,
      "dioPerCard": 32
    },
    {
      "name": "simulation",
      "type": "SimulationDriver",
      "axesPerCard": 8,
      "dioPerCard": 32
    }
  ],

  "hardware": [
    {"name": "PickAxis",    "type": "axis",      "driver": "leadshine_pulse", "deviceIndex": 0, "channel": 0, "params": {"pulseEquiv": 0.001, "speed": 100}},
    {"name": "BondAxis",    "type": "axis",      "driver": "leadshine_pulse", "deviceIndex": 0, "channel": 1, "params": {"pulseEquiv": 0.001, "speed": 80}},
    {"name": "CameraAxis",  "type": "axis",      "driver": "imc",             "deviceIndex": 0, "channel": 0, "params": {"pulseEquiv": 0.0005}},
    {"name": "PickVacuum",  "type": "dio_out",   "driver": "leadshine_pulse", "deviceIndex": 0, "channel": 0},
    {"name": "BondVacuum",  "type": "dio_out",   "driver": "leadshine_pulse", "deviceIndex": 0, "channel": 1},
    {"name": "PickSensor",  "type": "dio_in",    "driver": "leadshine_pulse", "deviceIndex": 0, "channel": 3},
    {"name": "BondForce",   "type": "analog_in", "driver": "imc",             "deviceIndex": 0, "channel": 2},
    {"name": "Camera1",     "type": "vision",    "driver": "basler",          "deviceIndex": 0, "channel": 0}
  ],

  "connections": [
    {"from": "PickAxis.inPosition", "to": "PickSensor"},
    {"description": "取料到位后检查传感器"}
  ]
}
```

**关键点**：换硬件 = 修改此 JSON 文件，零代码修改。

---

## 五、驱动接口设计

### 5.1 统一驱动接口（IHardwareDriver）

类比倍福的 AdsProtocol/现场总线接口：

```
IHardwareDriver（所有驱动必须实现）
│
├── 生命周期：open(config) / close() / isConnected()
├── 资源查询：axisCount() / dioInCount() / dioOutCount() / analogCount()
│
├── 轴操作：
│   ├── axisMoveTo(deviceIndex, channel, position, speed)
│   ├── axisMoveRel(deviceIndex, channel, distance, speed)
│   ├── axisHome(deviceIndex, channel)
│   ├── axisServoOn(deviceIndex, channel, on)
│   ├── axisGetPosition(deviceIndex, channel) → double
│   ├── axisIsInPosition(deviceIndex, channel) → bool
│   ├── axisIsMoving(deviceIndex, channel) → bool
│   └── axisGetState(deviceIndex, channel) → AxisStateInfo
│
├── 数字IO：
│   ├── dioReadInput(deviceIndex, channel) → bool
│   ├── dioReadOutput(deviceIndex, channel) → bool
│   └── dioWriteOutput(deviceIndex, channel, value)
│
├── 模拟量：
│   ├── analogRead(deviceIndex, channel) → double
│   └── analogWrite(deviceIndex, channel, value)
│
└── 周期交换（可选）：
    └── exchangeCycle()  ← 一次性读写所有数据（EtherCAT风格）
```

### 5.2 现有 DLL 到驱动的映射

| 现有 DLL | 现有插件 | V5 驱动名 | 适配说明 |
|---------|---------|----------|---------|
| LTDMC.dll (dmc_ 函数) | LeadshinePulsePlugin | `LeadshinePulseDriver` | 封装 dmc_pmove/dmc_get_position 等 |
| LTDMC.dll (nmc_ 函数) | LeadshineEthercatPlugin | `LeadshineEcatDriver` | 封装 nmc_set_axis_enable 等 |
| IMC_Library.dll | InovanceEthercatPlugin | `ImcDriver` | 封装 IMC_StartPtpMove 等 |
| 无 | SimulationEngine | `SimulationDriver` | 纯软件仿真 |
| 未来：Basler SDK | 无 | `BaslerCameraDriver` | 封装 Pylon SDK |
| 未来：Copley SDK | 无 | `CopleyDriver` | 封装 CML 库 |
| 未来：Modbus TCP | 无 | `ModbusTcpDriver` | 封装 QModbusClient |

### 5.3 驱动适配策略

**原则：不修改厂商 SDK，只做封装**

```
厂商 SDK（如 LTDMC.dll）
    ↓ 原始 API 调用
驱动适配器（如 LeadshinePulseDriver）
    ↓ 实现 IHardwareDriver 接口
HardwareRegistry 注册表
    ↓ 逻辑名称映射
业务层
```

每个驱动适配器做三件事：
1. **open(config)**：打开设备（dmc_board_init / IMC_OpenCard / 创建仿真对象）
2. **资源操作**：将统一接口翻译为厂商 API（axisMoveTo → dmc_pmove）
3. **close()**：关闭设备（dmc_board_uninit / IMC_CloseCard）

---

## 六、HardwareRegistry 详细设计

### 6.1 注册表数据结构

```
HardwareRegistry
│
├── m_drivers: QMap<驱动名, IHardwareDriver*>
│   ├── "leadshine_pulse" → LeadshinePulseDriver*
│   ├── "imc" → ImcDriver*
│   └── "simulation" → SimulationDriver*
│
├── m_entries: QMap<逻辑名, HardwareEntry>
│   ├── "PickAxis" → {type:axis, driver:"leadshine_pulse", device:0, channel:0}
│   ├── "PickVacuum" → {type:dio_out, driver:"leadshine_pulse", device:0, channel:0}
│   └── ...
│
└── m_handles: QMap<逻辑名, HardwareHandle>
    ├── "PickAxis" → AxisHandle(指向 driver + device + channel)
    └── ...
```

### 6.2 add() 方法设计

类比倍福的"I/O→Add New Item"操作：

```
添加硬件的两种方式：

方式一：从配置文件批量添加（推荐）
  HardwareRegistry::loadFromFile("hardware-config.json")
    → 解析 JSON
    → 对每个 driver：创建驱动实例 + open()
    → 对每个 hardware：add(entry)
    → 生成 Handle 缓存

方式二：运行时代码动态添加
  HardwareRegistry::addDriver("leadshine_pulse", new LeadshinePulseDriver())
  HardwareRegistry::addHardware("PickAxis", {axis, "leadshine_pulse", 0, 0})
```

### 6.3 Handle（硬件句柄）设计

业务层获取的硬件句柄，包含类型安全的操作接口：

```
HardwareHandle（变体类型，根据 type 返回不同的 Handle）

├── AxisHandle
│   ├── moveTo(double pos, double speed)
│   ├── moveRel(double dist, double speed)
│   ├── home()
│   ├── servoOn(bool on)
│   ├── double position()
│   ├── bool isInPosition()
│   └── bool isMoving()
│
├── DigitalInHandle
│   └── bool read()
│
├── DigitalOutHandle
│   ├── void set(bool value)
│   └── bool read()
│
├── AnalogHandle
│   ├── double read()
│   └── void write(double value)
│
└── VisionHandle
    ├── void trigger()
    └── VisionResult result()
```

### 6.4 业务层使用方式

```
// 获取句柄
auto pickAxis = HardwareRegistry::axis("PickAxis");
auto vacuum = HardwareRegistry::digitalOut("PickVacuum");
auto sensor = HardwareRegistry::digitalIn("PickSensor");

// 操作硬件（完全不知道底层是什么品牌）
pickAxis.moveTo(120.5, 100);
vacuum.set(true);
if (sensor.read()) {
    // 传感器到位
}

// 换硬件？改 JSON 即可：
// "PickAxis" 的 driver 从 "leadshine_pulse" 改为 "imc"
// 业务代码完全不变
```

---

## 七、配置驱动的自动加载流程

### 7.1 启动加载序列

```
main.cpp 启动
│
├── 1. 创建 HardwareRegistry 实例
│
├── 2. registry.loadFromFile("config/hardware-config.json")
│   │
│   ├── 2a. 解析 "drivers" 数组
│   │   ├── "leadshine_pulse" → 动态加载 LTDMC.dll
│   │   │   → new LeadshinePulseDriver() → driver.open(config)
│   │   │   → m_drivers["leadshine_pulse"] = driver
│   │   │
│   │   ├── "imc" → 动态加载 IMC_Library.dll
│   │   │   → new ImcDriver() → driver.open(config)
│   │   │   → m_drivers["imc"] = driver
│   │   │
│   │   └── "simulation" → new SimulationDriver() → driver.open(config)
│   │       → m_drivers["simulation"] = driver
│   │
│   ├── 2b. 解析 "hardware" 数组
│   │   ├── "PickAxis" → m_entries["PickAxis"] = {axis, leadshine_pulse, 0, 0}
│   │   ├── "BondAxis" → m_entries["BondAxis"] = {axis, leadshine_pulse, 0, 1}
│   │   ├── "PickVacuum" → m_entries["PickVacuum"] = {dio_out, leadshine_pulse, 0, 0}
│   │   └── ...
│   │
│   └── 2c. 生成 Handle 缓存
│       ├── m_handles["PickAxis"] = AxisHandle(driver, 0, 0)
│       ├── m_handles["PickVacuum"] = DigitalOutHandle(driver, 0, 0)
│       └── ...
│
├── 3. 注册到 ServiceBus
│   ServiceBus::registerService("HardwareRegistry", &registry)
│
├── 4. 其他服务正常初始化（ServiceBus / TagEngine / ...）
│
└── 5. 业务层通过 ServiceBus 获取 HardwareRegistry
    auto& hw = ServiceBus::getService<HardwareRegistry>("HardwareRegistry");
    hw.axis("PickAxis").moveTo(120.5);
```

### 7.2 配置验证

加载配置时的检查：

| 检查项 | 说明 |
|--------|------|
| 驱动 DLL 是否存在 | `QFile::exists(dllPath)` |
| 驱动 open() 是否成功 | 返回值检查 + 日志 |
| deviceIndex 是否有效 | 不超过 cardCount |
| channel 是否有效 | 不超过 axesPerCard/dioPerCard |
| 逻辑名是否重复 | 同名报错 |
| 引用的 driver 是否已注册 | 查 m_drivers |

---

## 八、与现有系统的整合路径

### 8.1 现有 DLL 适配步骤

以雷赛脉冲卡为例（LTDMC.dll）：

```
步骤1：创建 LeadshinePulseDriver 类
  - 继承 IHardwareDriver
  - open() 中调用 dmc_board_init() / LTDMC.dll 加载
  - axisMoveTo() 中调用 dmc_pmove()
  - axisGetPosition() 中调用 dmc_get_position()
  - dioWriteOutput() 中调用 dmc_write_outbit()
  - close() 中调用 dmc_board_uninit()

步骤2：编写 hardware-config.json 条目
  {
    "name": "leadshine_pulse",
    "type": "LeadshinePulseDriver",
    "dll": "LTDMC.dll",
    "cardCount": 1,
    "axesPerCard": 4
  }

步骤3：在 HardwareRegistry 中注册
  registry.addDriver("leadshine_pulse", new LeadshinePulseDriver())

步骤4：在 hardware-config.json 中映射逻辑名
  {"name": "PickAxis", "type": "axis", "driver": "leadshine_pulse", "channel": 0}

步骤5：业务层使用
  hw.axis("PickAxis").moveTo(120.5);
```

### 8.2 三个品牌的适配计划

| 品牌 | 适配文件 | 厂商API | 工作量 |
|------|---------|--------|--------|
| 雷赛脉冲 | LeadshinePulseDriver | dmc_pmove, dmc_get_position, dmc_write_outbit | 包装 ~15 个函数 |
| 雷赛EtherCAT | LeadshineEcatDriver | nmc_set_axis_enable, nmc_move_abs | 包装 ~20 个函数 |
| 汇川IMC | ImcDriver | IMC_StartPtpMove, IMC_GetAxisPos | 包装 ~18 个函数 |
| 仿真 | SimulationDriver | 无外部依赖 | QTimer 驱动物理模型 |

**每个驱动只需包装厂商 SDK 的函数，不需要改业务代码。**

---

## 九、开发阶段规划

### Phase 1：驱动接口与注册表骨架（核心）

| 步骤 | 任务 | 产出 |
|------|------|------|
| 1.1 | 定义 IHardwareDriver 接口 | 接口头文件 |
| 1.2 | 定义 HardwareEntry / HardwareHandle 数据结构 | 类型定义 |
| 1.3 | 实现 HardwareRegistry（addDriver/addHardware/loadFromFile/查询） | 注册表类 |
| 1.4 | 实现 JSON 配置文件解析 | 配置加载器 |
| 1.5 | 实现 SimulationDriver | 仿真驱动 |

**验收**：通过 JSON 配置创建仿真轴，执行移动并验证位置变化。

### Phase 2：AxisHandle 完整功能

| 步骤 | 任务 | 产出 |
|------|------|------|
| 2.1 | AxisHandle: moveTo/moveRel/home | 移动指令 |
| 2.2 | AxisHandle: servoOn/servoOff | 伺服控制 |
| 2.3 | AxisHandle: position/isInPosition/isMoving | 状态查询 |
| 2.4 | AxisHandle: 错误码/报警清除 | 错误处理 |
| 2.5 | 扫描周期驱动的状态刷新 | 周期性更新 |

**验收**：仿真轴完整运动循环（使能→回零→绝对移动→相对移动→到位检测→伺服关闭）。

### Phase 3：DigitalIO + Analog Handle

| 步骤 | 任务 | 产出 |
|------|------|------|
| 3.1 | DigitalInHandle / DigitalOutHandle | IO 句柄 |
| 3.2 | AnalogHandle（读写） | 模拟量句柄 |
| 3.3 | 仿真驱动的 IO/模拟量支持 | 仿真扩展 |
| 3.4 | 配置文件中混合轴+IO+模拟量 | 综合验证 |

**验收**：一个 JSON 配置中包含轴+IO+模拟量，全部可通过句柄操作。

### Phase 4：真实驱动适配

| 步骤 | 任务 | 产出 |
|------|------|------|
| 4.1 | LeadshinePulseDriver（封装 LTDMC.dll dmc_ 函数） | 雷赛脉冲驱动 |
| 4.2 | LeadshineEcatDriver（封装 LTDMC.dll nmc_ 函数） | 雷赛EtherCAT驱动 |
| 4.3 | ImcDriver（封装 IMC_Library.dll） | 汇川驱动 |
| 4.4 | DLL 运行时动态加载（QLibrary） | 动态加载机制 |
| 4.5 | DLL 缺失时自动降级为仿真 | 优雅降级 |

**验收**：真实硬件（如存在）可移动，DLL 缺失时降级仿真且日志提示。

### Phase 5：与上层集成

| 步骤 | 任务 | 产出 |
|------|------|------|
| 5.1 | MotionBridge 改为通过 HardwareRegistry 获取 AxisHandle | 桥接适配 |
| 5.2 | StationBase 通过 HardwareRegistry 获取所有硬件句柄 | 工站集成 |
| 5.3 | FlowExecutor 的运动节点改为调用 AxisHandle | 流程集成 |
| 5.4 | main.cpp 启动流程整合 | 启动序列 |
| 5.5 | ServiceBus 注册 HardwareRegistry | 服务注册 |

**验收**：完整启动流程，固晶工站通过注册表操作仿真硬件完成工艺循环。

### Phase 6：硬件热切换

| 步骤 | 任务 | 产出 |
|------|------|------|
| 6.1 | registry.reload(newConfig) 方法 | 配置热加载 |
| 6.2 | 驱动 close()/open() 在线切换 | 热切换 |
| 6.3 | Handle 自动更新指向新驱动 | 透明切换 |
| 6.4 | UI 显示当前硬件配置 | 配置可视化 |

**验收**：运行时修改 hardware-config.json，调用 reload 后业务层无感知切换驱动。

### Phase 7：UI 配置工具

| 步骤 | 任务 | 产出 |
|------|------|------|
| 7.1 | 硬件配置编辑器（类似倍福 System Manager） | UI 工具 |
| 7.2 | 树形显示：驱动 → 设备 → 资源 | 可视化 |
| 7.3 | 添加/删除/编辑硬件条目 | CRUD |
| 7.4 | 配置导入/导出 JSON | 文件操作 |

**验收**：UI 中添加一个新轴，保存配置后重启生效。

---

## 十、配置文件完整示例

### 10.1 纯仿真配置

```json
{
  "drivers": [
    {
      "name": "simulation",
      "type": "SimulationDriver",
      "axisCount": 8,
      "dioInCount": 32,
      "dioOutCount": 32,
      "analogCount": 8
    }
  ],
  "hardware": [
    {"name": "PickAxis",   "type": "axis",    "driver": "simulation", "deviceIndex": 0, "channel": 0},
    {"name": "BondAxis",   "type": "axis",    "driver": "simulation", "deviceIndex": 0, "channel": 1},
    {"name": "PickVacuum", "type": "dio_out", "driver": "simulation", "deviceIndex": 0, "channel": 0},
    {"name": "BondVacuum", "type": "dio_out", "driver": "simulation", "deviceIndex": 0, "channel": 1},
    {"name": "PickSensor", "type": "dio_in",  "driver": "simulation", "deviceIndex": 0, "channel": 0}
  ]
}
```

### 10.2 雷赛+汇川混合配置

```json
{
  "drivers": [
    {
      "name": "leadshine",
      "type": "LeadshinePulseDriver",
      "dll": "LTDMC.dll",
      "cardCount": 1,
      "axesPerCard": 4,
      "dioPerCard": 16
    },
    {
      "name": "imc",
      "type": "ImcDriver",
      "dll": "IMC_Library.dll",
      "cardCount": 1,
      "axesPerCard": 8,
      "dioPerCard": 32
    }
  ],
  "hardware": [
    {"name": "PickAxis",   "type": "axis",    "driver": "leadshine", "deviceIndex": 0, "channel": 0, "params": {"pulseEquiv": 0.001}},
    {"name": "BondAxis",   "type": "axis",    "driver": "leadshine", "deviceIndex": 0, "channel": 1, "params": {"pulseEquiv": 0.001}},
    {"name": "CameraAxis", "type": "axis",    "driver": "imc",       "deviceIndex": 0, "channel": 0, "params": {"pulseEquiv": 0.0005}},
    {"name": "PickVacuum", "type": "dio_out", "driver": "leadshine", "deviceIndex": 0, "channel": 0},
    {"name": "PickSensor", "type": "dio_in",  "driver": "imc",       "deviceIndex": 0, "channel": 16}
  ]
}
```

### 10.3 全仿真降级配置（DLL 缺失时自动切换）

```json
{
  "drivers": [
    {
      "name": "leadshine",
      "type": "LeadshinePulseDriver",
      "dll": "LTDMC.dll",
      "fallback": "simulation",
      "cardCount": 1,
      "axesPerCard": 4
    }
  ],
  "hardware": [
    {"name": "PickAxis", "type": "axis", "driver": "leadshine", "deviceIndex": 0, "channel": 0}
  ]
}
```

当 LTDMC.dll 不存在时，`"leadshine"` 自动降级为仿真驱动，日志输出降级信息。

---

## 十一、对比总结

| 维度 | 当前 V4/260510 | V5 硬件注册表 | 倍福 TwinCAT |
|------|---------------|-------------|-------------|
| **换硬件** | 改代码+重新编译 | 改 JSON 配置 | 改 System Manager 配置 |
| **添加新品牌** | 写完整插件（18+方法） | 写驱动适配器（包装厂商SDK） | 安装 ESI 文件 |
| **业务层耦合** | 直接调用 IAxis/IMotionEngine | 只认逻辑名 | 只操作 Symbol |
| **配置方式** | C++ 代码/部分 JSON | JSON 配置文件 | XML 工程文件 |
| **多卡混用** | 不支持 | 天然支持 | 天然支持 |
| **降级策略** | 无 | DLL缺失→自动仿真 | 无（硬实时要求） |
| **热切换** | 需要手动调用 | reload(config) | TwinCAT Reload |

---

## 十二、文件清单

```
V5/
├── hal/
│   ├── registry/                        # 硬件注册表（核心）
│   │   ├── IHardwareDriver.h            # 统一驱动接口
│   │   ├── HardwareEntry.h              # 硬件条目数据结构
│   │   ├── HardwareHandle.h             # 硬件句柄（AxisHandle等）
│   │   ├── HardwareRegistry.h           # 注册表（add/load/find）
│   │   └── HardwareConfigLoader.h       # JSON 配置加载器
│   │
│   └── drivers/                         # 具体驱动实现
│       ├── SimulationDriver.h           # 仿真驱动（内置）
│       ├── LeadshinePulseDriver.h       # 雷赛脉冲（封装 LTDMC.dll）
│       ├── LeadshineEcatDriver.h        # 雷赛 EtherCAT（封装 LTDMC.dll）
│       └── ImcDriver.h                  # 汇川 IMC（封装 IMC_Library.dll）
│
├── config/
│   ├── hardware-config.json             # 硬件配置文件（默认仿真）
│   ├── hardware-leadshine.json          # 雷赛配置示例
│   └── hardware-imc.json                # 汇川配置示例
│
└── doc/
    └── architecture/
        └── hardware-registry-design.md  # 本文档
```
