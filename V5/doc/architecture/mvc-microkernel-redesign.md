# Aeterna v2 — MVC 与微内核重设计方案

## 一、问题根因（一句话总结）

> **BaseModel 的 QMap<QString,QVariant> 不适合工业强类型数据，BaseView 的 bindData 绑定不了条件样式，BaseController 的 handleAction("start") 不如 onStart() 安全，ServiceBus 只是个全局 map 不是总线——框架是后套的壳，不是先设计的骨。**

---

## 二、MVC 重设计

### 2.1 设计原则

| 原则 | 说明 | 反面教材（旧代码） |
|------|------|-------------------|
| **Model 是唯一数据源** | View 和 Controller 不持有数据副本 | StationModel 同时维护 m_currentState 和 m_data["packMLState"] |
| **Model 发信号，View 听信号** | View 不轮询 Model | StationController 用 100ms timer 轮询 Executor |
| **Controller 是唯一命令入口** | 所有 UI 操作必须经过 Controller | MainWindow 直接调用 m_executor->startAll() |
| **类型安全优于通用性** | 不用 QVariant 传业务数据 | BaseModel::m_data 是 QMap<QString,QVariant> |
| **MVCManager 自动连线** | 注册即连接，无需手动 connect | connectMVC() 只设指针不连线 |

### 2.2 新 MVC 架构

```
┌─────────────────────────────────────────────────────────┐
│                    MVCManager                            │
│  registerMVC("Station", model, view, controller)        │
│  → 自动创建信号槽连接（基于约定优于配置）                  │
│  → 管理 MVC 三元组生命周期                                │
│  → 支持多工位多实例（"Station_Unload", "Station_Wind"）  │
└─────────────────────────────────────────────────────────┘

┌──────────────┐    signal     ┌──────────────┐    direct call    ┌──────────────┐
│   View       │──────────────→│  Controller  │──────────────────→│   Model      │
│              │               │              │                   │              │
│ 显示数据     │  userAction() │ 处理命令     │  setXxx()         │ 持有数据     │
│ 触发操作     │               │ 校验权限     │                   │ 发出通知     │
│              │               │ 调用核心层   │                   │              │
└──────┬───────┘               └──────────────┘                   └──────┬───────┘
       │                                                                │
       │                      signal: xxxChanged()                      │
       └────────────────────────────────────────────────────────────────┘
                     View 订阅 Model 的变更信号
```

### 2.3 BaseModel 重设计

**旧设计问题**：`QMap<QString, QVariant> m_data` 无类型安全

**新设计**：BaseModel 不持有通用数据容器，只定义变更通知协议

```cpp
// framework/mvc/BaseModel.h
class BaseModel : public QObject {
    Q_OBJECT
public:
    explicit BaseModel(const QString& name, QObject* parent = nullptr);
    virtual ~BaseModel() = default;

    QString name() const;

    // 变更通知协议 — 子类在 setter 中调用
    void notifyDataChanged(const QString& key, const QVariant& oldValue, const QVariant& newValue);

signals:
    // 通用数据变更信号（用于 MVCManager 自动连线）
    void dataChanged(const QString& key, const QVariant& oldValue, const QVariant& newValue);

    // 便捷信号（用于 View 直接订阅特定变更）
    void stateChanged();
    void errorOccurred(const QString& error);

private:
    QString m_name;
};
```

**关键改变**：
- **删除 `m_data`** — 不再有通用键值存储，子类用自有强类型成员变量
- **`notifyDataChanged()` 替代 `setData()`** — 子类在 setter 中调用，只负责发信号，不存数据
- **`dataChanged(key, old, new)` 信号** — MVCManager 可据此自动连线

### 2.4 StationModel 重设计

**旧设计问题**：同时维护 m_currentState 和 m_data["packMLState"] 两套数据

**新设计**：只有一套强类型数据

```cpp
// ui/models/StationModel.h
class StationModel : public BaseModel {
    Q_OBJECT
public:
    explicit StationModel(const QString& stationName, QObject* parent = nullptr);

    // 强类型 getter
    PackMLState packMLState() const { return m_packMLState; }
    bool isAxisReady() const { return m_axisReady; }
    bool isEnabled() const { return m_enabled; }
    int alarmCode() const { return m_alarmCode; }
    int currentStepIndex() const { return m_currentStepIndex; }
    QString currentStepName() const { return m_currentStepName; }
    QString flowName() const { return m_flowName; }
    double axisPosition(int axisId) const;
    double axisVelocity(int axisId) const;

    // 强类型 setter — 通知变更
    void setPackMLState(PackMLState state) {
        if (m_packMLState == state) return;
        PackMLState old = m_packMLState;
        m_packMLState = state;
        notifyDataChanged("packMLState", static_cast<int>(old), static_cast<int>(state));
        emit packMLStateChanged(old, state);
    }

    void setAxisReady(bool ready) {
        if (m_axisReady == ready) return;
        m_axisReady = ready;
        notifyDataChanged("axisReady", !ready, ready);
        emit axisReadyChanged(ready);
    }

    // ... 其他 setter 同理

signals:
    void packMLStateChanged(PackMLState oldState, PackMLState newState);
    void axisReadyChanged(bool ready);
    void enabledChanged(bool enabled);
    void alarmChanged(int code, const QString& msg);
    void stepChanged(int index, const QString& name);
    void paramValueChanged(const QString& name, const QVariant& value);
    void axisStateChanged(int axisId, double pos, double vel);

private:
    // 唯一数据源 — 无 m_data 影子副本
    PackMLState m_packMLState = PackMLState::Undefined;
    bool m_axisReady = false;
    bool m_enabled = false;
    int m_alarmCode = 0;
    QString m_alarmMessage;
    int m_currentStepIndex = -1;
    QString m_currentStepName;
    QString m_flowName;
    QMap<int, double> m_axisPositions;
    QMap<int, double> m_axisVelocities;
};
```

**关键改变**：
- **删除 `setData()` 调用** — 不再写入 m_data 影子副本
- **setter 中直接发特定信号** — `packMLStateChanged` 而非通用 `dataChanged`
- **同时调用 `notifyDataChanged()`** — 供 MVCManager 通用连线使用

### 2.5 BaseView 重设计

**旧设计问题**：`bindData(key, widget, property)` 只能绑简单属性，无法处理条件样式

**新设计**：删除 bindData，改为纯虚 `updateView()` + Model 信号订阅

```cpp
// framework/mvc/BaseView.h
class BaseView : public QWidget {
    Q_OBJECT
public:
    explicit BaseView(QWidget* parent = nullptr);
    virtual ~BaseView() = default;

    void setModel(BaseModel* model);
    BaseModel* model() const;

    void setController(BaseController* controller);
    BaseController* controller() const;

    // 子类必须实现 — 从 Model 读取数据并更新 UI
    virtual void updateView() = 0;

protected:
    // 便捷方法 — 子类在 updateView() 中调用
    void subscribeModel(BaseModel* model);

private slots:
    void onModelDataChanged(const QString& key, const QVariant& oldVal, const QVariant& newVal);

private:
    BaseModel* m_model = nullptr;
    BaseController* m_controller = nullptr;
};
```

**关键改变**：
- **删除 `m_dataBindings`** — 不再有属性绑定映射
- **删除 `bindData()`** — View 直接在 `updateView()` 中操作控件
- **`subscribeModel()`** — 自动连接 Model 的 `dataChanged` → `updateView()`
- **子类仍可订阅特定信号** — `connect(model, &StationModel::packMLStateChanged, ...)` 做精细更新

### 2.6 StationDashboardWidget 重设计

```cpp
// ui/views/StationDashboardWidget.h
class StationDashboardWidget : public BaseView {
    Q_OBJECT
public:
    explicit StationDashboardWidget(QWidget* parent = nullptr);

    void updateView() override;

    // 不再定义 startRequested/stopRequested 等信号
    // 改用 BaseView 的 userAction 信号

signals:
    // 用户操作 — 统一通过 userAction 发出
    // void userAction(const QString& action, const QVariantMap& params) — 继承自 BaseView

private slots:
    void onStartClicked() { emit userAction("start", {}); }
    void onStopClicked()  { emit userAction("stop", {}); }
    void onAbortClicked() { emit userAction("abort", {}); }
    void onResetClicked() { emit userAction("reset", {}); }
    void onClearAlarmClicked() { emit userAction("clearAlarm", {}); }
    void onParamValueChanged(const QString& name, const QVariant& value) {
        emit userAction("setParam", {{"name", name}, {"value", value}});
    }

private:
    void setupUI();
    StationModel* stationModel() const;

    QLabel* m_lblState = nullptr;
    QLabel* m_lblAxisReady = nullptr;
    // ...
};

// updateView 实现 — 直接从 Model 读取
void StationDashboardWidget::updateView() {
    StationModel* m = stationModel();
    if (!m) return;

    m_lblState->setText(packMLStateToString(m->packMLState()));
    m_lblAxisReady->setText(m->isAxisReady() ? "Yes" : "No");

    // 条件样式 — bindData 做不到的
    switch (m->packMLState()) {
    case PackMLState::Execute:
        m_lblState->setStyleSheet("color: green; font-weight: bold;");
        break;
    case PackMLState::Aborted:
        m_lblState->setStyleSheet("color: red; font-weight: bold;");
        break;
    default:
        m_lblState->setStyleSheet("color: black;");
    }
}
```

### 2.7 BaseController 重设计

**旧设计问题**：`handleAction("start")` 不如 `onStart()` 类型安全

**新设计**：保留特定槽函数 + 通用 userAction 分发

```cpp
// framework/mvc/BaseController.h
class BaseController : public QObject {
    Q_OBJECT
public:
    explicit BaseController(BaseModel* model, QObject* parent = nullptr);
    virtual ~BaseController() = default;

    void setModel(BaseModel* model);
    void setView(BaseView* view);
    BaseModel* model() const;
    BaseView* view() const;

    // 通用 userAction 分发入口
    // View 发出 userAction(action, params) → 此槽自动分发到 onXxx()
public slots:
    void handleUserAction(const QString& action, const QVariantMap& params);

protected:
    // 子类注册 action → slot 映射
    void registerAction(const QString& action, const char* slot);

    // 子类实现具体业务逻辑
    virtual void onActionStart() {}
    virtual void onActionStop() {}
    virtual void onActionAbort() {}
    virtual void onActionReset() {}
    virtual void onActionSetParam(const QString& name, const QVariant& value) {}

signals:
    void actionCompleted(const QString& action, bool success, const QString& error);
    void commandSent(const QString& command);

private:
    BaseModel* m_model = nullptr;
    BaseView* m_view = nullptr;
    QMap<QString, const char*> m_actionMap;
};
```

### 2.8 StationController 重设计

```cpp
// ui/controllers/StationController.h
class StationController : public BaseController {
    Q_OBJECT
public:
    explicit StationController(BaseModel* model, QObject* parent = nullptr);

    void setStationOrchestrator(StationOrchestrator* orchestrator);

protected:
    void onActionStart() override;
    void onActionStop() override;
    void onActionAbort() override;
    void onActionReset() override;
    void onActionSetParam(const QString& name, const QVariant& value) override;

private slots:
    // 订阅 Orchestrator 信号 → 更新 Model
    void onOrchestratorStateChanged(PackMLState oldState, PackMLState newState);
    void onOrchestratorStepStarted(const QString& station, int index, const QString& name);
    void onOrchestratorStepCompleted(const QString& station, int index, const QString& name);
    void onOrchestratorAlarmRaised(const QString& station, int code, const QString& msg, AlarmLevel level);

private:
    StationOrchestrator* m_orchestrator = nullptr;

    void registerActions() {
        registerAction("start", SLOT(onActionStart()));
        registerAction("stop", SLOT(onActionStop()));
        registerAction("abort", SLOT(onActionAbort()));
        registerAction("reset", SLOT(onActionReset()));
        registerAction("setParam", SLOT(onActionSetParam()));
    }
};

// StationController.cpp
StationController::StationController(BaseModel* model, QObject* parent)
    : BaseController(model, parent)
{
    registerActions();
}

void StationController::onActionStart() {
    if (!m_orchestrator) return;
    bool ok = m_orchestrator->startAll();
    emit actionCompleted("start", ok, ok ? "" : "Start failed");
}

void StationController::onOrchestratorStateChanged(PackMLState oldState, PackMLState newState) {
    StationModel* m = qobject_cast<StationModel*>(model());
    if (m) m->setPackMLState(newState);
}
```

### 2.9 MVCManager 重设计 — 自动连线

**旧设计问题**：`connectMVC()` 只设指针不连线

**新设计**：基于约定自动建立信号槽连接

```cpp
// framework/mvc/MVCManager.h
class MVCManager : public QObject {
    Q_OBJECT
public:
    static MVCManager& instance();

    // 注册 MVC 三元组 — 自动完成以下连线：
    // 1. View.setModel(model)
    // 2. Controller.setModel(model)
    // 3. Controller.setView(view)
    // 4. View.userAction → Controller.handleUserAction  （通用命令链）
    // 5. Model.dataChanged → View.updateView             （通用数据链）
    // 6. Controller.actionCompleted → View.onActionCompleted （通用结果链）
    void registerMVC(const QString& name, BaseModel* model, BaseView* view, BaseController* controller);

    // 获取已注册的 MVC 三元组
    BaseModel* model(const QString& name) const;
    BaseView* view(const QString& name) const;
    BaseController* controller(const QString& name) const;

    // 支持多工位实例
    // registerMVC("Station_Unload", unloadModel, unloadView, unloadController)
    // registerMVC("Station_Wind", windModel, windView, windController)

private:
    struct MVCTriple {
        BaseModel* model = nullptr;
        BaseView* view = nullptr;
        BaseController* controller = nullptr;
    };
    QMap<QString, MVCTriple> m_triples;
};

// MVCManager.cpp — 自动连线实现
void MVCManager::registerMVC(const QString& name,
                              BaseModel* model, BaseView* view, BaseController* controller) {
    MVCTriple triple;
    triple.model = model;
    triple.view = view;
    triple.controller = controller;
    m_triples[name] = triple;

    // 1. 设置指针
    view->setModel(model);
    controller->setModel(model);
    controller->setView(view);

    // 2. 通用命令链：View → Controller
    connect(view, &BaseView::userAction,
            controller, &BaseController::handleUserAction);

    // 3. 通用数据链：Model → View
    connect(model, &BaseModel::dataChanged,
            view, &BaseView::onModelDataChanged);

    // 4. 通用结果链：Controller → View（可选）
    connect(controller, &BaseController::actionCompleted,
            view, [view](const QString& action, bool success, const QString& error) {
                if (!success) {
                    // View 可显示错误提示
                    QMetaObject::invokeMethod(view, "showError", Qt::QueuedConnection,
                                              Q_ARG(QString, error));
                }
            });

    // 5. View 订阅 Model 的特定信号（由 View::subscribeModel 处理）
    view->subscribeModel(model);
}
```

### 2.10 MVC 数据流对比

**旧流程（绕过框架）**：
```
StationDashboardWidget.onStartClicked()
  → emit startRequested()                    // 特定信号
  → StationController.onStart()              // 特定槽
  → m_executor->startAll()                   // 直接调用
  → StationController.m_updateTimer.timeout()
  → m_executor->getState()                   // 轮询！
  → m_model->setPackMLState(state)           // 写Model
  → emit packMLStateChanged()                // 特定信号
  → StationDashboardWidget.updateView()      // 手动connect
  → m_lblState->setText(...)                 // 直接操作控件
```

**新流程（通过框架）**：
```
StationDashboardWidget.onStartClicked()
  → emit userAction("start", {})             // 通用信号
  → BaseController.handleUserAction()        // 通用分发
  → StationController.onActionStart()        // 注册的action
  → m_orchestrator->startAll()               // 调用核心层
  → Orchestrator.stateChanged(old, new)      // 核心层信号
  → StationController.onOrchestratorStateChanged()  // Controller订阅
  → m_model->setPackMLState(newState)        // 写Model
  → Model.packMLStateChanged(old, new)       // 特定信号
  → Model.dataChanged("packMLState", ...)    // 通用信号
  → BaseView.onModelDataChanged()            // 自动连线
  → StationDashboardWidget.updateView()      // 虚函数
  → m_lblState->setText(...)                 // 直接操作控件
```

---

## 三、微内核（ServiceBus）重设计

### 3.1 设计原则

| 原则 | 说明 | 反面教材（旧代码） |
|------|------|-------------------|
| **服务有生命周期** | Created → Initialized → Running → Stopping → Destroyed | ServiceBus 只管 put/remove |
| **依赖声明式** | 服务声明自己依赖哪些其他服务 | 初始化顺序靠硬编码 |
| **按序初始化** | ServiceBus 拓扑排序后按序初始化 | Application::init() 手动编排 |
| **事件驱动** | 服务可订阅其他服务的注册/状态变更事件 | 只有 ManualControlPanel 订阅 |
| **接口隔离** | 通过接口获取服务，不是直接拿 QObject* | getService<QObject*> 需要调用者知道具体类型 |

### 3.2 服务生命周期

```cpp
// framework/kernel/ServiceLifecycle.h
enum class ServiceState {
    Created,        // 对象已创建，尚未初始化
    Initializing,   // 正在初始化
    Ready,          // 初始化完成，可使用
    Running,        // 正在运行
    Stopping,       // 正在停止
    Stopped,        // 已停止
    Error           // 初始化或运行出错
};

// framework/kernel/IService.h
class IService {
public:
    virtual ~IService() = default;

    virtual QString serviceName() const = 0;
    virtual QStringList dependencies() const { return {}; }  // 声明依赖
    virtual ServiceState lifecycleState() const = 0;

    virtual bool initialize() = 0;    // Created → Ready
    virtual bool start() = 0;         // Ready → Running
    virtual bool stop() = 0;          // Running → Stopped
    virtual bool destroy() = 0;       // Stopped → Destroyed
};
```

### 3.3 ServiceBus 重设计

```cpp
// framework/kernel/ServiceBus.h
class ServiceBus : public QObject {
    Q_OBJECT
public:
    static ServiceBus& instance();

    // 注册服务（声明依赖）
    void registerService(IService* service);

    // 按依赖拓扑排序初始化所有服务
    bool initializeAll();

    // 按依赖逆序停止所有服务
    void shutdownAll();

    // 获取服务（类型安全）
    template<typename T>
    T* getService(const QString& name) const;

    // 查询服务状态
    ServiceState serviceState(const QString& name) const;
    QStringList serviceNames() const;

    // 查询依赖关系
    QStringList dependenciesOf(const QString& name) const;
    QStringList dependentsOf(const QString& name) const;  // 谁依赖我

signals:
    void serviceRegistered(const QString& name);
    void serviceStateChanged(const QString& name, ServiceState oldState, ServiceState newState);
    void serviceError(const QString& name, const QString& error);

private:
    struct ServiceEntry {
        IService* service = nullptr;
        ServiceState state = ServiceState::Created;
        QStringList dependencies;
    };
    QMap<QString, ServiceEntry> m_services;

    // 拓扑排序
    QStringList topologicalSort() const;

    // 检测循环依赖
    bool hasCircularDependency() const;
};
```

### 3.4 具体服务实现示例

```cpp
// core/station/StationOrchestrator.h — 实现 IService
class StationOrchestrator : public QObject, public IService {
    Q_OBJECT
    Q_INTERFACES(IService)
public:
    QString serviceName() const override { return "StationOrchestrator"; }

    QStringList dependencies() const override {
        return {"AlarmManager", "SystemStateMachine"};  // 声明依赖
    }

    ServiceState lifecycleState() const override { return m_lifecycleState; }

    bool initialize() override {
        // 获取依赖服务
        auto* alarmMgr = ServiceBus::instance().getService<AlarmManager>("AlarmManager");
        auto* ssm = ServiceBus::instance().getService<SystemStateMachine>("SystemStateMachine");
        if (!alarmMgr || !ssm) return false;

        m_alarmHandler.setAlarmManager(alarmMgr);
        connect(this, &StationOrchestrator::alarmRaised, ssm, &SystemStateMachine::onStationAlarm);

        m_lifecycleState = ServiceState::Ready;
        return true;
    }

    bool start() override {
        m_lifecycleState = ServiceState::Running;
        return true;
    }

    bool stop() override {
        m_lifecycleState = ServiceState::Stopped;
        return true;
    }

    bool destroy() override {
        shutdown();
        m_lifecycleState = ServiceState::Created;
        return true;
    }

private:
    ServiceState m_lifecycleState = ServiceState::Created;
};
```

### 3.5 初始化流程

```cpp
// framework/kernel/Application.cpp
bool Application::init() {
    // 1. 创建所有服务对象（Created 状态）
    ServiceBus& bus = ServiceBus::instance();
    bus.registerService(new AlarmManager(this));
    bus.registerService(new SystemStateMachine(this));
    bus.registerService(new StationOrchestrator(this));
    bus.registerService(new SimulationEngine(this));
    bus.registerService(new MotionBridge(this));
    bus.registerService(new CommandRouter(this));
    bus.registerService(new CoorSysManager(this));
    bus.registerService(new ProductionStatsService(this));

    // 2. 按依赖拓扑排序初始化
    if (!bus.initializeAll()) {
        qCritical() << "Service initialization failed!";
        return false;
    }

    // 3. 启动所有服务
    for (const QString& name : bus.serviceNames()) {
        IService* svc = bus.getService<IService>(name);
        if (svc) svc->start();
    }

    // 4. 注册 MVC 三元组
    MVCManager& mvc = MVCManager::instance();
    mvc.registerMVC("Station_Unload", unloadModel, unloadView, unloadController);
    mvc.registerMVC("Station_Wind", windModel, windView, windController);
    // ...

    return true;
}

// ServiceBus::initializeAll() 实现
bool ServiceBus::initializeAll() {
    // 1. 检测循环依赖
    if (hasCircularDependency()) {
        qCritical() << "Circular dependency detected!";
        return false;
    }

    // 2. 拓扑排序
    QStringList order = topologicalSort();
    // order = ["AlarmManager", "SystemStateMachine", "StationOrchestrator", ...]

    // 3. 按序初始化
    for (const QString& name : order) {
        ServiceEntry& entry = m_services[name];
        ServiceState oldState = entry.state;
        entry.state = ServiceState::Initializing;
        emit serviceStateChanged(name, oldState, entry.state);

        if (!entry.service->initialize()) {
            entry.state = ServiceState::Error;
            emit serviceError(name, "Initialization failed");
            return false;
        }

        entry.state = ServiceState::Ready;
        emit serviceStateChanged(name, ServiceState::Initializing, entry.state);
        emit serviceRegistered(name);
    }

    return true;
}
```

### 3.6 依赖图示例

```
AlarmManager (无依赖)
    ↑
SystemStateMachine (依赖: AlarmManager)
    ↑
StationOrchestrator (依赖: AlarmManager, SystemStateMachine)
    ↑
MotionBridge (依赖: StationOrchestrator)
    ↑
CommandRouter (依赖: StationOrchestrator, SystemStateMachine)
    ↑
ProductionStatsService (依赖: StationOrchestrator)

拓扑排序结果：
  AlarmManager → SystemStateMachine → StationOrchestrator →
  MotionBridge → CommandRouter → ProductionStatsService
```

### 3.7 事件驱动示例

```cpp
// ManualControlPanel 订阅引擎切换事件
ManualControlPanel::ManualControlPanel(QWidget* parent) : BaseView(parent) {
    connect(&ServiceBus::instance(), &ServiceBus::serviceStateChanged,
            this, [this](const QString& name, ServiceState oldState, ServiceState newState) {
        if (name == "MotionBridge" && newState == ServiceState::Ready) {
            refreshEngineReference();
        }
    });
}

// AlarmManager 错误事件广播
void AlarmManager::raiseAlarm(int code, const QString& station, const QString& detail) {
    // ...
    emit ServiceBus::instance().serviceError("AlarmManager",
        QString("Alarm %1 at %2: %3").arg(code).arg(station).arg(detail));
}
```

---

## 四、对比总结

| 维度 | 旧设计 | 新设计 |
|------|--------|--------|
| **Model 数据存储** | QMap<QString,QVariant> + 自有成员变量（双轨） | 只有自有强类型成员变量（单轨） |
| **Model 通知方式** | setData() 写影子副本 + emit 特定信号 | notifyDataChanged() 只发信号 + emit 特定信号 |
| **View 数据绑定** | bindData(key,widget,property) — 从未使用 | subscribeModel() + updateView() 虚函数 |
| **View→Controller** | 特定信号 startRequested/stopRequested | 通用 userAction(action,params) + registerAction |
| **Controller→Model** | qobject_cast 后直接调用 setter | 通过 BaseModel* 接口 + notifyDataChanged |
| **MVCManager 连线** | 只设指针，手动 connect | 自动 connect 3条通用链 + subscribeModel |
| **MVC 多实例** | 只有1组 MVC | 按工位名注册多组 |
| **ServiceBus 定位** | 全局 QMap<QString,QObject*> | 服务生命周期管理器 + 依赖排序器 |
| **服务依赖** | 无声明，靠硬编码顺序 | dependencies() 声明 + 拓扑排序 |
| **服务生命周期** | 无 | Created→Initializing→Ready→Running→Stopped→Error |
| **服务间通信** | 直接持有指针 | 通过 ServiceBus 获取 + Qt 信号槽 |
| **服务事件** | 只有 serviceRegistered 信号 | serviceStateChanged + serviceError + serviceRegistered |
| **初始化顺序** | Application::init() 手动编排 | ServiceBus::initializeAll() 自动拓扑排序 |
