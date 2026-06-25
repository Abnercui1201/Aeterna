# 统一插件架构设计

> 目标：一套插件框架，支持 HAL 硬件抽象和业务逻辑热更新

---

## 一、插件分类

| 类别 | 加载时机 | 更新频率 | 示例 |
|------|----------|----------|------|
| **HAL插件** | 启动时选择 | 几乎不变 | Simulation, IMC, Leadshine |
| **Business插件** | 运行时动态 | 高频更新 | ProcessLogic, StationLogic |
| **Algorithm插件** | 运行时可选 | 中频更新 | Vision, CustomAlgo |

---

## 二、统一插件接口

### 2.1 核心接口定义

```cpp
// 统一插件接口
class IPlugin : public QObject {
    Q_OBJECT
public:
    virtual ~IPlugin() = default;
    
    // 基本信息
    virtual QString pluginId() const = 0;
    virtual QString pluginName() const = 0;
    virtual QString version() const = 0;
    virtual QString description() const = 0;
    
    // 插件类型
    enum PluginType { 
        HardwareAbstraction,  // HAL硬件抽象
        BusinessLogic,         // 业务逻辑
        Algorithm,             // 算法插件
        Utility                // 工具类
    };
    virtual PluginType type() const = 0;
    
    // 生命周期
    virtual bool initialize(const PluginContext& ctx) = 0;
    virtual bool start() = 0;
    virtual void stop() = 0;
    virtual void shutdown() = 0;
    
    // 热更新支持
    virtual bool canHotReload() const { return false; }
    virtual bool hotReload() { return false; }
    
    // 依赖声明
    virtual QStringList dependencies() const { return {}; }
};

// 插件上下文（运行环境）
class PluginContext {
public:
    ServiceBus* serviceBus;      // 服务总线
    TagEngine* tagEngine;        // 标签引擎
    ConfigManager* config;       // 配置管理
    
    // HAL插件特有
    ICardManager* cardManager;   // 卡管理器
    
    // 业务插件特有
    StatePersistenceService* statePersistence;  // 状态持久化
};
```

### 2.2 HAL插件接口

```cpp
// 硬件抽象层插件接口
class IHALPlugin : public IPlugin {
    Q_OBJECT
public:
    PluginType type() const override { return HardwareAbstraction; }
    
    // 设备管理
    virtual bool openDevice() = 0;
    virtual void closeDevice() = 0;
    virtual bool isDeviceOpen() const = 0;
    
    // 获取设备接口
    virtual IAxis* getAxis(int axisId) = 0;
    virtual IDigitalIO* getDigitalIO(int cardId) = 0;
    virtual ICrdChannel* getCrdChannel(int channelId) = 0;
    
    // 设备信息
    virtual QString deviceModel() const = 0;
    virtual QString deviceVendor() const = 0;
};

// 运动轴接口
class IAxis {
public:
    virtual ~IAxis() = default;
    
    virtual bool servoOn() = 0;
    virtual bool servoOff() = 0;
    virtual bool isServoOn() const = 0;
    
    virtual bool home() = 0;
    virtual bool isHomed() const = 0;
    
    virtual bool moveAbs(double position, double speed) = 0;
    virtual bool moveRel(double distance, double speed) = 0;
    virtual bool stop() = 0;
    virtual bool emergencyStop() = 0;
    
    virtual double getPosition() const = 0;
    virtual double getSpeed() const = 0;
    virtual bool isMoving() const = 0;
    virtual bool isArrived() const = 0;
    
    virtual AxisState getState() const = 0;
};

// 数字IO接口
class IDigitalIO {
public:
    virtual ~IDigitalIO() = default;
    
    virtual bool getDi(int channel) const = 0;
    virtual bool getDo(int channel) const = 0;
    virtual void setDo(int channel, bool value) = 0;
    virtual void setDoBitMask(int mask, int value) = 0;
    
    virtual int getDiAll() const = 0;
    virtual int getDoAll() const = 0;
};

// 插补通道接口
class ICrdChannel {
public:
    virtual ~ICrdChannel() = default;
    
    virtual bool lineMove(double x, double y, double z, double speed) = 0;
    virtual bool arcMove(double cx, double cy, double startAngle, double endAngle) = 0;
    
    virtual bool waitInPosition(double tolerance = 0.01) = 0;
    virtual bool waitDi(int channel, bool level, int timeoutMs = -1) = 0;
    virtual bool waitDo(int channel, bool level, int timeoutMs = -1) = 0;
    
    virtual bool isInPosition() const = 0;
    virtual bool isMotionDone() const = 0;
};
```

### 2.3 业务逻辑插件接口

```cpp
// 业务逻辑插件接口
class IBusinessPlugin : public IPlugin {
    Q_OBJECT
public:
    PluginType type() const override { return BusinessLogic; }
    
    // 业务入口
    virtual bool execute() = 0;
    virtual void abort() = 0;
    virtual bool isRunning() const = 0;
    
    // 状态持久化
    virtual bool canHotReload() const override { return true; }
    virtual bool hotReload() override;
    
    // 状态保存/恢复
    virtual QVariantMap saveState() const = 0;
    virtual bool loadState(const QVariantMap& state) = 0;
    
    // 配置更新
    virtual void onConfigChanged(const QString& key, const QVariant& value) = 0;
};
```

---

## 三、插件管理器

### 3.1 类设计

```mermaid
classDiagram
    class PluginManager {
        <<singleton>>
        -m_plugins: Map~id, PluginInfo~
        -m_loadedLibs: Map~id, QLibrary*~
        -m_context: PluginContext
        
        +initialize() bool
        +loadPlugin(path) bool
        +unloadPlugin(id) bool
        +reloadPlugin(id) bool
        +getPlugin(id) IPlugin*
        +listPlugins(type) QStringList
        
        +registerService(service) void
        +getService(name) IService*
        
        +signals: pluginLoaded, pluginUnloaded, pluginReloaded, pluginError
    }
    
    class PluginInfo {
        +descriptor: PluginDescriptor
        +instance: IPlugin*
        +library: QLibrary*
        +state: PluginState
        +backupPath: QString
    }
    
    class PluginDescriptor {
        +id: QString
        +name: QString
        +version: QString
        +type: PluginType
        +dependencies: QStringList
        +filePath: QString
        +checksum: QString
    }
    
    class PluginContext {
        +serviceBus: ServiceBus*
        +tagEngine: TagEngine*
        +cardManager: ICardManager*
        +statePersistence: StatePersistenceService*
    }
    
    class PluginState {
        <<enumeration>>
        Loaded
        Initialized
        Running
        Stopped
        Error
    }
    
    PluginManager *-- PluginInfo
    PluginManager *-- PluginContext
    PluginInfo *-- PluginDescriptor
    PluginInfo --> PluginState
```

### 3.2 核心实现

```cpp
// PluginManager.h
class PluginManager : public QObject, public IService {
    Q_OBJECT
public:
    static PluginManager& instance();
    
    QString serviceName() const override { return "PluginManager"; }
    QStringList dependencies() const override { return {"ServiceBus", "TagEngine"}; }
    
    // 初始化
    bool initialize() override;
    bool start() override;
    void stop() override;
    void destroy() override;
    
    // 插件加载
    bool loadPlugin(const QString& filePath);
    bool loadHALPlugin(const QString& pluginType);  // 加载硬件插件
    bool loadBusinessPlugin(const QString& filePath); // 加载业务插件
    
    // 插件卸载
    bool unloadPlugin(const QString& pluginId);
    
    // 插件重载（热更新）
    bool reloadPlugin(const QString& pluginId);
    bool reloadBusinessPlugin(const QString& pluginId);
    
    // 插件查询
    IPlugin* getPlugin(const QString& pluginId);
    template<typename T>
    T* getPlugin(const QString& pluginId);
    
    QStringList listPlugins(IHALPlugin::PluginType type = IHALPlugin::PluginType::Utility);
    
    // 服务注册
    void registerService(const QString& name, IService* service);
    IService* getService(const QString& name);
    
signals:
    void pluginLoaded(const QString& pluginId);
    void pluginUnloaded(const QString& pluginId);
    void pluginReloaded(const QString& pluginId);
    void pluginError(const QString& pluginId, const QString& error);
    
private:
    PluginManager() = default;
    Q_DISABLE_COPY(PluginManager)
    
    bool loadLibrary(const QString& path);
    bool unloadLibrary(const QString& pluginId);
    
    bool backupPlugin(const QString& pluginId);
    bool restorePlugin(const QString& pluginId);
    
    QMap<QString, PluginInfo> m_plugins;
    QMap<QString, QLibrary*> m_libraries;
    PluginContext m_context;
};
```

### 3.3 插件注册宏

```cpp
// 插件导出宏
#define PLUGIN_EXPORT(PluginClass) \
    extern "C" Q_DECL_EXPORT IPlugin* createPlugin() { \
        return new PluginClass(); \
    }

// HAL插件导出
#define HAL_PLUGIN_EXPORT(PluginClass) \
    extern "C" Q_DECL_EXPORT IHALPlugin* createHALPlugin() { \
        return new PluginClass(); \
    }

// 业务插件导出
#define BUSINESS_PLUGIN_EXPORT(PluginClass) \
    extern "C" Q_DECL_EXPORT IBusinessPlugin* createBusinessPlugin() { \
        return new PluginClass(); \
    }
```

---

## 四、HAL插件实现

### 4.1 仿真插件

```cpp
// SimulationHardware.h
class SimulationAxis : public IAxis {
    Q_OBJECT
public:
    explicit SimulationAxis(int axisId);
    
    bool servoOn() override;
    bool servoOff() override;
    bool isServoOn() const override { return m_servoOn; }
    
    bool home() override;
    bool isHomed() const override { return m_homed; }
    
    bool moveAbs(double position, double speed) override;
    bool moveRel(double distance, double speed) override;
    bool stop() override;
    bool emergencyStop() override;
    
    double getPosition() const override;
    double getSpeed() const override;
    bool isMoving() const override;
    bool isArrived() const override;
    
    AxisState getState() const override;
    
private:
    int m_axisId;
    bool m_servoOn = false;
    bool m_homed = false;
    double m_position = 0.0;
    double m_targetPosition = 0.0;
    double m_speed = 0.0;
    AxisState m_state = AxisState::Idle;
};

class SimulationHardwarePlugin : public QObject, public IHALPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "com.aeterna.simulation" FILE "simulation.json")
    Q_INTERFACES(IHALPlugin)
public:
    QString pluginId() const override { return "simulation"; }
    QString pluginName() const override { return "Simulation Hardware"; }
    QString version() const override { return "1.0.0"; }
    QString description() const override { return "Simulated hardware for development"; }
    PluginType type() const override { return HardwareAbstraction; }
    
    bool initialize(const PluginContext& ctx) override;
    bool start() override;
    void stop() override;
    void shutdown() override;
    
    bool openDevice() override;
    void closeDevice() override;
    bool isDeviceOpen() const override { return m_deviceOpen; }
    
    IAxis* getAxis(int axisId) override;
    IDigitalIO* getDigitalIO(int cardId) override;
    ICrdChannel* getCrdChannel(int channelId) override;
    
    QString deviceModel() const override { return "Simulation"; }
    QString deviceVendor() const override { return "Aeterna"; }
    
private:
    QMap<int, SimulationAxis*> m_axes;
    QMap<int, IDigitalIO*> m_dios;
    QMap<int, ICrdChannel*> m_channels;
    bool m_deviceOpen = false;
};

HAL_PLUGIN_EXPORT(SimulationHardwarePlugin)
```

### 4.2 汇川IMC插件

```cpp
// ImcHardware.h
class ImcAxis : public IAxis {
    Q_OBJECT
public:
    explicit ImcAxis(int axisId, void* imcHandle);
    
    bool servoOn() override;
    bool servoOff() override;
    bool isServoOn() const override;
    
    bool home() override;
    bool isHomed() const override;
    
    bool moveAbs(double position, double speed) override;
    bool moveRel(double distance, double speed) override;
    bool stop() override;
    bool emergencyStop() override;
    
    double getPosition() const override;
    double getSpeed() const override;
    bool isMoving() const override;
    bool isArrived() const override;
    
    AxisState getState() const override;
    
private:
    int m_axisId;
    void* m_imcHandle;
};

class ImcHardwarePlugin : public QObject, public IHALPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "com.aeterna.imc" FILE "imc.json")
    Q_INTERFACES(IHALPlugin)
public:
    QString pluginId() const override { return "imc"; }
    QString pluginName() const override { return "IMC Hardware"; }
    QString version() const override { return "1.0.0"; }
    QString description() const override { return "Huichuan IMC60G Motion Controller"; }
    PluginType type() const override { return HardwareAbstraction; }
    
    bool initialize(const PluginContext& ctx) override;
    bool start() override;
    void stop() override;
    void shutdown() override;
    
    bool openDevice() override;
    void closeDevice() override;
    bool isDeviceOpen() const override;
    
    IAxis* getAxis(int axisId) override;
    IDigitalIO* getDigitalIO(int cardId) override;
    ICrdChannel* getCrdChannel(int channelId) override;
    
    QString deviceModel() const override { return "IMC60G"; }
    QString deviceVendor() const override { return "Huichuan"; }
    
private:
    void* m_imcHandle = nullptr;
    QMap<int, ImcAxis*> m_axes;
    QMap<int, IDigitalIO*> m_dios;
    QMap<int, ICrdChannel*> m_channels;
};

HAL_PLUGIN_EXPORT(ImcHardwarePlugin)
```

---

## 五、业务插件实现

### 5.1 工艺逻辑插件

```cpp
// ProcessLogicPlugin.h
class ProcessLogicPlugin : public QObject, public IBusinessPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "com.aeterna.process" FILE "process.json")
    Q_INTERFACES(IBusinessPlugin)
public:
    QString pluginId() const override { return "process_logic"; }
    QString pluginName() const override { return "Process Logic"; }
    QString version() const override { return "1.0.0"; }
    QString description() const override { return "Core process logic plugin"; }
    PluginType type() const override { return BusinessLogic; }
    
    bool canHotReload() const override { return true; }
    
    QStringList dependencies() const override { 
        return {"ServiceBus", "TagEngine", "MotionBridge"}; 
    }
    
    bool initialize(const PluginContext& ctx) override;
    bool start() override;
    void stop() override;
    void shutdown() override;
    
    bool execute() override;
    void abort() override;
    bool isRunning() const override;
    
    QVariantMap saveState() const override;
    bool loadState(const QVariantMap& state) override;
    
    void onConfigChanged(const QString& key, const QVariant& value) override;
    
public slots:
    void onStepCompleted(int stepId);
    void onErrorOccurred(int errorCode);
    
signals:
    void stepStarted(int stepId);
    void stepCompleted(int stepId);
    void processCompleted(bool success);
    void errorOccurred(int errorCode, const QString& message);
    
private:
    ProcessContext* m_context = nullptr;
    bool m_running = false;
    int m_currentStep = 0;
};

BUSINESS_PLUGIN_EXPORT(ProcessLogicPlugin)
```

### 5.2 工位逻辑插件

```cpp
// StationLogicPlugin.h
class StationLogicPlugin : public QObject, public IBusinessPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "com.aeterna.station" FILE "station.json")
    Q_INTERFACES(IBusinessPlugin)
public:
    QString pluginId() const override { return "station_logic"; }
    QString pluginName() const override { return "Station Logic"; }
    QString version() const override { return "1.0.0"; }
    QString description() const override { return "Station orchestration logic"; }
    PluginType type() const override { return BusinessLogic; }
    
    bool canHotReload() const override { return true; }
    
    bool initialize(const PluginContext& ctx) override;
    bool start() override;
    void stop() override;
    void shutdown() override;
    
    bool execute() override;
    void abort() override;
    bool isRunning() const override;
    
    QVariantMap saveState() const override;
    bool loadState(const QVariantMap& state) override;
    
private:
    StationOrchestrator* m_orchestrator = nullptr;
};
```

---

## 六、热更新流程

### 6.1 插件热更新时序

```mermaid
sequenceDiagram
    participant User as 用户
    participant Manager as PluginManager
    participant Backup as 备份系统
    participant OldPlugin as 旧插件
    participant NewPlugin as 新插件
    
    User->>Manager: reloadPlugin("process_logic")
    Manager->>Manager: 查找插件信息
    Manager->>Backup: createBackup()
    Backup-->>Manager: backupPath
    Manager->>OldPlugin: stop()
    OldPlugin-->>Manager: OK
    Manager->>Manager: 备份当前状态
    alt 业务插件热更新
        Manager->>OldPlugin: saveState()
        OldPlugin-->>Manager: stateData
        Manager->>Manager: 准备新插件
    end
    Manager->>Manager: unloadLibrary()
    Manager->>Manager: loadLibrary(newPath)
    Manager->>NewPlugin: create instance
    Manager->>NewPlugin: initialize(ctx)
    alt 初始化成功
        Manager->>NewPlugin: start()
        NewPlugin-->>Manager: OK
        alt 业务插件
            Manager->>NewPlugin: loadState(savedState)
            NewPlugin-->>Manager: OK
        end
        Manager->>Backup: cleanupOldBackup()
        Manager-->>User: emit pluginReloaded()
    else 初始化失败
        Manager->>Backup: restoreBackup()
        Backup-->>Manager: OK
        Manager->>OldPlugin: restart()
        Manager-->>User: emit pluginError()
    end
```

### 6.2 HAL插件切换

```mermaid
sequenceDiagram
    participant User as 用户
    participant Manager as PluginManager
    participant Motion as MotionBridge
    participant OldHAL as 旧HAL插件
    participant NewHAL as 新HAL插件
    
    User->>Manager: switchHALPlugin("imc")
    Manager->>Motion: pause()
    Motion-->>Manager: OK
    Manager->>OldHAL: stop()
    OldHAL-->>Manager: OK
    Manager->>OldHAL: closeDevice()
    OldHAL-->>Manager: OK
    Manager->>Manager: unloadLibrary()
    Manager->>Manager: loadLibrary(imc.so)
    Manager->>NewHAL: openDevice()
    NewHAL-->>Manager: OK
    Manager->>NewHAL: initialize()
    NewHAL-->>Manager: OK
    Manager->>Motion: rebind(NewHAL)
    Motion-->>Manager: OK
    Manager-->>User: emit HALPluginSwitched()
```

---

## 七、插件配置文件

### 7.1 simulation.json

```json
{
    "id": "simulation",
    "name": "Simulation Hardware",
    "version": "1.0.0",
    "type": "HardwareAbstraction",
    "vendor": "Aeterna",
    "description": "Simulated hardware for development and testing",
    "dependencies": [],
    "config": {
        "axisCount": 8,
        "dioCount": 32,
        "channelCount": 4,
        "simulationSpeed": 1.0
    }
}
```

### 7.2 process.json

```json
{
    "id": "process_logic",
    "name": "Process Logic",
    "version": "1.0.0",
    "type": "BusinessLogic",
    "vendor": "Aeterna",
    "description": "Core process execution logic",
    "dependencies": ["ServiceBus", "TagEngine", "MotionBridge"],
    "config": {
        "enableHotReload": true,
        "statePersistence": true,
        "autoSaveInterval": 10000
    }
}
```

---

## 八、目录结构

```
rewrite/
├── framework/
│   └── kernel/
│       ├── IService.h
│       ├── ServiceBus.h
│       ├── TagEngine.h
│       ├── PluginManager.h        // 新增：统一插件管理器
│       ├── PluginContext.h       // 新增：插件上下文
│       ├── IPlugin.h             // 新增：统一插件接口
│       ├── IHALPlugin.h          // 新增：HAL插件接口
│       └── IBusinessPlugin.h    // 新增：业务插件接口
│
├── hal/
│   ├── plugins/                   // HAL插件目录
│   │   ├── simulation/
│   │   │   ├── SimulationHardware.h
│   │   │   ├── SimulationHardware.json
│   │   │   └── SimulationHardware.dll
│   │   ├── imc/
│   │   │   ├── ImcHardware.h
│   │   │   ├── ImcHardware.json
│   │   │   └── ImcHardware.dll
│   │   ├── leadshine_pulse/
│   │   │   └── LeadshinePulseHardware.dll
│   │   └── leadshine_ecat/
│   │       └── LeadshineEcatHardware.dll
│   └── IHwInterface.h           // 保持兼容
│
├── business/
│   ├── plugins/                  // 业务插件目录
│   │   ├── process_logic/
│   │   │   ├── ProcessLogicPlugin.h
│   │   │   ├── ProcessLogicPlugin.json
│   │   │   └── ProcessLogic.dll
│   │   └── station_logic/
│   │       └── StationLogic.dll
│   └── templates/               // 插件模板
│       ├── PluginTemplate/
│       └── BusinessPluginTemplate/
│
├── core/
│   └── types/
│       └── FlowTypes.h
│
├── ui/
│   └── MainWindow.h
│
├── main.cpp
└── Aeterna.pro
```

---

## 九、使用示例

### 9.1 启动时加载HAL插件

```cpp
// Application.cpp
bool Application::initializeHAL() {
    auto& manager = PluginManager::instance();
    
    // 从配置读取要加载的HAL插件
    QString halPlugin = m_config->value("hal.plugin", "simulation").toString();
    
    // 加载HAL插件
    if (!manager.loadHALPlugin(halPlugin)) {
        qFatal("Failed to load HAL plugin: %s", qPrintable(halPlugin));
        return false;
    }
    
    // 获取卡管理器
    auto cardManager = manager.getPlugin<ICardManager>("cardManager");
    if (!cardManager) {
        qFatal("Failed to get CardManager");
        return false;
    }
    
    // 打开设备
    if (!cardManager->openCard()) {
        qFatal("Failed to open hardware device");
        return false;
    }
    
    return true;
}
```

### 9.2 运行时热更新业务插件

```cpp
// 热更新工艺逻辑
void MainWindow::onReloadProcessPlugin() {
    QString newPluginPath = QFileDialog::getOpenFileName(
        this, 
        "选择工艺逻辑插件",
        "business/plugins",
        "DLL Files (*.dll)"
    );
    
    if (newPluginPath.isEmpty()) return;
    
    auto& manager = PluginManager::instance();
    
    // 保存当前状态
    manager.savePluginState("process_logic");
    
    // 热更新
    if (manager.reloadBusinessPlugin("process_logic", newPluginPath)) {
        QMessageBox::information(this, "成功", "工艺逻辑已更新");
    } else {
        QMessageBox::warning(this, "失败", "更新失败，已回滚");
    }
}
```

---

## 十、总结

### 10.1 统一插件架构优势

| 特性 | 说明 |
|------|------|
| **统一接口** | 一套接口管理所有类型插件 |
| **分类加载** | HAL插件启动时选择，业务插件运行时动态 |
| **热更新** | 业务插件支持运行时更新 |
| **状态保持** | 热更新时保存/恢复状态 |
| **故障回滚** | 更新失败自动回滚 |
| **依赖管理** | 自动解析和处理插件依赖 |

### 10.2 下一步工作

| 任务 | 描述 |
|------|------|
| 完善PluginManager实现 | 核心加载/卸载/重载逻辑 |
| 实现HAL插件接口 | 统一的IHALPlugin |
| 实现仿真插件 | SimulationHardwarePlugin |
| 实现汇川插件 | ImcHardwarePlugin |
| 实现业务插件接口 | IBusinessPlugin |
| 实现状态持久化集成 | 热更新时的状态保存/恢复 |
| 添加UI支持 | 插件管理界面 |

这套统一插件架构将支持您：
- ✅ 一个框架管理所有插件
- ✅ HAL硬件抽象层插件化
- ✅ 业务逻辑支持热更新
- ✅ 更新失败自动回滚
- ✅ 重启后自动恢复状态
