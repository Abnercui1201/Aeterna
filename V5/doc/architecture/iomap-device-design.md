# Aeterna V5 — IOMap + 抽象设备层高性能架构设计

> 核心挑战：半导体设备要求 1秒 200次 定位运动（每次 5ms 周期）。
> 本文档设计三层分离架构：**抽象设备层（业务侧）→ IOMap（数据交换层）→ 硬件驱动层（物理侧）**，
> 支持阻塞式和扫描式两种运动模型，并通过 IOMap 实现极致性能。

---

## 一、性能挑战分析

### 1.1 目标场景

```
半导体固晶机/SMT 贴片机：
  - UPH = 72,000/Hour（每小时 7.2 万片）
  - 单片周期 = 3600s / 72000 = 50ms
  - 每个周期包含：取料→视觉对位→贴装→检测 = 4次定位运动
  - 定位运动次数 = 4 × 72000 = 288,000 次/Hour = 80 次/秒
  - 高端设备：200 次定位/秒（每次运动+到位 = 5ms 内完成）
```

### 1.2 性能瓶颈分析

```
传统架构的瓶颈：

业务层调用 motion.moveTo(120)
    ↓ 函数调用（~10ns）
MotionBridge.translate()
    ↓ 查表+参数转换（~100ns）
IAxis.moveAbs(120)
    ↓ 虚函数调用（~5ns）
LeadshineDriver.moveAbs()
    ↓ DLL函数调用（~1μs）
dmc_pmove(card, axis, 120, mode)
    ↓ PCIe 总线写入（~2-5μs）
FPGA 运动控制
    ↓ 物理运动（由速度/加速度决定）
到位

关键发现：
  1. 软件开销（~1.1μs）远小于硬件开销（~5μs+物理运动时间）
  2. 真正的瓶颈是"等待到位"——传统做法是 sleep 轮询，浪费 CPU
  3. 每次 DLL 调用约 1μs，200 次/秒 = 0.2ms 的纯调用开销
  4. 如果每次运动都有锁操作（~500ns），200次/秒 = 0.1ms 锁开销

结论：软件层必须做到零锁、零拷贝、零分配，才能不拖累硬件。
```

---

## 二、三层架构总览

```
┌──────────────────────────────────────────────────────────────────┐
│                     业务逻辑层                                    │
│                                                                  │
│   工站代码使用抽象设备对象操作：                                    │
│   m_pickAxis.moveTo(120.5, 100);   // 阻塞或扫描式               │
│   m_vacuum.on();                                                  │
│   if (m_sensor.isOn()) { ... }                                    │
├──────────────────────────────────────────────────────────────────┤
│                  抽象设备层 (Abstract Device)                     │
│                                                                  │
│   ┌──────────┐ ┌──────────┐ ┌──────────┐ ┌──────────┐          │
│   │ ServoAxis│ │ Cylinder │ │ Sensor   │ │ Led      │  ...     │
│   │          │ │          │ │          │ │          │          │
│   │ moveTo() │ │ extend() │ │ isOn()   │ │ on()     │          │
│   │ home()   │ │ retract()│ │ wait()   │ │ off()    │          │
│   └────┬─────┘ └────┬─────┘ └────┬─────┘ └────┬─────┘          │
│        │            │            │            │                  │
├────────┴────────────┴────────────┴────────────┴────────────────┤
│                    IOMap (数据交换层)                             │
│                                                                  │
│   ┌──────────────────────────────────────────────────────────┐  │
│   │  Input Area (硬件→软件)          Output Area (软件→硬件)  │  │
│   │  ┌────────────────────────┐     ┌────────────────────────┐│  │
│   │  │ Axis1.Pos   (double)   │     │ Axis1.Target(double)   ││  │
│   │  │ Axis1.Vel   (double)   │     │ Axis1.Speed  (double)  ││  │
│   │  │ Axis1.Status(uint16)   │     │ Axis1.Cmd    (uint16)  ││  │
│   │  │ Axis2.Pos   (double)   │     │ Axis2.Target(double)   ││  │
│   │  │ DI[0..31]   (uint32)   │     │ DO[0..31]    (uint32)  ││  │
│   │  │ AI[0..7]    (double×8) │     │ AO[0..7]     (double×8)││  │
│   │  └────────────────────────┘     └────────────────────────┘│  │
│   │                                                          │  │
│   │  读：无锁，直接内存访问（纳秒级）                          │  │
│   │  写：无锁，直接内存访问（纳秒级）                          │  │
│   │  交换：scanCycle() 一次性读硬件+写硬件                    │  │
│   └──────────────────────────────────────────────────────────┘  │
├──────────────────────────────────────────────────────────────────┤
│                  硬件驱动层 (Driver)                              │
│                                                                  │
│   每个扫描周期只做一件事：exchange()                              │
│   ┌────────────┐  ┌────────────┐  ┌────────────┐               │
│   │ 雷赛脉冲卡  │  │ 汇川 IMC    │  │ 仿真引擎    │              │
│   │            │  │            │  │            │               │
│   │ exchange() │  │ exchange() │  │ exchange() │               │
│   │  读：批量读  │  │  读：批量读 │  │  读写：物理 │               │
│   │  写：批量写  │  │  写：批量写 │  │      模型   │               │
│   └────────────┘  └────────────┘  └────────────┘               │
└──────────────────────────────────────────────────────────────────┘
```

### 核心思想

```
传统做法：
  业务层 → 驱动层.moveAbs(120) → DLL调用 → 等待 → DLL调用读状态 → 等待...
  （每次操作都是一次 DLL 调用，200次/秒 = 400+ 次 DLL 调用）

IOMap 做法：
  业务层 → 写 IOMap.OutputArea[Axis1.Target] = 120  （纳秒）
  驱动层 → 每个扫描周期批量读 IOMap.OutputArea，批量写硬件
          批量读硬件，批量写 IOMap.InputArea
  业务层 → 读 IOMap.InputArea[Axis1.Pos] 检查到位 （纳秒）

  DLL 调用从"每操作1次"降到"每周期1次批量"，效率提升 10-100 倍
```

---

## 三、IOMap 设计

### 3.1 数据结构

```cpp
/// IOMap — 所有硬件数据的统一交换区
/// 类似倍福的 Process Data Image（过程映像区）
///
/// 设计原则：
/// 1. 固定大小，启动时预分配，运行时零分配
/// 2. 无锁读写——扫描周期天然保证一致性
/// 3. cache-line 对齐避免伪共享
/// 4. 直接内存访问，纳秒级延迟

struct AxisIORawData {
    alignas(64) double  actualPos;       // 0:  实际位置
    alignas(64) double  actualVel;       // 8:  实际速度
    alignas(64) double  followingError;  // 16: 跟随误差
    alignas(64) quint32 statusWord;      // 24: 状态字（使能/到位/报警/运动中）
    alignas(64) quint32 alarmCode;       // 28: 报警码

    // --- Output Area（软件→硬件）---
    alignas(64) double  targetPos;       // 32: 目标位置
    alignas(64) double  targetVel;       // 40: 目标速度
    alignas(64) double  targetAcc;       // 48: 目标加速度
    alignas(64) quint16 controlWord;     // 56: 控制字（使能/启动/停止/回零）
    alignas(64) quint16 moveMode;        // 58: 运动模式（绝对/相对/Jog）
};

struct DIORawData {
    alignas(64) quint32 inputs[4];   // 128 位输入（支持最多 4×32=128 个 DI）
    alignas(64) quint32 outputs[4];  // 128 位输出
};

struct AnalogRawData {
    alignas(64) double inputs[8];    // 8 通道模拟输入
    alignas(64) double outputs[8];   // 8 通道模拟输出
};

class IOMap {
public:
    // 启动时根据配置分配固定大小的数据区
    void configure(int axisCount, int dioBankCount, int analogCount);

    // 纳秒级直接访问（业务层和驱动层都用这套接口）
    // 读输入（硬件状态）
    double  axisActualPos(int axisId) const;
    double  axisActualVel(int axisId) const;
    quint32 axisStatusWord(int axisId) const;
    bool    axisIsEnabled(int axisId) const;
    bool    axisIsInPosition(int axisId) const;
    bool    axisIsMoving(int axisId) const;

    // 写输出（控制指令）
    void    setAxisTarget(int axisId, double pos, double vel);
    void    setAxisControl(int axisId, quint16 ctrlWord);

    // IO 读写
    bool    readDI(int bank, int bit) const;
    void    writeDO(int bank, int bit, bool value);
    quint32 readDIBank(int bank) const;
    void    writeDOBank(int bank, quint32 value);

    // 模拟量
    double  readAI(int channel) const;
    void    writeAO(int channel, double value);

    // 批量交换（驱动层每个扫描周期调用一次）
    void beginExchange();   // 标记交换开始
    void endExchange();     // 标记交换完成

private:
    // 固定大小数组，预分配在堆上
    QVector<AxisIORawData>   m_axisData;
    QVector<DIORawData>      m_dioData;
    QVector<AnalogRawData>   m_analogData;
};
```

### 3.2 为什么不用 ChannelSlot/原子操作？

```
ChannelSlot（V4 现有方案）：
  - 单值传递，每次读写有 atomic acquire/release 开销（~5ns）
  - 200 轴 × 5 字段 × 200Hz = 20 万次/秒原子操作 = 1ms 总开销
  - 可以接受，但不是最优

IOMap（V5 新方案）：
  - 扫描周期内数据不会变（驱动层在 exchange 之外不写 InputArea）
  - 业务线程读 InputArea 时，数据是稳定的——不需要原子操作
  - 直接内存访问，~0.3ns/字段
  - 200 轴 × 5 字段 × 200Hz = 20 万次/秒直接读 = 0.06ms 总开销

性能对比：
  ChannelSlot：  1ms 总开销（可接受）
  IOMap：       0.06ms 总开销（快 16 倍）

结论：对于 200 次/秒的高频场景，IOMap 的批量交换模型是必须的。
```

### 3.3 扫描周期的数据一致性

```
扫描周期（1ms 或 50μs）：

T=0μs     驱动层.exchangeInput()
          ├─ 批量读取所有硬件状态（dmc_get_position × N）
          └─ 批量写入 IOMap.InputArea

T=200μs   业务层自由读写 IOMap
          ├─ 读 InputArea（硬件状态——稳定不变）
          └─ 写 OutputArea（控制指令）

T=800μs   驱动层.exchangeOutput()
          ├─ 批量读取 IOMap.OutputArea
          └─ 批量写入硬件（dmc_pmove × N 等）

T=1000μs  下一个周期

关键保证：
  1. InputArea 在 exchangeInput 之后、exchangeOutput 之前是稳定的
  2. 业务层在 T=200μs~T=800μs 窗口内读 InputArea，看到的总是本周期的一致快照
  3. 不需要锁，因为驱动层只在窗口外写 InputArea
```

---

## 四、抽象设备层设计

### 4.1 设计原则

业务层不直接操作 IOMap 的原始数据，而是通过**抽象设备对象**。

```
抽象设备 = 面向业务的 API + 对 IOMap 的引用

业务代码：m_pickAxis.moveTo(120.5);    ← 直观、类型安全
背后操作：m_ioMap->setAxisTarget(m_axisId, 120.5, m_speed);
```

### 4.2 抽象设备类型

#### ServoAxis（伺服轴）

```cpp
class ServoAxis {
public:
    ServoAxis(IOMap* ioMap, int axisId);

    // === 控制 ===
    void moveTo(double position, double speed);     // 写 OutputArea: targetPos + controlWord
    void moveRelative(double distance, double speed);
    void home();
    void servoOn(bool on);
    void stop();
    void clearAlarm();

    // === 状态查询（读 InputArea，纳秒级）===
    double position() const;           // 当前位置
    double velocity() const;           // 当前速度
    bool   isInPosition() const;       // 是否到位
    bool   isMoving() const;           // 是否运动中
    bool   isServoOn() const;          // 伺服是否使能
    bool   hasAlarm() const;           // 是否有报警
    quint32 alarmCode() const;         // 报警码
    double followingError() const;     // 跟随误差

    // === 等待（两种模式）===
    bool waitForPosition(int timeoutMs = 30000);     // 阻塞等待到位
    // 扫描式等待不需要特殊方法——业务层每 tick 检查 isInPosition()

private:
    IOMap* m_ioMap;
    int m_axisId;
};
```

#### DigitalOutput（数字输出）

```cpp
class DigitalOutput {
public:
    DigitalOutput(IOMap* ioMap, int bank, int bit);

    void on();
    void off();
    void set(bool value);
    bool isOn() const;

private:
    IOMap* m_ioMap;
    int m_bank, m_bit;
};
```

#### DigitalInput（数字输入）

```cpp
class DigitalInput {
public:
    DigitalInput(IOMap* ioMap, int bank, int bit);

    bool isOn() const;
    bool isOff() const;
    bool waitForOn(int timeoutMs = 5000);    // 阻塞等待
    bool waitForOff(int timeoutMs = 5000);

private:
    IOMap* m_ioMap;
    int m_bank, m_bit;
};
```

#### AnalogChannel（模拟量）

```cpp
class AnalogChannel {
public:
    AnalogChannel(IOMap* ioMap, int channel, bool isInput);

    double read() const;
    void write(double value);  // 仅输出通道

private:
    IOMap* m_ioMap;
    int m_channel;
    bool m_isInput;
};
```

#### Cylinder（气缸 — 复合设备）

```cpp
/// 气缸 = 1个DO输出 + 2个DI传感器（伸出/缩回）
/// 展示抽象设备层的"组合"能力
class Cylinder {
public:
    Cylinder(DigitalOutput* valve, DigitalInput* extendedSensor, DigitalInput* retractedSensor);

    void extend();
    void retract();
    bool isExtended() const;
    bool isRetracted() const;

    bool waitForExtended(int timeoutMs = 5000);
    bool waitForRetracted(int timeoutMs = 5000);

private:
    DigitalOutput* m_valve;
    DigitalInput* m_extendedSensor;
    DigitalInput* m_retractedSensor;
};
```

### 4.3 设备工厂（从配置创建设备对象）

```cpp
/// 从 hardware-config.json 创建抽象设备对象
/// 业务层通过逻辑名获取设备
class DeviceFactory {
public:
    static DeviceFactory& instance();

    // 从配置加载（在 HardwareRegistry 加载后调用）
    void loadFromConfig(const QString& configFile, IOMap* ioMap);

    // 按逻辑名获取设备（返回引用，永不为 null）
    ServoAxis& axis(const QString& name);
    DigitalOutput& digitalOut(const QString& name);
    DigitalInput& digitalIn(const QString& name);
    AnalogChannel& analog(const QString& name);
    Cylinder& cylinder(const QString& name);

private:
    // 预分配的设备对象池
    QMap<QString, ServoAxis*> m_axes;
    QMap<QString, DigitalOutput*> m_douts;
    QMap<QString, DigitalInput*> m_dins;
    QMap<QString, AnalogChannel*> m_analogs;
    QMap<QString, Cylinder*> m_cylinders;
};
```

### 4.4 业务层使用示例

```cpp
class DieBonderStation : public StationBase {
protected:
    void onInitialize() override {
        // 从工厂获取本工站的设备
        m_pickAxis    = &DeviceFactory::instance().axis("PickAxis");
        m_bondAxis    = &DeviceFactory::instance().axis("BondAxis");
        m_pickCylinder = &DeviceFactory::instance().cylinder("PickCylinder");
        m_pickSensor   = &DeviceFactory::instance().digitalIn("PickSensor");
    }

    void onExecuteScan() override {
        // 扫描式执行——每个 tick 调用一次
        switch (m_step) {
        case Step_PickApproach:
            m_pickAxis->moveTo(m_pickPos, m_speed);
            m_step = Step_PickWaitArrival;
            break;

        case Step_PickWaitArrival:
            if (m_pickAxis->isInPosition()) {       // 纳秒级读取
                m_pickCylinder->extend();
                m_step = Step_PickWaitExtended;
            }
            break;

        case Step_PickWaitExtended:
            if (m_pickCylinder->isExtended()) {     // 纳秒级读取
                m_step = Step_Done;
            }
            break;
        }
    }

private:
    ServoAxis* m_pickAxis;
    ServoAxis* m_bondAxis;
    Cylinder* m_pickCylinder;
    DigitalInput* m_pickSensor;
};
```

---

## 五、两种运动模型：阻塞式 vs 扫描式

### 5.1 阻塞式（Blocking）

```
特点：一条指令执行完毕才执行下一条
适用：简单序列运动、调试模式、低速场景
实现：waitForPosition() 内部 sleep 轮询

m_pickAxis.moveTo(120, 100);          // 发送运动指令
m_pickAxis.waitForPosition();          // 阻塞等待到位（内部轮询 IOMap）
m_pickCylinder.extend();
m_pickCylinder.waitForExtended();      // 阻塞等待传感器
```

**性能分析**：
```
waitForPosition() 内部实现：
  while (!isInPosition()) {
      QThread::usleep(100);   // 100μs 轮询
  }

  每次轮询：读 IOMap（~1ns）+ usleep(100μs)
  到位检测延迟：最多 100μs（可接受）

  200 次/秒场景：每次 5ms 周期内可以接受阻塞
  但如果多工位并行，阻塞式会浪费一个线程
```

### 5.2 扫描式（Scan-based）

```
特点：每次 tick 只执行非阻塞操作，状态机推进
适用：高吞吐量、多工位并行、200 次/秒场景
实现：每 tick 检查 IOMap 状态，满足条件则推进

void onExecuteScan() override {
    switch (m_step) {
    case 0: // 发送移动指令（非阻塞，立即返回）
        m_axis.moveTo(120, 100);
        m_step = 1;
        break;

    case 1: // 检查到位（读 IOMap，纳秒级）
        if (m_axis.isInPosition()) m_step = 2;
        break;

    case 2: // 下一步
        m_cylinder.extend();
        m_step = 3;
        break;

    case 3:
        if (m_cylinder.isExtended()) m_step = 4;
        break;
    }
}
```

### 5.3 两种模型的性能对比

| 维度 | 阻塞式 | 扫描式 |
|------|--------|--------|
| **代码复杂度** | 简单直观 | 需要手写状态机 |
| **CPU 利用率** | 低（大量 sleep） | 高（无 sleep） |
| **多工位并行** | 每工位一个线程 | 一个线程跑所有工站 |
| **200次/秒适用性** | ⚠️ 勉强可用 | ✅ 最优 |
| **到位检测延迟** | 最多 100μs | 0μs（当 tick 就检查） |
| **上下文切换** | 每次睡眠都有切换 | 无切换 |

### 5.4 选择策略

```
工位数量 ≤ 2：阻塞式（代码简单，性能够用）
工位数量 > 2 或 UPH > 30000：扫描式（必须用）
混合模式：同一工站可以混合使用——调试时阻塞，生产时扫描
```

---

## 六、200 次/秒性能优化清单

### 6.1 时间预算分析

```
目标：200 次定位运动/秒 = 每次运动 5ms 内完成

时间预算：
  软件指令发送：    < 0.01ms  (IOMap 写，纳秒级)
  DLL 批量调用：    ~0.05ms   (每周期一次 exchange)
  FPGA 处理：       ~0.02ms   (PCIe 往返)
  物理运动：        ~3-4ms    (由速度/加速度/行程决定)
  到位检测：        < 0.01ms  (IOMap 读，纳秒级)
  状态机推进：      < 0.01ms  (switch-case)

  软件总开销：      < 0.1ms   ✅ 远小于物理运动时间
  性能瓶颈是物理运动，不是软件
```

### 6.2 关键优化措施

| 优化项 | 传统方案 | V5 方案 | 收益 |
|--------|---------|--------|------|
| **状态读取** | 每次调 DLL get_position() | IOMap 直接读 | 快 100 倍 |
| **指令发送** | 每次调 DLL pmove() | 写 IOMap + 批量 exchange | DLL 调用次数减少 90% |
| **锁操作** | QMutex 读写共享数据 | 无锁（扫描周期保证一致性） | 消除锁开销 |
| **内存分配** | 运行时 new 对象 | 预分配设备池 | 零运行时分配 |
| **线程切换** | 阻塞等待 → sleep → 切换 | 扫描式无切换 | 消除上下文切换 |
| **虚函数调用** | 每次操作走 vtable | ServoAxis 非虚函数 + 内联 | 减少 1 层间接 |
| **缓存命中** | 数据分散在各对象 | IOMap 连续内存布局 | 提高 cache 命中率 |

### 6.3 IOMap 内存布局优化

```cpp
// 好的布局：同一个轴的数据在同一个 cache line 内
struct AxisIORawData {
    alignas(64)  // 64字节对齐 = 1个 cache line
    double actualPos;      // 8 bytes
    double actualVel;      // 8 bytes
    double followingError; // 8 bytes
    quint32 statusWord;    // 4 bytes
    quint32 alarmCode;     // 4 bytes
    // padding 到 32 bytes（半个 cache line）

    // Output（另半个 cache line）
    double targetPos;      // 8 bytes
    double targetVel;      // 8 bytes
    quint16 controlWord;   // 2 bytes
    quint16 moveMode;      // 2 bytes
    // padding 到 64 bytes 总计
};
// sizeof = 64 bytes = 1 个 cache line

// 一次 cache miss 后，整个轴的数据都在缓存中
// 读 actualPos 时，actualVel/statusWord 也被预取
```

---

## 七、与硬件注册表的整合

### 7.1 完整的启动流程

```
1. 加载 hardware-config.json
   → 创建驱动实例（LeadshineDriver, ImcDriver, SimulationDriver）
   → driver.open(config)
   → driver.detectResources() → 报告轴数/IO数

2. 创建 IOMap
   → ioMap.configure(totalAxes, totalDIOBanks, totalAnalogs)
   → 预分配所有内存

3. 加载 device-config.json
   → DeviceFactory.loadFromConfig(config, ioMap)
   → 创建 ServoAxis/DigitalOutput/Cylinder 等抽象设备对象
   → 绑定到 IOMap 的对应区域

4. 启动 ScanEngine
   → 每个扫描周期调用 driver.exchange(ioMap)
   → InputArea 写入 + OutputArea 读出

5. 业务层使用
   → auto& axis = DeviceFactory::axis("PickAxis");
   → axis.moveTo(120);   // 写 IOMap.OutputArea
   → axis.isInPosition() // 读 IOMap.InputArea
```

### 7.2 配置文件示例

```json
// hardware-config.json — 硬件配置（驱动注册表）
{
  "drivers": [
    {"name": "leadshine", "type": "LeadshinePulseDriver", "dll": "LTDMC.dll", "cardCount": 1}
  ],
  "resources": [
    {"name": "Card0", "driver": "leadshine", "deviceIndex": 0}
  ]
}

// device-config.json — 设备映射（抽象设备定义）
{
  "axes": [
    {"name": "PickAxis",  "card": "Card0", "axisId": 0, "pulseEquiv": 0.001},
    {"name": "BondAxis",  "card": "Card0", "axisId": 1, "pulseEquiv": 0.001}
  ],
  "digitalOutputs": [
    {"name": "PickVacuum",  "card": "Card0", "bank": 0, "bit": 0},
    {"name": "BondVacuum",  "card": "Card0", "bank": 0, "bit": 1}
  ],
  "digitalInputs": [
    {"name": "PickSensor",  "card": "Card0", "bank": 0, "bit": 3},
    {"name": "BondSensor",  "card": "Card0", "bank": 0, "bit": 4}
  ],
  "cylinders": [
    {
      "name": "PickCylinder",
      "valve": "PickVacuum",
      "extendedSensor": "PickSensor",
      "retractedSensor": "BondSensor"
    }
  ]
}
```

### 7.3 切换硬件厂商

```
场景：从雷赛换成汇川

操作：
  1. 修改 hardware-config.json
     "driver" 从 "leadshine" 改为 "imc"
  2. 重启程序

不变的：
  - device-config.json 不变（逻辑名→IOMap 的映射不变）
  - 所有业务代码不变
  - 所有工站代码不变
  - 所有流程图不变

为什么能这样：
  - IOMap 是统一的数据格式，不管底层是什么硬件
  - 抽象设备（ServoAxis 等）只依赖 IOMap，不依赖驱动
  - 驱动层只负责 exchange()——把硬件数据搬进/搬出 IOMap
```

---

## 八、驱动接口重新设计

### 8.1 面向 IOMap 的驱动接口

```cpp
/// V5 驱动接口 — 面向 IOMap 的批量交换
/// 驱动不做单次操作（不再有 moveAbs/getPosition），
/// 只做批量交换：一次读所有硬件状态，一次写所有控制指令
class IHardwareDriver {
public:
    virtual ~IHardwareDriver() = default;

    // === 生命周期 ===
    virtual bool open(const QJsonObject& config) = 0;
    virtual void close() = 0;
    virtual bool isConnected() const = 0;

    // === 资源声明 ===
    virtual int axisCount() const = 0;
    virtual int dioBanks() const = 0;    // 每个 bank = 32 位
    virtual int analogCount() const = 0;

    // === 批量交换（核心）===
    // 每个扫描周期调用一次
    // 读：从硬件批量读取状态 → 写入 ioMap 的 InputArea
    virtual void exchangeInput(IOMap* ioMap) = 0;

    // 写：从 ioMap 的 OutputArea 批量读取指令 → 写入硬件
    virtual void exchangeOutput(IOMap* ioMap) = 0;

    // === 紧急停止（最高优先级）===
    virtual void emergencyStop() = 0;
};
```

### 8.2 驱动实现示例：SimulationDriver

```
exchangeInput(ioMap):
  for each axis:
    物理模型计算：pos += vel * dt
    ioMap->m_axisData[axis].actualPos = simPos
    ioMap->m_axisData[axis].statusWord = ...

exchangeOutput(ioMap):
  for each axis:
    targetPos = ioMap->m_axisData[axis].targetPos
    if controlWord 有启动位:
      simVel = calculateVel(simPos, targetPos)
    if controlWord 有停止位:
      simVel = 0
```

### 8.3 驱动实现示例：LeadshinePulseDriver

```
exchangeInput(ioMap):
  for axis in 0..3:
    pos = dmc_get_position(card, axis)        // DLL 调用
    ioMap->m_axisData[axis].actualPos = pos * pulseEquiv
    status = dmc_get_axis_status(card, axis)  // DLL 调用
    ioMap->m_axisData[axis].statusWord = translateStatus(status)

exchangeOutput(ioMap):
  for axis in 0..3:
    ctrl = ioMap->m_axisData[axis].controlWord
    if ctrl 启动位:
      target = ioMap->m_axisData[axis].targetPos / pulseEquiv
      speed = ioMap->m_axisData[axis].targetVel / pulseEquiv
      dmc_pmove(card, axis, target, speed, mode)  // DLL 调用
    if ctrl 停止位:
      dmc_stop(card, axis, 0)
    if ctrl 回零位:
      dmc_home_move(card, axis, ...)

DLL 调用次数：
  传统：每次运动 = 2次（moveAbs + getPosition）× 200次/秒 = 400次/秒
  IOMap：每周期 = 8次（4轴 × 读写）× 1周期 = 8次/周期

  以 1kHz 扫描频率计算：8 × 1000 = 8000次/秒 DLL 调用
  但这是固定的，不随运动次数增加而增加
  200 次/秒定位运动和 0 次/秒空闲时的 DLL 调用次数相同
```

---

## 九、ScanEngine 整合

### 9.1 扫描周期中的数据流

```
ScanEngine (1kHz 周期)
│
├── Phase 1: Input Exchange (T=0~200μs)
│   driver->exchangeInput(&ioMap)
│   ├── 批量读硬件状态
│   └── 写入 ioMap.InputArea
│
├── Phase 2: Logic Scan (T=200~800μs)
│   for each station:
│     station->onExecuteScan()    // 业务逻辑执行
│     ├── 读 ioMap.InputArea（纳秒级）
│     ├── 状态机推进
│     └── 写 ioMap.OutputArea（纳秒级）
│
├── Phase 3: Output Exchange (T=800~1000μs)
│   driver->exchangeOutput(&ioMap)
│   ├── 批量读 ioMap.OutputArea
│   └── 写入硬件
│
└── Phase 4: Watchdog Check
    检查周期是否超时
```

### 9.2 ScanEngine 接口扩展

```cpp
class ScanEngine {
public:
    // 注册驱动和 IOMap
    void setDriver(IHardwareDriver* driver);
    void setIOMap(IOMap* ioMap);

    // 注册工站扫描回调
    void addStationScan(std::function<void()> stationScan);

    // 内部扫描循环
    void onScanTick() {
        // Phase 1: 读硬件
        m_driver->exchangeInput(m_ioMap);

        // Phase 2: 业务逻辑
        for (auto& scan : m_stationScans) {
            scan();
        }

        // Phase 3: 写硬件
        m_driver->exchangeOutput(m_ioMap);
    }
};
```

---

## 十、完整对比总结

### 10.1 V4 → V5 架构变化

| 维度 | V4 | V5 |
|------|----|-----|
| **业务层调用** | `IAxis::moveAbs()` | `ServoAxis::moveTo()` → 写 IOMap |
| **状态读取** | `IAxis::getPosition()` → DLL 调用 | `ServoAxis::position()` → 读 IOMap |
| **数据交换** | 按需单次调用 | 批量交换（每周期一次） |
| **锁** | QMutex 保护共享数据 | 无锁（扫描周期保证一致性） |
| **内存** | 运行时可能分配 | 全部预分配 |
| **DLL 调用** | 每操作一次 | 每周期批量一次 |
| **设备抽象** | 无（直接用接口） | ServoAxis/Cylinder/Sensor |
| **硬件切换** | 换插件代码 | 换 JSON 配置 |

### 10.2 各层职责总结

```
业务层（Station / Process / Flow）
  职责：工艺逻辑、状态机推进
  看不到：硬件品牌、DLL、物理地址

抽象设备层（ServoAxis / Cylinder / Sensor）
  职责：类型安全的设备操作 API
  操作：读写 IOMap（纳秒级）

IOMap 层（IOMap）
  职责：统一数据交换区
  特性：无锁、预分配、cache-line 对齐

驱动层（LeadshineDriver / ImcDriver）
  职责：批量交换（硬件 ↔ IOMap）
  操作：每个扫描周期 exchangeInput + exchangeOutput

ScanEngine 层
  职责：调度交换 + 业务执行
  周期：Input Exchange → Logic Scan → Output Exchange
```

---

## 十一、开发阶段规划

### Phase 1：IOMap 核心

| 步骤 | 任务 | 关键点 |
|------|------|--------|
| 1.1 | 定义 AxisIORawData / DIORawData / AnalogRawData | cache-line 对齐 |
| 1.2 | 实现 IOMap 类 | 固定大小、预分配 |
| 1.3 | 实现 IOMap 读写接口 | 纳秒级直接访问 |
| 1.4 | 编写 IOMap 性能基准测试 | 100 万次读写 < 1ms |

### Phase 2：抽象设备层

| 步骤 | 任务 | 关键点 |
|------|------|--------|
| 2.1 | ServoAxis | moveTo/position/isInPosition |
| 2.2 | DigitalInput / DigitalOutput | read/write |
| 2.3 | AnalogChannel | read/write |
| 2.4 | Cylinder（复合设备） | extend/retract/wait |
| 2.5 | DeviceFactory | JSON 配置加载、设备池预分配 |

### Phase 3：驱动层

| 步骤 | 任务 | 关键点 |
|------|------|--------|
| 3.1 | IHardwareDriver 接口 | exchangeInput/exchangeOutput |
| 3.2 | SimulationDriver | 物理模型、批量交换 |
| 3.3 | LeadshinePulseDriver | 封装 LTDMC.dll、批量交换 |
| 3.4 | ImcDriver | 封装 IMC_Library.dll |
| 3.5 | DLL 缺失自动降级 | fallback 到仿真 |

### Phase 4：扫描引擎整合

| 步骤 | 任务 | 关键点 |
|------|------|--------|
| 4.1 | ScanEngine 三阶段 | Input→Logic→Output |
| 4.2 | 阻塞式等待支持 | waitForPosition 内部轮询 IOMap |
| 4.3 | 扫描式工站接口 | onExecuteScan() |
| 4.4 | 多工位并行扫描 | 一个线程跑所有工站 |

### Phase 5：性能优化与验证

| 步骤 | 任务 | 目标 |
|------|------|------|
| 5.1 | 200 次/秒运动测试 | 5ms 周期内完成 |
| 5.2 | IOMap 延迟测量 | 单次读写 < 1ns |
| 5.3 | DLL 批量调用优化 | 每周期 exchange < 50μs |
| 5.4 | cache 命中率分析 | axis 数据无 false sharing |

### Phase 6：上层集成

| 步骤 | 任务 | 关键点 |
|------|------|--------|
| 6.1 | StationBase 整合 DeviceFactory | 工站通过抽象设备操作 |
| 6.2 | FlowExecutor 运动节点整合 | MoveAbs 节点写 IOMap |
| 6.3 | MotionBridge 简化 | 只做坐标系转换 |
| 6.4 | UI 状态显示 | 读 IOMap 更新 UI |
