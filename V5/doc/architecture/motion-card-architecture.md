# Aeterna V5 — 控制卡架构对标设计

> 以**运动控制卡 PC-based** 为核心，借鉴国内外优秀控制卡厂商的软件架构思路。
> 兼容当前雷赛/汇川控制卡 DLL，为未来扩展 EtherCAT/IO模块/机器视觉等设备预留空间。

---

## 第一章：现状分析

### 1.1 当前项目的控制卡资产

| 控制卡 | 厂商 | DLL | API风格 | 当前状态 |
|--------|------|-----|---------|---------|
| **雷赛脉冲卡** | Leadshine | LTDMC.dll | C API: dmc_pmove / dmc_get_position | 260510目录有完整实现 |
| **汇川IMC卡** | Inovance | IMC_Library_x64.dll | C API: IMC_StartPtpMove / IMC_GetAxPrfPos | 260510目录有完整实现 |
| **雷赛EtherCAT** | Leadshine | LTDMC.dll | 同上（dmc系列扩展） | 部分实现 |
| **仿真** | - | 无DLL | QTimer驱动 | V4完整实现 |

### 1.2 两代HAL架构对比

| 维度 | 260510版(生产) | V4版(重构) | V5目标 |
|------|---------------|-----------|--------|
| 接口 | IMotionEngine(Qt Plugin) | ICardManager(虚函数) | **统一驱动注册表** |
| 加载 | 独立DLL热加载 | 静态编译 | **JSON配置+动态加载** |
| 配置 | project.json hardwareMap | 命令行 --hal参数 | **hardware-config.json** |
| 降级 | LTDMCPulse有仿真降级 | 全仿真 | **统一仿真降级** |

### 1.3 厂商DLL的API特征分析

```
雷赛 LTDMC API 特征：
  - 优点：简单直接、文档全、函数名统一（dmc_前缀）
  - 缺点：同步调用（阻塞）、无批量读取、每轴每操作一次DLL调用
  - 典型调用：dmc_pmove(card, axis, dist, posi_mode) → 立即启动运动
  - 状态查询：dmc_get_position(card, axis) → 返回double

汇川 IMC API 特征：
  - 优点：支持EtherCAT总线扫描、运动参数更丰富（jerk/S曲线）
  - 缺点：同样是同步调用、函数签名复杂
  - 典型调用：IMC_StartPtpMove(card, axis, target, absolute)
  - 状态查询：IMC_GetAxPrfPos(card, axis) + IMC_GetAxSts(card, axis, &status)

共同特征（V5必须处理的）：
  1. 都是 C API（非 C++）
  2. 都以 (cardNo, axisNo) 为寻址基准
  3. 都是同步调用（调用立即返回，运动异步执行）
  4. 都需要手动轮询到位状态
  5. 都没有"批量读取所有轴状态"的API
```

---

## 第二章：国内外控制卡厂商软件架构分析

### 2.1 倍福 TwinCAT（EtherCATPC-based，行业标杆）

```
倍福的核心设计思想：

1. Process Data Image（过程数据镜像）
   所有设备的状态在固定内存区域，每个周期由EtherCAT主站刷新一次
   PLC 程序直接读内存，不需要调用任何函数
   
   → V5借鉴：IOMap 就是我们的过程数据镜像

2. ESI设备描述文件
   每个EtherCAT设备有一个XML描述文件
   描述：设备类型、PDO（过程数据对象）布局、支持的命令
   
   → V5借鉴：hardware-config.json 就是我们的设备描述文件

3. ADS协议（异步数据交换）
   应用程序通过 ADS 协议读写变量
   变量通过"符号名"寻址，不关心底层硬件
   
   → V5借鉴：DeviceList 用"逻辑名"寻址设备
```

### 2.2 雷赛/汇川控制卡（国内主流）

```
雷赛 DMC 编程模型：

  1. 初始化：dmc_board_init() → 返回卡数和轴数
  2. 配置轴：dmc_set_profile(axis, start_speed, run_speed, stop_speed, accel, decel)
  3. 运动：dmc_pmove(card, axis, dist, mode)
  4. 检查：dmc_check_done(card, axis) → 返回 0/1
  5. 位置：dmc_get_position(card, axis) → 返回脉冲数
  6. 回零：dmc_home_move(card, axis, mode, speed)

  问题：
  - 每次 dmc_get_position 都是一次 DLL 调用
  - 8轴 × 2次调用(位置+状态) = 每周期16次DLL调用
  - DLL调用开销 ~1-5μs/次，16次 ≈ 16-80μs

汇川 IMC 编程模型：

  1. 初始化：IMC_GetCardsNum() + IMC_OpenCard() + IMC_ScanCardEcat()
  2. 配置轴：IMC_SetAxMaxMtPara(card, axis, &mtPara)
  3. 运动：IMC_StartPtpMove(card, axis, target, absolute)
  4. 检查：IMC_GetAxSts(card, axis, &status)
  5. 位置：IMC_GetAxPrfPos(card, axis, &pos)
  6. 回零：IMC_StartHoming(card, axis, &homingPara)

  与雷赛类似，但多了 EtherCAT 总线管理。
```

### 2.3 固高 GTS（国内高端运动控制卡）

```
固高 GTS 编程模型（值得借鉴的点）：

  1. 批量读取（关键优势！）
     GT_GetAxisStatus() 可以一次读取所有轴状态
     GT_GetEncPos() 可以一次读取多个编码器位置
     
     → 这正是 V5 IOMap exchange() 的设计理念！

  2. 运动模式丰富
     PT（Position-Time）：指定时间内到达指定位置
     PT-VT 连续轨迹：多段轨迹平滑过渡
     电子齿轮：两轴按比例同步
     电子凸轮：非线性同步关系
     
     → V5 需要在 ServoAxis 中支持多种运动模式

  3. FIFO 缓冲
     多段运动指令可以排队放入 FIFO
     硬件自动连续执行，减少 PC 介入次数
     
     → V5 可以预计算运动队列，批量下发给控制卡
```

### 2.4 正运动 ZMC（国内新兴，值得学习）

```
正运动 ZMAC 编程模型（值得借鉴的点）：

  1. BASIC 脚本内置
     控制卡内置 BASIC 解释器
     复杂运动逻辑可下载到卡上执行
     PC 只需发送触发命令
     
     → V5 FlowExecutor 的节点可以直接映射到控制卡命令队列

  2. 多轴插补坐标系
     支持建立多个坐标系
     每个坐标系内的轴联动插补
     BASE 指令选择当前坐标系
     
     → V5 的 CoorSys 概念

  3. 触发器（硬件触发）
     运动到位自动触发 IO 输出
     不需要 PC 检查到位再输出（减少延迟）
     
     → V5 可在 IOMap 中支持"触发器表"
```

### 2.5 ACS Galil（国际高端半导体设备常用）

```
ACS (现属 Beckhoff) 编程模型（值得借鉴的点）：

  1. SP+SP 软件包（运动程序 + PLC 程序）
     SP-PLUS 程序运行在卡上
     PC 只做监控和参数下发
     
     → V5 的 FlowExecutor 可以编译为"卡端程序"

  2. PEG (Position Error Gear) 跟随误差前馈
     实时补偿机械误差
     高精度应用必需
     
     → V5 ServoAxis 可预留前馈参数接口

  3. 多级运动队列
     Motion Buffer 管理运动指令流
     支持条件等待、IO触发、中断
     
     → V5 可支持运动指令预队列
```

### 2.6 Aerotech（美国超精密运动控制）

```
Aerotech 编程模型（值得借鉴的点）：

  1. AeroBasic + .NET API
     高级语言集成，不暴露底层 C API
     所有运动函数都有 C# / C++ 包装
     
     → V5 的 ServoAxis 就是这种 C++ 包装

  2. Position Synchronized Output (PSO)
     位置同步输出：等间距触发 IO/激光
     硬件级别精度（纳秒级）
     
     → V5 可预留 PSO 接口

  3. Controller+Drive 一体化
     不需要脉冲方向线缆
     网络直接驱动伺服
     
     → 未来 EtherCAT 接入时天然支持
```

---

## 第三章：V5 控制卡驱动架构设计

### 3.1 设计目标

```
目标 1：现有雷赛/汇川 DLL 零修改接入
目标 2：换控制卡品牌 = 改 JSON 配置，零代码修改
目标 3：未来扩展 EtherCAT/IO模块/相机 = 新增驱动，不改框架
目标 4：性能不因抽象层而下降（IOMap批量交换）
目标 5：仿真降级自动（无DLL→仿真，无卡→仿真）
```

### 3.2 三层驱动架构

```
┌──────────────────────────────────────────────────────────────────┐
│                    业务层 (Station / Function)                    │
│                                                                  │
│  不关心硬件品牌，只操作抽象设备                                    │
│  axis.moveTo(120.5)    cylinder.extend()    sensor.isOn()       │
└──────────────────────────┬───────────────────────────────────────┘
                           │
┌──────────────────────────┴───────────────────────────────────────┐
│                  L6 抽象设备层 (Device Layer)                      │
│                                                                  │
│  ServoAxis    → 读写 IOMap.axisData[id]                          │
│  Cylinder     → 读写 IOMap.dioData                               │
│  Vacuum       → 读写 IOMap.dioData                               │
│  (详见 iomap-device-design.md)                                   │
└──────────────────────────┬───────────────────────────────────────┘
                           │
┌──────────────────────────┴───────────────────────────────────────┐
│                L5 数据交换层 (IOMap + TagEngine)                   │
│                                                                  │
│  IOMap（固定内存布局，每周期批量交换）                               │
│  ┌─────────────────────────────────────────────────────────┐    │
│  │ Input:  axisActualPos[32] / axisStatus[32] / di[4] / ai[8] │ │
│  │ Output: axisTargetPos[32] / axisCtrlWord[32] / do[4]/ao[8] │ │
│  └─────────────────────────────────────────────────────────┘    │
└──────────────────────────┬───────────────────────────────────────┘
                           │  每周期1次 exchange()
┌──────────────────────────┴───────────────────────────────────────┐
│                  L4 硬件驱动层 (Driver Layer)                      │
│                                                                  │
│  IHardwareDriver（统一接口）                                       │
│    ┌──────────────────────────────────────────────────────┐     │
│    │ exchangeInput(IOMap*)   — 读所有硬件状态→写IOMap.Input   │     │
│    │ exchangeOutput(IOMap*)  — 读IOMap.Output→写所有硬件      │     │
│    │ initialize(config)      — 初始化硬件                      │     │
│    │ shutdown()              — 关闭硬件                        │     │
│    └──────────────────────────────────────────────────────┘     │
│                                                                  │
│  具体驱动实现（每个厂商一个）：                                      │
│  ┌─────────────┐ ┌─────────────┐ ┌──────────┐ ┌──────────────┐ │
│  │LeadshinePul │ │ ImcDriver   │ │Simulation│ │ FutureDriver │ │
│  │Driver       │ │             │ │Driver    │ │ (EtherCAT等) │ │
│  │             │ │             │ │          │ │              │ │
│  │LTDMC.dll    │ │IMC_Lib.dll  │ │QTimer    │ │ 待定         │ │
│  └─────────────┘ └─────────────┘ └──────────┘ └──────────────┘ │
│                                                                  │
│  DeviceList（驱动注册表，类倍福System Manager）                    │
│    - 加载 hardware-config.json                                   │
│    - 创建驱动实例，分配IOMap偏移                                   │
│    - 启动时校验DLL存在性和卡连接                                    │
│    - 多卡支持（同型号/不同型号混用）                                 │
└──────────────────────────────────────────────────────────────────┘
```

### 3.3 驱动接口设计

```cpp
/// 硬件驱动统一接口（所有控制卡/IO板/设备都实现此接口）
class IHardwareDriver {
public:
    virtual ~IHardwareDriver() = default;

    // === 生命周期 ===
    virtual bool initialize(const QVariantMap& config) = 0;
    virtual void shutdown() = 0;

    // === 核心交换（每扫描周期调用1次）===
    virtual void exchangeInput(IOMap* ioMap) = 0;
    virtual void exchangeOutput(IOMap* ioMap) = 0;

    // === 元信息 ===
    virtual QString driverName() const = 0;       // "leadshine_pulse"
    virtual QString driverVersion() const = 0;    // "1.0.0"
    virtual int axisCount() const = 0;             // 本驱动的轴数
    virtual int dioCount() const = 0;             // 本驱动的DIO数

    // === 健康检查 ===
    virtual bool isConnected() const = 0;         // 硬件是否在线
    virtual QString lastError() const = 0;        // 最近错误信息
};
```

### 3.4 驱动实现示例：LeadshinePulseDriver

```
exchangeInput 实现（每周期调用1次，批量读取）：

  void exchangeInput(IOMap* ioMap) {
      // 一次性读取所有轴状态（而非每轴一次DLL调用）
      for (int i = 0; i < m_axisCount; i++) {
          // 雷赛DLL调用
          ioMap->axisInput[i].actualPos = dmc_get_position_unit(m_cardNo, i);
          ioMap->axisInput[i].statusWord = dmc_get_axis_status(m_cardNo, i);
      }
      // 一次性读取所有DI
      for (int bank = 0; bank < m_dioBanks; bank++) {
          ioMap->dioInput[bank] = dmc_read_inport(m_cardNo, bank);
      }
  }

exchangeOutput 实现（每周期调用1次，批量写入）：

  void exchangeOutput(IOMap* ioMap) {
      // 处理待执行的运动命令（有变化才下发）
      for (int i = 0; i < m_axisCount; i++) {
          uint16_t cmd = ioMap->axisOutput[i].controlWord;
          if (cmd & CMD_MOVE_ABS_PENDING) {
              dmc_pmove_unit(m_cardNo, i, ioMap->axisOutput[i].targetPos, 1);
              ioMap->axisOutput[i].controlWord &= ~CMD_MOVE_ABS_PENDING;
          }
          if (cmd & CMD_HOME_PENDING) {
              dmc_home_move(m_cardNo, i, ...);
              ioMap->axisOutput[i].controlWord &= ~CMD_HOME_PENDING;
          }
          if (cmd & CMD_SERVO_ON) { dmc_set_axis_enable(m_cardNo, i, 1); }
          if (cmd & CMD_SERVO_OFF){ dmc_set_axis_enable(m_cardNo, i, 0); }
      }
      // 批量写DO
      for (int bank = 0; bank < m_dioBanks; bank++) {
          if (ioMap->dioOutputDirty[bank]) {
              dmc_write_outport(m_cardNo, bank, ioMap->dioOutput[bank]);
              ioMap->dioOutputDirty[bank] = false;
          }
      }
  }

关键优化：
  1. 批量调用DLL（每周期固定 N 次，不随操作数增长）
  2. 脏标记机制（只有输出变化时才写硬件）
  3. 命令队列（controlWord 的 pending bit）
```

### 3.5 DeviceList 多卡管理

```
支持多卡混合配置：

hardware-config.json:
{
  "drivers": [
    {
      "name": "LeadshineCard0",
      "driver": "leadshine_pulse",
      "config": { "cardNo": 0, "axisCount": 8, "dllPath": "dll64/LTDMC.dll" },
      "iomapOffset": {
        "axisStart": 0,       // IOMap[0..7]
        "dioStart": 0          // IOMap.di[0..1]
      }
    },
    {
      "Name": "ImcCard1",
      "driver": "imc",
      "config": { "cardNo": 0, "axisCount": 8, "dllPath": "dll64/IMC_Library_x64.dll" },
      "iomapOffset": {
        "axisStart": 8,       // IOMap[8..15]
        "dioStart": 2          // IOMap.di[2..5]
      }
    }
  ]
}

DeviceList 启动流程：
  1. 解析 JSON，创建各驱动实例
  2. 校验 DLL 存在性 → 缺失则替换为 SimulationDriver
  3. 各驱动 initialize() → 连接硬件
  4. 签记 IOMap 偏移，驱动只操作自己负责的区域
  5. exchangeInput/Output 时遍历所有驱动
```

---

## 第四章：厂商中立设计 — 未来扩展

### 4.1 未来设备类型扩展

```
当前（V5 Phase 1）：
  IHardwareDriver
    ├── LeadshinePulseDriver    (运动控制卡)
    ├── ImcDriver               (运动控制卡)
    └── SimulationDriver        (仿真)

未来扩展（V5 Phase 2+）：
  IHardwareDriver
    ├── LeadshineEcatDriver     (EtherCAT总线卡)
    ├── BeckhoffEcatDriver      (倍福EtherCAT)
    ├── AdlinkIoDriver          (凌华IO板)
    ├── ModbusTcpDriver         (Modbus TCP/RTU设备)
    ├── TcpEndpointDriver       (TCP网络设备)
    ├── SerialDeviceDriver      (串口设备)
    ├── MachineVisionDriver     (机器视觉相机)
    └── CustomDeviceDriver      (用户自定义)

扩展方式：
  1. 实现 IHardwareDriver 接口
  2. 注册到 driver-factory.json
  3. 在 hardware-config.json 中配置使用
  4. 框架零修改
```

### 4.2 设备描述文件体系（借鉴倍福 ESI）

```
每个驱动附带一个设备描述文件（driver descriptor）：

drivers/leadshine_pulse.json:
{
  "driverName": "leadshine_pulse",
  "version": "1.0.0",
  "vendor": "Leadshine",
  "models": ["DMC5480", "DMC5480B", "LT8000"],
  "capabilities": {
    "axisCount": "configurable",     // 2/4/8
    "dioCount": "configurable",
    "interpolation": true,
    "followingError": false,         // 脉冲卡无跟随误差
    "ethercat": false,
    "pso": false                     // 位置同步输出
  },
  "parameters": {
    "cardNo": { "type": "int", "default": 0 },
    "axisCount": { "type": "int", "default": 4 },
    "dllPath": { "type": "string", "default": "dll64/LTDMC.dll" }
  }
}

drivers/imc.json:
{
  "driverName": "imc",
  "version": "1.0.0",
  "vendor": "Inovance",
  "models": ["IMC60G-E", "IMC100"],
  "capabilities": {
    "axisCount": "up_to_64",
    "ethercat": true,
    "followingError": true,
    "jerk": true                   // 支持S曲线加加速度
  }
}
```

### 4.3 能力查询机制

```cpp
/// 能力查询 — 业务层可询问当前硬件是否支持某能力
class IHardwareDriver {
    // ... 上面的接口 ...

    // 能力查询（新增）
    virtual bool hasCapability(const QString& name) const = 0;
    // hasCapability("ethercat")    → 是否支持EtherCAT
    // hasCapability("pso")         → 是否支持位置同步输出
    // hasCapability("followingError") → 是否有跟随误差检测
    // hasCapability("jerk")        → 是否支持S曲线
};

// 业务层使用：
if (axis->driver()->hasCapability("followingError")) {
    double err = axis->followingError();
    if (err > threshold) alarmManager.trigger("FOLLOWING_ERROR", ...);
} else {
    // 脉冲卡没有跟随误差，跳过检测
}
```

---

## 第五章：性能优化策略

### 5.1 DLL 调用优化

```
问题：传统写法每次操作都调用DLL
  axis.moveTo(120);  → dmc_pmove(0, 0, 120, 1)    // DLL调用
  axis.position();   → dmc_get_position(0, 0)       // DLL调用
  axis.isMoving();   → dmc_check_done(0, 0)         // DLL调用
  
  200次/秒 × 3次调用 × 8轴 = 4800次DLL调用/秒
  每次 DLL 调用 ~1-5μs → 5-24ms/秒 → 0.5-2.4% CPU

V5优化：IOMap批量交换
  每周期 exchangeInput()  → 8轴 × 2 = 16次DLL调用（固定）
  每周期 exchangeOutput() → 0次（无变化时）~8次（有运动时）
  
  1000周期/秒 × ~24次调用 = 24000次DLL调用/秒
  但每次调用只是简单的内存读写，实际 ~0.5μs
  → 12ms/秒 → 1.2% CPU

进一步优化（借鉴固高批量API）：
  如果厂商支持批量读取API（如固高 GT_GetAllAxisStatus）：
  exchangeInput() → 1次DLL调用读取所有轴状态
  
  → 从16次降到1次，开销降到 ~0.5ms/秒
```

### 5.2 运动指令预队列（借鉴正运动/ACS）

```
对于高速连续运动（如200次/秒）：

传统模式（每次运动等PC下发）：
  周期1: PC发送 moveTo(100)  → 硬件开始运动
  周期2: PC检查 isArrived → false
  ...
  周期N: PC检查 isArrived → true → 发送 moveTo(101)
  问题：PC检查→决策→下发的延迟影响吞吐

预队列模式（一次下发多个运动点）：
  PC预先计算运动队列：[100, 101, 102, 103, ...]
  一次批量下发到控制卡FIFO
  硬件自动连续执行，PC不需要每次介入

V5 实现方案：
  class ServoAxis {
      // 普通模式
      void moveTo(double pos, double vel);

      // 预队列模式（高速场景）
      void submitMoveQueue(const QVector<MovePoint>& queue);
      bool isQueueComplete(int completedCount);
  };
```

### 5.3 硬件触发器（借鉴正运动/Aerotech）

```
运动到位自动触发IO（不需要PC检查到位）：

  传统：moveTo → waitForPosition → setDO → 总延迟 > 扫描周期
  触发器：moveTo + 绑定到位触发DO → 硬件自动触发 → 纳秒级延迟

V5 预留接口：
  class ServoAxis {
      void bindOutputOnArrive(int doBank, int doBit, bool value);
      // 到位时自动触发指定DO
  };

  hardware-config.json:
  {
    "triggers": [
      {
        "axis": 0,
        "condition": "inPosition",
        "action": "setDO",
        "target": { "bank": 0, "bit": 5 },
        "value": true
      }
    ]
  }
```

---

## 第六章：配置文件体系

### 6.1 完整配置示例

```json
{
  "system": {
    "scanPeriod_us": 1000,
    "watchdog_ms": 100,
    "uiRefresh_ms": 100
  },

  "drivers": [
    {
      "name": "MotionCard_A",
      "driver": "leadshine_pulse",
      "config": {
        "cardNo": 0,
        "axisCount": 8,
        "dllPath": "dll64/LTDMC.dll",
        "pulseUnit": 0.0001
      },
      "iomapOffset": {
        "axisStart": 0,
        "dioStart": 0
      }
    },
    {
      "name": "MotionCard_B",
      "driver": "imc",
      "config": {
        "cardNo": 0,
        "axisCount": 8,
        "dllPath": "dll64/IMC_Library_x64.dll",
        "ethercatTimeout_cycle": 40
      },
      "iomapOffset": {
        "axisStart": 8,
        "dioStart": 2
      }
    }
  ],

  "devices": [
    {
      "name": "PickAxis",
      "type": "servo",
      "axisId": 0,
      "params": {
        "maxSpeed": 500,
        "maxAccel": 2000,
        "homeSpeed": 10,
        "homeOffset": 0,
        "positiveLimit": 200,
        "negativeLimit": -10
      }
    },
    {
      "name": "BondAxis",
      "type": "servo",
      "axisId": 1,
      "params": { "maxSpeed": 300, ... }
    },
    {
      "name": "PickCylinder",
      "type": "cylinder",
      "valve": { "bank": 0, "bit": 0 },
      "extendedSensor": { "bank": 0, "bit": 8 },
      "retractedSensor": { "bank": 0, "bit": 9 }
    },
    {
      "name": "PickVacuum",
      "type": "vacuum",
      "valve": { "bank": 0, "bit": 1 },
      "sensor": { "bank": 0, "bit": 10 }
    }
  ],

  "triggers": [
    {
      "name": "PickArriveTrigger",
      "axis": 0,
      "condition": "inPosition",
      "action": "setDO",
      "target": { "bank": 0, "bit": 5 },
      "value": true
    }
  ]
}
```

### 6.2 配置加载流程

```
启动序列：

  1. 读取 hardware-config.json
  2. 对每个 driver 配置：
     a. 查 driver-factory 找到驱动类
     b. 检查 DLL 文件是否存在
        - 存在 → 创建真实驱动
        - 不存在 → 创建 SimulationDriver，打印警告
     c. 驱动 initialize(config)
     d. 记录 IOMap 偏移
  3. 对每个 device 配置：
     a. 根据 type 创建抽象设备（ServoAxis / Cylinder / ...）
     b. 绑定到 IOMap 对应偏移
  4. 对每个 trigger 配置：
     a. 注册到对应驱动（如果厂商支持硬件触发）
     b. 或注册到 ScanEngine（软件触发）
  5. 启动 ScanEngine 开始周期交换
```

---

## 第七章：对标总结矩阵

### 7.1 控制卡功能对标

| 功能 | 雷赛 | 汇川 | 固高 | 正运动 | ACS | Aerotech | **V5目标** |
|------|------|------|------|--------|-----|----------|-----------|
| 脉冲方向 | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | ✅（现有） |
| EtherCAT | 部分 | ✅ | ✅ | ✅ | ✅ | ✅ | 未来 |
| 批量IO读取 | ❌ | ❌ | ✅ | ✅ | ✅ | ✅ | ✅（IOMap） |
| 多轴插补 | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ | ✅ |
| 运动FIFO | ❌ | ❌ | ✅ | ✅ | ✅ | ✅ | 预留接口 |
| 硬件触发器 | ❌ | ❌ | 部分 | ✅ | ✅ | ✅ | 预留接口 |
| 跟随误差 | ❌ | ✅ | ✅ | ✅ | ✅ | ✅ | 能力查询 |
| S曲线加加速 | 部分 | ✅ | ✅ | ✅ | ✅ | ✅ | 能力查询 |
| PSO位置同步 | ❌ | ❌ | ❌ | ❌ | ❌ | ✅ | 未来 |

### 7.2 V5 设计理念来源

| V5 设计 | 借鉴来源 | 为什么借鉴 |
|---------|---------|-----------|
| **IOMap 批量交换** | 倍福 Process Data Image + 固高批量API | 消除每操作一次DLL调用 |
| **JSON 驱动注册表** | 倍福 ESI + CODESYS 设备描述 | 厂商中立，零代码切换 |
| **能力查询 hasCapability()** | CODESYS Device Capability | 脉冲卡/EtherCAT统一接口 |
| **运动指令预队列** | 正运动FIFO + ACS Motion Buffer | 200次/秒高速场景 |
| **硬件触发器** | 正运动触发器 + Aerotech PSO | 到位即触发，零延迟 |
| **仿真降级** | 倍福模拟模式 | 无硬件开发调试 |
| **脏标记写入** | 通用优化 | 减少不必要的DLL写操作 |
| **多卡IOMap偏移** | 倍福多EtherCAT段 | 雷赛+汇川混合使用 |

---

## 第八章：开发路线

### Phase 1：核心驱动框架（现有DLL接入）

| 步骤 | 内容 | 验收 |
|------|------|------|
| 1 | IHardwareDriver 接口定义 | 编译通过 |
| 2 | IOMap 数据结构（含偏移） | 32轴+128DIO布局 |
| 3 | SimulationDriver 实现 | 8轴仿真运行 |
| 4 | DeviceList + JSON 加载 | 多卡配置解析 |
| 5 | ScanEngine 集成 | 批量交换周期运行 |
| 6 | ServoAxis / Cylinder 设备 | 业务可用 |
| 7 | 200次/秒性能测试 | 达标 |

### Phase 2：真实驱动接入

| 步骤 | 内容 | 验收 |
|------|------|------|
| 8 | LeadshinePulseDriver 实现 | LTDMC.dll 真实运动 |
| 9 | ImcDriver 实现 | IMC_Library_x64.dll 真实运动 |
| 10 | DLL 动态加载 | 缺DLL自动仿真降级 |
| 11 | 多卡混合配置 | 雷赛+汇川同时工作 |
| 12 | 能力查询 | hasCapability 正确返回 |

### Phase 3：高级功能

| 步骤 | 内容 | 验收 |
|------|------|------|
| 13 | 运动指令预队列 | 连续运动 FIFO |
| 14 | 硬件触发器（如厂商支持） | 到位自动触发DO |
| 15 | 设备描述文件 | 每驱动一份JSON描述 |
| 16 | 配置热切换 | 运行中换驱动 |

### Phase 4：未来扩展

| 步骤 | 内容 | 验收 |
|------|------|------|
| 17 | EtherCAT 驱动 | 总线扫描+从站管理 |
| 18 | Modbus TCP 驱动 | 温控器/变频器接入 |
| 19 | 机器视觉驱动 | 相机集成 |
| 20 | 自定义设备SDK | 第三方扩展指南 |
