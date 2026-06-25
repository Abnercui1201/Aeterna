# Aeterna V5 — 调试工具架构设计（示波器 + 变量监控 + 设备状态）

> 对标倍福 TwinCAT Scope View，设计工业级实时示波器系统。
> 支持采样程序变量、设备状态、IO 信号、运动轨迹，做到纳秒级采样、毫秒级刷新。
> **UI 绘图引擎：QCustomPlot**（高性能 Qt 实时曲线库，支持 OpenGL 加速、游标、多轴）。

---

## 一、倍福 Scope View 分析

### 1.1 倍福示波器的能力

| 能力 | 说明 |
|------|------|
| **多通道** | 同时采样 100+ 通道（位置/速度/电流/IO/状态字） |
| **高频率** | 最高 10kHz 采样（与 PLC Task 同频） |
| **触发** | 边沿触发/电平触发/窗口触发，前置/后置采样 |
| **录制** | 长时间录制（小时级），环形缓冲+磁盘转储 |
| **回放** | 缩放/平移/游标测量/FFT 分析 |
| **导出** | CSV / XML / 图片 |

### 1.2 倍福的采样原理

```
倍福 Scope 与 PLC Task 共享内存：
  PLC Task（1ms 周期）
    → 执行用户程序
    → 写入变量到 ADS 符号表
  Scope Task
    → 从 ADS 符号表采样（零拷贝）
    → 写入环形缓冲区
  UI Task（60Hz）
    → 从环形缓冲区读取
    → 渲染波形
```

**关键启示**：
1. 采样线程和 PLC 线程分离
2. 共享内存读取变量值（零拷贝）
3. 环形缓冲区避免数据丢失
4. UI 渲染与采样频率解耦

---

## 二、V5 示波器整体架构

```
┌──────────────────────────────────────────────────────────────────┐
│                       UI 层 (60Hz)                               │
│                                                                  │
│   ┌──────────────────────────────────────────────────────────┐  │
│   │              ScopeView Widget                            │  │
│   │  ┌─────────────────────────────────────────────────┐     │  │
│   │  │  波形渲染区（QPainter / OpenGL）                │     │  │
│   │  │  多通道叠加 / Y轴独立缩放 / X轴时间轴           │     │  │
│   │  └─────────────────────────────────────────────────┘     │  │
│   │  ┌──────────┐ ┌──────────┐ ┌──────────┐ ┌──────────┐    │  │
│   │  │通道配置  │ │触发设置  │ │游标测量  │ │录制控制  │    │  │
│   │  │面板      │ │面板      │ │面板      │ │面板      │    │  │
│   │  └──────────┘ └──────────┘ └──────────┘ └──────────┘    │  │
│   └──────────────────────────────────────────────────────────┘  │
├──────────────────────────────────────────────────────────────────┤
│                       数据层                                      │
│                                                                  │
│   ┌──────────────────────────────────────────────────────────┐  │
│   │              ScopeBuffer (环形缓冲区)                     │  │
│   │                                                          │  │
│   │  Channel[0]: Axis0.Pos    [double × N]                   │  │
│   │  Channel[1]: Axis0.Vel    [double × N]                   │  │
│   │  Channel[2]: Axis0.Status [uint32 × N]                   │  │
│   │  Channel[3]: DI.Bank0     [uint32 × N]                   │  │
│   │  Channel[4]: Tag("UPH")   [int × N]                      │  │
│   │  ...                                                     │  │
│   │                                                          │  │
│   │  每通道独立 SPSCRingBuffer<double>                       │  │
│   │  容量：10000 个采样点 = 10秒 @ 1kHz                      │  │
│   └──────────────────────────────────────────────────────────┘  │
├──────────────────────────────────────────────────────────────────┤
│                       采样层                                      │
│                                                                  │
│   ┌──────────────────────────────────────────────────────────┐  │
│   │              ScopeSampler (采样引擎)                      │  │
│   │                                                          │  │
│   │  运行在 ScanEngine 的扫描周期内（或独立线程）              │  │
│   │                                                          │  │
│   │  每个采样周期：                                           │  │
│   │    for each channel:                                     │  │
│   │      value = channel.source->read()  ← 读 IOMap/TagEngine  │  │
│   │      channel.buffer->push(value)     ← 写入环形缓冲       │  │
│   │                                                          │  │
│   │  采样源（ISampleSource）：                                │  │
│   │    IOMapSampleSource — 读 IOMap 字段                     │  │
│   │    TagSampleSource   — 读 TagEngine 标签                 │  │
│   │    DeviceSampleSource — 读设备状态                        │  │
│   │    VariableSampleSource — 读任意 C++ 变量                │  │
│   └──────────────────────────────────────────────────────────┘  │
└──────────────────────────────────────────────────────────────────┘
```

---

## 三、核心组件设计

### 3.1 采样源接口（ISampleSource）

```cpp
/// 采样源 — 抽象不同的数据来源
/// 每个通道绑定一个采样源
class ISampleSource {
public:
    virtual ~ISampleSource() = default;

    // 读取当前值（在采样周期内调用）
    virtual double read() = 0;

    // 采样源信息
    virtual QString name() const = 0;        // "Axis0.Position"
    virtual QString unit() const = 0;        // "mm" / "mm/s" / "A"
    virtual QString description() const = 0;
};

// === 具体采样源 ===

/// 读 IOMap 字段
class IOMapSampleSource : public ISampleSource {
public:
    IOMapSampleSource(IOMap* ioMap, int axisId, const QString& field)
        : m_ioMap(ioMap), m_axisId(axisId), m_field(field) {}

    double read() override {
        if (m_field == "position")  return m_ioMap->axisActualPos(m_axisId);
        if (m_field == "velocity")  return m_ioMap->axisActualVel(m_axisId);
        if (m_field == "status")    return m_ioMap->axisStatusWord(m_axisId);
        if (m_field == "followingError") return m_ioMap->axisFollowingError(m_axisId);
        return 0;
    }
    QString name() const override { return QString("Axis%1.%2").arg(m_axisId).arg(m_field); }
    QString unit() const override {
        if (m_field == "position") return "mm";
        if (m_field == "velocity") return "mm/s";
        return "";
    }

private:
    IOMap* m_ioMap;
    int m_axisId;
    QString m_field;
};

/// 读 TagEngine 标签
class TagSampleSource : public ISampleSource {
public:
    TagSampleSource(TagEngine* engine, const QString& tagName)
        : m_engine(engine), m_tagName(tagName) {}

    double read() override {
        return m_engine->read(m_tagName).toDouble();
    }
    QString name() const override { return m_tagName; }

private:
    TagEngine* m_engine;
    QString m_tagName;
};

/// 读 IO 信号
class DigitalIOSampleSource : public ISampleSource {
public:
    DigitalIOSampleSource(IOMap* ioMap, bool isInput, int bank, int bit)
        : m_ioMap(ioMap), m_isInput(isInput), m_bank(bank), m_bit(bit) {}

    double read() override {
        if (m_isInput) return m_ioMap->readDI(m_bank, m_bit) ? 1.0 : 0.0;
        else            return m_ioMap->readDO(m_bank, m_bit) ? 1.0 : 0.0;
    }
    QString name() const override {
        return QString("%1[%2.%3]").arg(m_isInput ? "DI" : "DO").arg(m_bank).arg(m_bit);
    }

private:
    IOMap* m_ioMap;
    bool m_isInput;
    int m_bank, m_bit;
};
```

### 3.2 通道配置（ScopeChannel）

```cpp
/// 示波器通道 — 一个通道 = 一个采样源 + 一个环形缓冲
struct ScopeChannel {
    QString name;                   // "Axis0.Position"
    QString color;                  // "#FF6B6B"
    bool enabled = true;            // 是否启用
    double scaleY = 1.0;            // Y轴缩放
    double offsetY = 0.0;           // Y轴偏移
    QString unit;                   // "mm"

    ISampleSource* source = nullptr;    // 采样源
    SPSCRingBuffer<double, 10000>* buffer = nullptr;  // 环形缓冲

    // 显示范围
    double displayMin = 0;
    double displayMax = 100;
    bool autoScale = true;          // 自动缩放
};
```

### 3.3 触发系统（ScopeTrigger）

```cpp
/// 触发器 — 决定何时开始/停止采样
class ScopeTrigger {
public:
    enum class Mode {
        Auto,           // 自动连续采样（无触发条件）
        Normal,         // 满足条件才采样一帧
        Single,         // 满足条件采样一帧后停止
        Stop            // 停止
    };

    enum class Condition {
        RisingEdge,     // 上升沿
        FallingEdge,    // 下降沿
        AboveLevel,     // 高于电平
        BelowLevel      // 低于电平
    };

    void configure(Mode mode, Condition cond, ISampleSource* source, double level);
    bool shouldSample(double currentValue);

private:
    Mode m_mode = Mode::Auto;
    Condition m_condition = Condition::RisingEdge;
    ISampleSource* m_triggerSource = nullptr;
    double m_triggerLevel = 0;
    double m_lastValue = 0;
    bool m_armed = true;
};
```

### 3.4 采样引擎（ScopeSampler）

```cpp
/// 采样引擎 — 在扫描周期内执行采样
class ScopeSampler : public QObject {
    Q_OBJECT
public:
    explicit ScopeSampler(QObject* parent = nullptr);

    // 通道管理
    int addChannel(ISampleSource* source, const QString& color = "#FFFFFF");
    void removeChannel(int channelIndex);
    void clearChannels();
    ScopeChannel* channel(int index);
    int channelCount() const;

    // 采样控制
    void start();
    void stop();
    bool isRunning() const;

    // 触发
    void setTrigger(const ScopeTrigger& trigger);
    void singleShot();               // 单次触发

    // 采样频率
    void setSampleRate(int Hz);      // 100~10000 Hz
    int sampleRate() const;

    // 录制
    void startRecording(const QString& filePath);
    void stopRecording();

    // 扫描周期调用（由 ScanEngine 驱动）
    void onScanTick();

signals:
    void dataReady();                // 新数据可用（UI 连接此信号刷新）
    void triggerFired();             // 触发命中
    void bufferOverflow();           // 缓冲区溢出

private:
    QList<ScopeChannel*> m_channels;
    ScopeTrigger m_trigger;
    bool m_running = false;
    int m_sampleRate = 1000;         // 默认 1kHz
    int m_sampleCounter = 0;         // 采样计数器（分频用）

    // 录制
    bool m_recording = false;
    QFile m_recordFile;
    QDataStream m_recordStream;
};
```

### 3.5 数据缓冲设计

```
每通道独立的无锁环形缓冲区：

SPSCRingBuffer<double, 10000>
  容量：10000 点
  1kHz 采样：10000 / 1000 = 10 秒数据
  10kHz 采样：10000 / 10000 = 1 秒数据

写入（采样线程，单生产者）：
  buffer->push(value);   // 无锁，~5ns

读取（UI 线程，单消费者）：
  // 批量读取最新 N 个点
  for (int i = 0; i < N; i++) {
      buffer->pop(value);
  }

环形缓冲区保证：
  1. 采样线程永远不被 UI 阻塞（设计哲学#9）
  2. 数据不会丢失（缓冲满则覆盖最旧数据）
  3. 无锁读写（设计哲学#10）
```

---

## 四、UI 组件设计（基于 QCustomPlot）

### 4.0 QCustomPlot 选型理由

```
为什么选 QCustomPlot：
  ✅ 高性能：内部使用缓存绘制，1000+ 点实时刷新不卡顿
  ✅ OpenGL 加速：setOpenGl(true)，万级数据点流畅渲染
  ✅ 交互内置：鼠标缩放/平移/拖拽/选区 全部内建
  ✅ 多Y轴：每通道独立Y轴缩放（左右最多8个Y轴）
  ✅ 游标支持：QCPItemStraightLine 实现测量游标
  ✅ 导出功能：内置 savePdf/savePng/saveBmp
  ✅ 开源免费：GPL/商业双协议
  ✅ 轻量级：仅需 qcustomplot.h + qcustomplot.cpp 两个文件
  ✅ Qt 原生：继承 QWidget，无缝嵌入 Qt UI

对比其他方案：
  ┌──────────────┬──────────┬──────────┬──────────┬──────────┐
  │ 特性         │QCustomPlot│Qwt       │自绘      │Charts    │
  ├──────────────┼──────────┼──────────┼──────────┼──────────┤
  │ 实时性能     │ ★★★★★    │ ★★★★     │ ★★★★★   │ ★★★      │
  │ OpenGL加速   │ ✅ 内置   │ ✅ 需配置 │ 手动     │ ❌       │
  │ 多Y轴        │ ✅ 8轴    │ ✅       │ 手动     │ ❌       │
  │ 游标/测量    │ ✅ 内置   │ ✅       │ 手动     │ ❌       │
  │ 交互缩放     │ ✅ 内置   │ ✅       │ 手动     │ ✅       │
  │ 集成复杂度   │ 极低(2文件)│ 中(库)   │ 高       │ 中(模块) │
  │ 依赖         │ 无        │ Qwt库    │ 无       │ QtCharts │
  └──────────────┴──────────┴──────────┴──────────┴──────────┘
```

### 4.1 ScopeView Widget（QCustomPlot 封装）

```
┌─────────────────────────────────────────────────────────────────┐
│ 工具栏：[▶开始] [⏸暂停] [⏹停止] [●录制] [⟳单次] [⚙设置] [导出]│
├────────┬────────────────────────────────────────────────────────┤
│        │                                                        │
│ 通道   │              波形显示区                                │
│ 列表   │                                                        │
│        │   ┌──┐ Ch0: Axis0.Position (mm)                      │
│ ☑ Ch0  │   │  │     ╱╲    ╱╲    ╱╲                           │
│ 位置   │   │  │    ╱  ╲  ╱  ╲  ╱  ╲     ← 多通道叠加          │
│        │   │  │___╱    ╲╱    ╲╱    ╲___                      │
│ ☑ Ch1  │   └──┘                                              │
│ 速度   │   ┌──┐ Ch1: Axis0.Velocity (mm/s)                   │
│        │   │  │  ┌─┐   ┌─┐   ┌─┐                            │
│ ☐ Ch2  │   │  │  │ │   │ │   │ │                            │
│ 状态   │   │  │__│ │___│ │___│ │__                          │
│        │   └──┘                                              │
│ ☑ Ch3  │   ┌──┐ Ch3: DI[0.3]                                │
│ DI信号 │   │  │  ┌─┐    ┌──┐    ┌─┐                        │
│        │   │  │__│ │____│  │____│ │__                      │
│ +添加  │   └──┘                                              │
│        │                                                        │
├────────┼────────────────────────────────────────────────────────┤
│        │  ←── 游标A ──→│←── ΔT=2.3ms ──→│←── 游标B ──→       │
│ 触发   │  时间轴：0ms ─── 500ms ─── 1000ms ─── 1500ms ───→   │
│ 设置   ├────────────────────────────────────────────────────────┤
│        │  测量结果：                                           │
│ 源:Ch0 │  Ch0 Max: 120.5mm  Min: 0.0mm  Avg: 60.2mm          │
│ 电平:5 │  Ch0 峰峰值: 120.5mm  频率: 200Hz                    │
│ ↑上升沿│  Ch0 RMS: 67.8mm                                      │
│        │  ΔT(A→B): 2.3ms  ΔV(A): 60.3mm  ΔV(B): 120.5mm      │
├────────┴────────────────────────────────────────────────────────┤
│ 状态栏：采样率: 1kHz | 缓冲: 8000/10000 | 录制: 00:02:35       │
└─────────────────────────────────────────────────────────────────┘
```

### 4.2 ScopeView 类定义（继承 QCustomPlot）

```cpp
#include "qcustomplot.h"

class ScopeView : public QCustomPlot {
    Q_OBJECT
public:
    explicit ScopeView(QWidget* parent = nullptr);

    // 绑定采样引擎
    void setSampler(ScopeSampler* sampler);

    // 通道管理（每通道 = 一个 QCPLegendItem + 一个 QCPGraph）
    void addChannelPlot(ScopeChannel* channel);
    void removeChannelPlot(int channelIndex);

    // 渲染控制
    void setTimeWindow(double seconds);     // 显示时间窗口（如 2.0 秒）
    void setAutoScroll(bool enabled);        // 自动滚动（最新数据在右侧）
    void setOpenGLEnabled(bool enabled);     // OpenGL 加速（100+ 通道时开启）

    // 游标
    void enableCursors(bool enabled);
    void setCursorA(double time);
    void setCursorB(double time);

    // 导出
    void exportToPng(const QString& path);
    void exportToCsv(const QString& path);

protected:
    // QCustomPlot 交互由父类处理，无需重写 paintEvent

private slots:
    void onRefreshTimer();     // 60Hz UI 刷新定时器
    void onDataReady();        // 新数据到达

private:
    ScopeSampler* m_sampler;

    // 每通道的 QCPGraph 引用
    struct ChannelGraph {
        QCPGraph* graph;              // QCustomPlot 曲线对象
        QCPAxis* yAxis;              // 独立Y轴（左右最多8轴）
        ScopeChannel* channel;       // 关联的通道配置
    };
    QList<ChannelGraph> m_channelGraphs;

    // 游标
    QCPItemStraightLine* m_cursorA;
    QCPItemStraightLine* m_cursorB;
    QCPItemText* m_cursorLabel;

    // UI 刷新定时器（60Hz = 16ms）
    QTimer* m_refreshTimer;

    // X轴时间数据
    QVector<double> m_timeAxis;       // 共享时间轴

    // 配置
    double m_timeWindow = 2.0;        // 显示窗口（秒）
    bool m_autoScroll = true;
    bool m_openGL = false;

    // 内部方法
    void setupPlot();                 // 初始化 QCustomPlot 外观
    void refreshChannelData(int index);  // 从缓冲区读取数据填充到 QCPGraph
    void updateCursors();             // 更新游标位置和测量值
};
```

### 4.3 QCustomPlot 波形渲染流程

```
渲染流程（60Hz = 每 16ms 一次）：

1. 从 ScopeSampler 的各通道 SPSCRingBuffer 批量读取最新数据
   - 1kHz 采样 × 2秒窗口 = 2000 个点/通道

2. 将数据填充到 QCPGraph
   graph->setData(timeAxis, valueAxis);   // 一次设置整条曲线

3. QCustomPlot 内部优化：
   - 自动缓存绘制结果，数据未变时跳过重绘
   - 数据量 > 设置阈值时自动降采样
   - OpenGL 模式下使用 VBO 渲染，万级点流畅

4. 游标和测量
   - QCPItemStraightLine：垂直/水平游标线
   - QCPItemText：游标处的数值标注
   - QCPItemRect：区间选择（测量ΔT/ΔV）

5. 关键配置
   // 性能优化
   plot->setNoAntialiasingOnDrag(true);      // 拖拽时关闭抗锯齿
   plot->setOpenGl(true);                     // OpenGL 加速
   graph->setAdaptiveSampling(true);          // 自适应降采样
   
   // 外观
   plot->xAxis->setLabel("Time (s)");
   plot->yAxis->setLabel("Value");
   plot->xAxis->setRange(0, m_timeWindow);    // X轴显示窗口
   
   // 交互
   plot->setInteractions(
       QCP::iRangeDrag |     // 拖拽平移
       QCP::iRangeZoom |      // 滚轮缩放
       QCP::iSelectPlottables // 点击选择
   );
```

### 4.4 多Y轴映射

```
QCustomPlot 多Y轴配置（每通道独立缩放）：

  Ch0(Axis0.Pos):     左Y轴1 (红)    范围 0~150mm
  Ch1(Axis0.Vel):     右Y轴1 (青)    范围 0~500mm/s
  Ch2(DI[0.3]):       左Y轴2 (橙)    范围 -0.5~1.5
  Ch3(Tag "UPH"):     右Y轴2 (蓝)    范围 0~80000

  // QCustomPlot 原生支持多轴
  plot->axisRect()->addAxis(QCPAxis::atLeft);   // 添加左轴
  plot->axisRect()->addAxis(QCPAxis::atRight);  // 添加右轴
  
  // 每条曲线绑定到独立Y轴
  graph->setValueAxis(channelGraph.yAxis);
```

---

## 五、采样集成方案

### 5.1 方案 A：嵌入 ScanEngine（推荐）

```cpp
// 在 ScanEngine 的扫描周期中调用采样
class ScanEngine {
    void onScanTick() {
        // Phase 1: Input Exchange
        driver->exchangeInput(&ioMap);

        // Phase 2: Scope Sampling（新增）
        m_scopeSampler->onScanTick();   // 采样所有通道

        // Phase 3: Logic Scan
        for (auto& scan : m_stationScans) scan();

        // Phase 4: Output Exchange
        driver->exchangeOutput(&ioMap);
    }
};

// 优点：
//   - 采样与扫描同频，数据绝对同步
//   - 零额外线程开销
//   - 读 IOMap 时数据刚刚刷新（最准确）

// ScopeSampler 内部分频：
void ScopeSampler::onScanTick() {
    m_sampleCounter++;
    int divider = m_scanRate / m_sampleRate;  // 如 1000/1000=1（同频）或 1000/100=10（10分频）
    if (m_sampleCounter < divider) return;
    m_sampleCounter = 0;

    // 执行采样
    for (auto* ch : m_channels) {
        if (ch->enabled && ch->source) {
            ch->buffer->push(ch->source->read());
        }
    }
}
```

### 5.2 方案 B：独立线程（备选）

```
适用：采样频率高于扫描频率（如 10kHz 采样但扫描只有 1kHz）

独立线程以 10kHz 运行：
  while (running) {
      for each channel:
          buffer.push(source.read())
      sleep_until(next_10kHz_tick);
  }

缺点：
  - 读 IOMap 可能读到"半更新"的数据（扫描周期中间）
  - 额外 CPU 开销
```

---

## 六、完整调试工具套件

### 6.1 工具清单

| 工具 | 对标倍福 | 功能 | 优先级 |
|------|---------|------|--------|
| **ScopeView** | TwinCAT Scope View | 多通道实时示波器 | P0 |
| **VariableMonitor** | Watch Window | 变量实时监控表 | P0 |
| **DeviceMonitor** | System Manager | 设备状态树形图 | P0 |
| **TagWatch** | ADS Watch | TagEngine 标签监控 | P1 |
| **AlarmPanel** | Message Logger | 报警实时显示 | P0 |
| **FlowDebugger** | PLC Debug | 流程图单步调试 | P1 |
| **StateView** | Online View | PackML 状态可视化 | P1 |
| **PerformanceProfiler** | Task Time Chart | 扫描周期耗时统计 | P1 |
| **IOMonitor** | I/O Dialog | IO 信号实时查看 | P0 |
| **MotionTuner** | CAM Designer | 运动参数在线调节 | P2 |

### 6.2 VariableMonitor（变量监控表）

```
┌──────────────────────────────────────────────────────┐
│ 变量监控表                          [添加] [删除]    │
├──────────────┬───────────┬──────────┬───────────────┤
│ 变量名       │ 当前值    │ 数据类型 │ 采样频率      │
├──────────────┼───────────┼──────────┼───────────────┤
│ PickAxis.Pos │ 120.503   │ double   │ 1000Hz        │
│ PickAxis.Vel │ 0.000     │ double   │ 1000Hz        │
│ BondForce    │ 1.23      │ double   │ 1000Hz        │
│ UPH          │ 72345     │ int      │ 10Hz          │
│ SystemState  │ Execute   │ enum     │ 10Hz          │
│ PickSensor   │ true      │ bool     │ 1000Hz        │
│ DI[0.3]      │ false     │ bool     │ 1000Hz        │
└──────────────┴───────────┴──────────┴───────────────┘
   ↑ 100ms 刷新，值变化时高亮闪烁
```

### 6.3 DeviceMonitor（设备状态树）

```
┌─ 设备状态 ──────────────────────────────────────────┐
│                                                     │
│  📁 雷赛脉冲卡 [Card0]           ● 已连接           │
│  ├── 🎯 Axis 0 (PickAxis)                            │
│  │   ├── 位置: 120.503 mm                             │
│  │   ├── 速度: 0.000 mm/s                             │
│  │   ├── 状态: ●已使能 ●到位 ●无报警                  │
│  │   ├── 跟随误差: 0.002 mm                           │
│  │   └── 报警码: 0                                    │
│  │                                                   │
│  ├── 🎯 Axis 1 (BondAxis)                            │
│  │   ├── 位置: 45.210 mm                             │
│  │   ├── 速度: 80.000 mm/s                           │
│  │   └── 状态: ●已使能 ○到位 ●运动中                  │
│  │                                                   │
│  ├── 🔵 DI Bank 0                                    │
│  │   ├── [0] PickSensor:  ● ON                       │
│  │   ├── [1] BondSensor:  ○ OFF                      │
│  │   └── [2] E-Stop:      ○ OFF                      │
│  │                                                   │
│  └── 🔴 DO Bank 0                                    │
│      ├── [0] PickVacuum:  ● ON                       │
│      └── [1] BondVacuum:  ○ OFF                      │
│                                                     │
│  📁 汇川 IMC [Card1]             ● 已连接           │
│  ├── 🎯 Axis 0 (CameraAxis)                          │
│  │   └── 位置: 200.000 mm                             │
│  └── ...                                             │
└─────────────────────────────────────────────────────┘
   ↑ 100ms 刷新，报警状态红色闪烁
```

### 6.4 IOMonitor（IO 监控面板）

```
┌─ IO 监控 ────────────────────────────────────────────┐
│                                                      │
│  数字输入 (DI)              数字输出 (DO)             │
│  ┌──────────────────┐      ┌──────────────────┐     │
│  │ Bank 0:          │      │ Bank 0:          │     │
│  │ 15 14 13 12 11 10 9 8│      │ 15 14 13 12 11 10 9 8│     │
│  │ ○  ○  ●  ○  ○  ● ○ ○│      │ ●  ○  ○  ●  ○  ○ ○ ○│     │
│  │  7  6  5  4  3  2 1 0│      │  7  6  5  4  3  2 1 0│     │
│  │ ●  ○  ○  ○  ●  ○ ○ ○│      │ ○  ○  ○  ○  ●  ○ ○ ●│     │
│  └──────────────────┘      └──────────────────┘     │
│  ● = ON  ○ = OFF           [点击切换DO状态]          │
│                                                      │
│  模拟量                                              │
│  AI[0]: 1.234V    AI[1]: 2.456V    AI[2]: 0.001V    │
│  AO[0]: 5.000V    AO[1]: 0.000V    AO[2]: 3.300V    │
└──────────────────────────────────────────────────────┘
   ↑ 50ms 刷新，点击 DO 框可手动切换（Manual 模式下）
```

### 6.5 PerformanceProfiler（性能分析器）

```
┌─ 扫描周期性能 ───────────────────────────────────────┐
│                                                      │
│  周期时间：1002μs / 1000μs  (101%)  ⚠ 略超           │
│                                                      │
│  时间分布：                                          │
│  ├── Input Exchange:  ██░░░░░░░░  48μs  (4.8%)      │
│  ├── Scope Sample:    █░░░░░░░░░  12μs  (1.2%)      │
│  ├── Station 1 Scan:  ██████░░░░  285μs (28.5%)     │
│  ├── Station 2 Scan:  █████░░░░░  240μs (24.0%)     │
│  ├── Station 3 Scan:  ████░░░░░░  190μs (19.0%)     │
│  ├── Output Exchange: ██░░░░░░░░  52μs  (5.2%)      │
│  ├── Watchdog:        ░░░░░░░░░░  1μs   (0.1%)      │
│  └── 空闲:            ██████████  174μs (17.4%)     │
│                                                      │
│  统计（最近 1000 周期）：                             │
│  最小: 980μs  最大: 1105μs  平均: 1003μs  超时: 3次 │
│                                                      │
│  [图表] 周期时间趋势（最近 60 秒）                   │
│  1100μs ┤    ╱╲                                     │
│  1000μs ┤───╱──╲────────────────╱╲─────             │
│   900μs ┤────────────────╱╲───╱──╲───               │
│         └────────────────────────────→ 时间         │
└──────────────────────────────────────────────────────┘
```

---

## 七、录制与回放

### 7.1 录制格式

```
二进制格式（高效写入）：

文件头（128 bytes）：
  magic: "AETC" (4 bytes)
  version: 1 (4 bytes)
  channelCount: N (4 bytes)
  sampleRate: 1000 (4 bytes)
  startTime: epoch_ms (8 bytes)
  channelNames: N × 64 bytes
  channelUnits: N × 16 bytes

数据区（连续追加）：
  每个采样点：N × 8 bytes（N 个 double 值）
  1kHz × 8通道 × 8字节 = 64KB/秒
  1小时录制 = 230MB

索引区（文件尾，可选）：
  每秒一个索引点，用于快速定位回放
```

### 7.2 回放功能

```
回放控制条：
  ┌──────────────────────────────────────────────────┐
  │ ⏮  ◀  ▶  ⏸  ⏭   00:02.350 / 05:30.000          │
  │ ────●━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━   │
  │    ↑当前位置                          ↑总时长    │
  │                                                  │
  │ 速度：[0.5×] [1×] [2×] [5×] [10×]               │
  │ 跳转：[输入时间] [跳到报警时刻]                   │
  └──────────────────────────────────────────────────┘

回放时：
  - 从录制文件读取数据，填入显示缓冲
  - 支持暂停/快进/后退
  - 游标测量任意时刻的值
  - 支持在回放中添加分析（FFT/统计）
```

---

## 八、配置文件

```json
{
  "scope": {
    "sampleRate": 1000,
    "bufferSize": 10000,
    "channels": [
      {
        "name": "Axis0.Position",
        "source": "iomap",
        "config": { "axisId": 0, "field": "position" },
        "color": "#FF6B6B",
        "unit": "mm",
        "enabled": true
      },
      {
        "name": "Axis0.Velocity",
        "source": "iomap",
        "config": { "axisId": 0, "field": "velocity" },
        "color": "#4ECDC4",
        "unit": "mm/s",
        "enabled": true
      },
      {
        "name": "UPH",
        "source": "tag",
        "config": { "tagName": "UPH" },
        "color": "#45B7D1",
        "unit": "pcs/h",
        "enabled": true
      },
      {
        "name": "PickSensor",
        "source": "dio",
        "config": { "isInput": true, "bank": 0, "bit": 3 },
        "color": "#FFA07A",
        "enabled": true
      }
    ],
    "trigger": {
      "mode": "auto",
      "source": "Axis0.Position",
      "condition": "risingEdge",
      "level": 5.0
    },
    "display": {
      "timeWindow": 2.0,
      "autoScroll": true,
      "renderMode": "qcustomplot",
      "openGL": true,
      "adaptiveSampling": true,
      "multiYAxis": true
    }
  }
}
```

---

## 九、性能预算

| 操作 | 耗时 | 频率 | 总开销 |
|------|------|------|--------|
| 读 IOMap（1 通道） | ~1ns | 1kHz × 8通道 | 8μs/s = 0.008ms/s |
| 环形缓冲 push（1 通道） | ~5ns | 1kHz × 8通道 | 40μs/s = 0.04ms/s |
| UI 批量读取 | ~5μs | 60Hz | 300μs/s = 0.3ms/s |
| QCustomPlot setData | ~0.1ms | 60Hz × 8通道 | 48ms/s |
| QCustomPlot replot | ~1ms | 60Hz | 60ms/s |
| QCustomPlot OpenGL replot | ~0.3ms | 60Hz | 18ms/s |

**结论**：采样开销可忽略（<0.05ms/秒），QCustomPlot 渲染开销约1ms/帧（OpenGL模式0.3ms），60Hz完全流畅。

---

## 十、开发路线

| Phase | 内容 | 优先级 |
|-------|------|--------|
| **P0-1** | ISampleSource + IOMapSampleSource + TagSampleSource | 核心 |
| **P0-2** | SPSCRingBuffer 扩展为采样缓冲 | 核心 |
| **P0-3** | ScopeSampler（嵌入 ScanEngine） | 核心 |
| **P0-4** | ScopeView 基于 QCustomPlot 基础渲染（多通道+网格+波形） | 核心 |
| **P0-5** | VariableMonitor 变量表 | 核心 |
| **P0-6** | DeviceMonitor 设备树 | 核心 |
| **P0-7** | IOMonitor IO 面板 | 核心 |
| **P1-1** | 触发系统（边沿/电平） | 增强 |
| **P1-2** | 游标测量 | 增强 |
| **P1-3** | 录制/回放 | 增强 |
| **P1-4** | PerformanceProfiler | 增强 |
| **P2-1** | 自动测量（Max/Min/Avg/RMS/FFT） | 高级 |
| **P2-2** | 多窗口示波器 | 高级 |
| **P2-3** | 导出 CSV/图片 | 高级 |
| **P2-4** | OpenGL 渲染（100+ 通道，QCustomPlot setOpenGl） | 高级 |

---

## 十一、手动调试面板（ManualDebugPanel）

> 对标倍福 System Manager 的手动调试功能。
> 操作员可选择工站→选择轴→手动控制运动和IO，用于设备调试和维修。

### 11.1 界面布局

```
┌─ 手动调试面板 ─────────────────────────────────────────────────────────────┐
│                                                                            │
│  工站选择: [▼ 固晶工站 - DieBonder]     模式: ● 手动  ○ 自动              │
│                                                                            │
├──────────────────────┬─────────────────────────────────────────────────────┤
│                      │                                                     │
│  轴选择               │  轴状态（50ms 刷新）                                │
│                      │                                                     │
│  ○ PickAxis   (Axis0)│  ┌───────────────────────────────────────────┐      │
│  ● BondAxis   (Axis1)│  │ 选中轴: BondAxis (Axis1)                  │      │
│  ○ CameraAxis (Axis2)│  │                                           │      │
│  ○ CleanAxis  (Axis3)│  │ 实际位置:  120.503 mm                     │      │
│                      │  │ 规划位置:  120.500 mm                     │      │
│  ─ 工站属性 ──       │  │ 当前速度:    0.000 mm/s                   │      │
│  类型: 固晶          │  │ 跟随误差:    0.003 mm      ✅ 正常         │      │
│  状态: Execute       │  │ 伺服使能:    ● 已使能                     │      │
│  UPH:  18432         │  │ 运动状态:    ● 已到位                     │      │
│                      │  │ 报警状态:    ✅ 无报警                     │      │
│                      │  │ 正限位:      ○ 未触发   负限位: ○ 未触发  │      │
│                      │  │ 原点信号:    ● 已回零                     │      │
│                      │  └───────────────────────────────────────────┘      │
│                      │                                                     │
├──────────────────────┴─────────────────────────────────────────────────────┤
│                                                                            │
│  运动控制                                                                    │
│                                                                            │
│  ┌─ 点动 (JOG) ──────────────────────────────────────────────────────┐    │
│  │                                                                   │    │
│  │  速度: [────●────] 50.0 mm/s   步距: [5.0] mm                    │    │
│  │                                                                   │    │
│  │       ┌──────┐                                    ┌──────┐        │    │
│  │       │  ◄   │  负向点动                          │  ►   │ 正向点动│    │
│  │       │ JOG- │  (按住移动 松开停止)               │ JOG+ │        │    │
│  │       └──────┘                                    └──────┘        │    │
│  └───────────────────────────────────────────────────────────────────┘    │
│                                                                            │
│  ┌─ 定量运动 ───────────────────────────────────────────────────────┐    │
│  │                                                                   │    │
│  │  绝对位置移动:  目标 [    50.000 ] mm    [执行移动]               │    │
│  │  相对增量移动:  增量 [    10.000 ] mm    [执行移动]               │    │
│  │  当前位置: 120.503 mm    软限位: [-200.0, 200.0] mm              │    │
│  └───────────────────────────────────────────────────────────────────┘    │
│                                                                            │
│  ┌─ 轴操作 ─────────────────────────────────────────────────────────┐    │
│  │  [使能伺服]  [失能伺服]  [回零(Home)]  [立即停止]  [清除报警]    │    │
│  └───────────────────────────────────────────────────────────────────┘    │
│                                                                            │
├────────────────────────────────────────────────────────────────────────────┤
│                                                                            │
│  IO 控制（该工站关联的IO）                                                  │
│                                                                            │
│  数字输入 (DI) — 只读                  数字输出 (DO) — 可手动控制          │
│  ┌────────────────────────────┐       ┌────────────────────────────┐      │
│  │ Bank0:                     │       │ Bank0:                     │      │
│  │ [0] PickSensor     ● ON    │       │ [0] PickVacuum    [ON OFF]│      │
│  │ [1] BondSensor     ○ OFF   │       │ [1] BondVacuum    [ON OFF]│      │
│  │ [2] E-Stop         ○ OFF   │       │ [2] UVLight       [ON OFF]│      │
│  │ [3] DoorSensor     ● ON    │       │ [3] Conveyor       [ON OFF]│      │
│  └────────────────────────────┘       └────────────────────────────┘      │
│                                                                            │
│  模拟量                                                    │               │
│  AI[0] BondForce: 1.234 N    AI[1] Temp: 25.6°C          │               │
│  AO[0] Pressure: [────●────] 0.5 MPa   [设置]            │               │
│                                                                            │
├────────────────────────────────────────────────────────────────────────────┤
│  安全状态栏                                                                 │
│  ● 系统就绪  ● 伺服使能  ● 无报警  ● 门已关闭  ○ 急停未触发  模式: 手动   │
└────────────────────────────────────────────────────────────────────────────┘
```

### 11.2 ManualDebugPanel 类设计

```cpp
/// 手动调试面板 — 选择工站/轴，手动控制运动和IO
class ManualDebugPanel : public QWidget {
    Q_OBJECT
public:
    explicit ManualDebugPanel(QWidget* parent = nullptr);

    // 初始化（绑定 DeviceList + StationList）
    void initialize(DeviceList* devices, StationList* stations);

    // 刷新工站/轴下拉列表
    void refreshStationList();
    void refreshAxisList(const QString& stationName);

signals:
    // 运动命令（通过 CommandRouter 路由到 MotionBridge）
    void moveAbsoluteRequested(const QString& axisName, double targetPos, double speed);
    void moveRelativeRequested(const QString& axisName, double delta, double speed);
    void jogStartRequested(const QString& axisName, int direction, double speed);
    void jogStopRequested(const QString& axisName);
    void homeRequested(const QString& axisName);
    void enableServoRequested(const QString& axisName, bool enabled);
    void stopAxisRequested(const QString& axisName);
    void clearAlarmRequested(const QString& axisName);

    // IO 命令
    void setDORequested(int bank, int bit, bool value);
    void setAORequested(int channel, double value);

private slots:
    // UI 事件
    void onStationChanged(int index);       // 工站下拉切换
    void onAxisChanged(int index);           // 轴选择切换
    void onJogPlusPressed();                // JOG+ 按下
    void onJogPlusReleased();               // JOG+ 松开
    void onJogMinusPressed();               // JOG- 按下
    void onJogMinusReleased();              // JOG- 松开
    void onMoveAbsClicked();                // 绝对移动按钮
    void onMoveRelClicked();                // 相对移动按钮
    void onHomeClicked();                   // 回零
    void onEnableServoClicked();            // 使能
    void onDisableServoClicked();           // 失能
    void onStopClicked();                   // 立即停止
    void onClearAlarmClicked();             // 清除报警
    void onSetDOClicked(int bank, int bit); // DO 切换
    void onSetAOClicked(int channel);       // AO 设置

    // 50ms 状态刷新定时器
    void onStatusTimer();                   // 刷新轴状态+IO状态+安全状态

private:
    DeviceList* m_devices;
    StationList* m_stations;

    // 当前选中的工站和轴
    QString m_currentStation;
    QString m_currentAxis;
    ServoAxis* m_selectedAxis = nullptr;    // 当前选中的轴对象

    // UI 控件
    QComboBox* m_stationCombo;
    QListWidget* m_axisList;
    QGroupBox* m_axisStatusGroup;
    QGroupBox* m_jogGroup;
    QGroupBox* m_moveGroup;
    QGroupBox* m_ioGroup;

    // JOG 按钮（需要支持 pressAndHold）
    QPushButton* m_jogPlusBtn;
    QPushButton* m_jogMinusBtn;

    // 状态刷新定时器（50ms）
    QTimer* m_statusTimer;

    // 安全检查
    bool checkSafety();                     // 检查安全条件
    bool isSafeToMove();                    // 是否允许手动运动
    void updateSafetyBar();                 // 更新安全状态栏

    // 更新UI
    void updateAxisStatus();                // 刷新轴状态显示
    void updateIOStatus();                  // 刷新IO状态显示
    void updateStationInfo();               // 刷新工站信息

    // 辅助
    QString formatAxisState(int stateWord); // 状态字→可读字符串
    QString colorForStatus(bool ok);        // 状态颜色
};
```

### 11.3 工站-轴映射机制

```json
// station-config.json 中的工站轴映射
{
  "stations": [
    {
      "name": "DieBonder",
      "displayName": "固晶工站",
      "type": "die_bonder",
      "axes": [
        {
          "name": "PickAxis",
          "displayName": "拾取轴",
          "axisId": 0,
          "softLimitMin": -200.0,
          "softLimitMax": 200.0,
          "defaultSpeed": 100.0,
          "jogSpeed": 50.0,
          "jogStep": 5.0,
          "unit": "mm"
        },
        {
          "name": "BondAxis",
          "displayName": "贴装轴",
          "axisId": 1,
          "softLimitMin": -100.0,
          "softLimitMax": 100.0,
          "defaultSpeed": 80.0,
          "jogSpeed": 40.0,
          "jogStep": 2.0,
          "unit": "mm"
        }
      ],
      "digitalInputs": [
        { "name": "PickSensor",  "bank": 0, "bit": 0, "description": "拾取位传感器" },
        { "name": "BondSensor",  "bank": 0, "bit": 1, "description": "贴装位传感器" },
        { "name": "EStop",       "bank": 0, "bit": 2, "description": "急停信号" },
        { "name": "DoorSensor",  "bank": 0, "bit": 3, "description": "安全门" }
      ],
      "digitalOutputs": [
        { "name": "PickVacuum",  "bank": 0, "bit": 0, "description": "拾取真空" },
        { "name": "BondVacuum",  "bank": 0, "bit": 1, "description": "贴装真空" },
        { "name": "UVLight",     "bank": 0, "bit": 2, "description": "UV固化灯" },
        { "name": "Conveyor",    "bank": 0, "bit": 3, "description": "传送带" }
      ],
      "analogInputs": [
        { "name": "BondForce",   "channel": 0, "unit": "N",   "scale": 1.0 },
        { "name": "Temperature", "channel": 1, "unit": "°C",  "scale": 1.0 }
      ],
      "analogOutputs": [
        { "name": "Pressure",    "channel": 0, "unit": "MPa", "scale": 1.0 }
      ]
    },
    {
      "name": "SMTStation",
      "displayName": "SMT贴片",
      "type": "smt",
      "axes": [
        { "name": "XAxis", "displayName": "X轴", "axisId": 2, ... },
        { "name": "YAxis", "displayName": "Y轴", "axisId": 3, ... },
        { "name": "ZAxis", "displayName": "Z轴", "axisId": 4, ... }
      ],
      ...
    }
  ]
}
```

### 11.4 安全联锁机制

```
手动调试必须满足全部安全条件才能执行运动：

  checkSafety() 检查清单：
    ✅ 系统模式 = Manual（非 Auto/Execute）
    ✅ 急停信号 = 未触发
    ✅ 安全门 = 已关闭
    ✅ 无活跃报警（或已确认）
    ✅ 目标位置在软限位范围内
    ✅ 选中轴已使能（或正在使能）

  任一条件不满足：
    → 按钮变灰不可点击
    → 状态栏红色提示具体原因
    → 操作被拒绝

  JOG 额外安全：
    → 速度限制为 jogSpeed（不可超过配置值）
    → 松开按钮立即停止（pressure-release 安全机制）
    → 到达软限位自动停止

  绝对/相对移动安全：
    → 目标位置必须在 [softLimitMin, softLimitMax] 范围内
    → 超出范围时显示警告并拒绝执行
    → 执行时显示进度条（当前位置→目标位置）
```

### 11.5 JOG（点动）实现

```cpp
// JOG 按钮使用 pressAndHold 机制
// 按下不放 → 持续移动；松开 → 立即停止

void ManualDebugPanel::onJogPlusPressed() {
    if (!checkSafety()) return;

    double jogSpeed = m_axisConfig.jogSpeed;
    emit jogStartRequested(m_currentAxis, +1, jogSpeed);
    // → CommandRouter → MotionBridge.jogStart(axis, +1, speed)
    // → IOMap 输出速度设定值
    // → 硬件持续运动直到 jogStop 信号
}

void ManualDebugPanel::onJogPlusReleased() {
    emit jogStopRequested(m_currentAxis);
    // → MotionBridge.jogStop(axis)
    // → IOMap 输出速度 = 0
    // → 硬件减速停止
}

// QPushButton pressAndHold 配置：
//   m_jogPlusBtn->setAutoRepeat(true);
//   m_jogPlusBtn->setAutoRepeatDelay(0);      // 立即响应
//   m_jogPlusBtn->setAutoRepeatInterval(10);  // 10ms 检查
//   连接 pressed() → onJogPlusPressed
//   连接 released() → onJogPlusReleased
```

### 11.6 与全框架的集成

```
数据流：
  ManualDebugPanel
    → emit moveAbsoluteRequested("BondAxis", 50.0, 80.0)
    → CommandRouter.dispatch("MoveAbsolute", params)
    → MotionBridge.moveToPosition("BondAxis", 50.0, 80.0)
    → IOMap.axisOutput[1].targetPos = 50.0
    → Driver.exchangeOutput()
    → 硬件执行

状态刷新：
  onStatusTimer() (50ms)
    → m_selectedAxis->actualPosition()   // 读 IOMap（纳秒级）
    → m_selectedAxis->actualVelocity()
    → m_selectedAxis->statusWord()
    → m_selectedAxis->followingError()
    → m_ioMap->readDI(bank, bit)
    → 更新 UI 控件文本和颜色

安全模式：
  → SystemState 必须 == Manual
  → 如果切换到 Auto → ManualDebugPanel 所有控件禁用
  → 切回 Manual → 重新使能
```
