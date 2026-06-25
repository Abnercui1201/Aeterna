# 工业软件热更新与状态持久化设计方案

> 核心目标：工艺/工位逻辑更新不影响设备运行，重启后自动恢复状态

---

## 一、架构设计原则

### 1.1 设计目标

| 目标 | 说明 |
|------|------|
| **无停机更新** | 工艺逻辑更新无需重启设备 |
| **状态持久化** | 重启后自动恢复到更新前状态 |
| **配置与逻辑分离** | 工艺参数可独立于代码更新 |
| **动态加载** | 支持运行时加载新逻辑 |
| **原子更新** | 更新失败时自动回滚 |

### 1.2 四层架构

```mermaid
graph TD
    subgraph 热更新层
        A[动态插件管理器]
        B[流程脚本引擎]
        C[配置热加载]
    end
    
    subgraph 业务逻辑层
        D[工位编排器]
        E[流程执行器]
        F[状态机]
    end
    
    subgraph 状态管理层
        G[状态持久化服务]
        H[状态恢复服务]
        I[状态快照]
    end
    
    subgraph 基础设施层
        J[文件监控器]
        K[数据库/文件系统]
        L[消息队列]
    end
    
    A --> D
    B --> E
    C --> G
    D --> F
    E --> G
    F --> G
    G --> K
    J --> A
    J --> C
```

---

## 二、核心类设计

### 2.1 状态持久化服务

```mermaid
classDiagram
    class IStatePersistence {
        <<interface>>
        +saveState(stateId, data) bool
        +loadState(stateId) QVariantMap
        +listStates() QStringList
        +deleteState(stateId) bool
        +clearAll() bool
    }
    
    class StatePersistenceService {
        <<singleton>>
        -m_backend: IStatePersistence*
        -m_snapshotInterval: int
        -m_timer: QTimer
        +initialize() bool
        +start() bool
        +stop() bool
        +saveSnapshot() void
        +loadLastSnapshot() bool
        +registerStateProvider(provider) void
        +unregisterStateProvider(provider) void
    }
    
    class IStateProvider {
        <<interface>>
        +stateId() QString
        +saveState() QVariantMap
        +loadState(data) bool
    }
    
    IStatePersistence <|-- StatePersistenceService
    StatePersistenceService *-- IStateProvider
```

**StatePersistenceService.h**
```cpp
class StatePersistenceService : public QObject, public IService {
    Q_OBJECT
public:
    static StatePersistenceService& instance();
    
    QString serviceName() const override { return "StatePersistenceService"; }
    
    void registerStateProvider(IStateProvider* provider);
    void unregisterStateProvider(IStateProvider* provider);
    
    void saveSnapshot();
    bool loadLastSnapshot();
    
    void setSnapshotInterval(int ms);
    
private:
    QList<IStateProvider*> m_providers;
    int m_snapshotInterval = 10000; // 10秒自动快照
    QTimer* m_timer;
};
```

### 2.2 动态插件管理器

```mermaid
classDiagram
    class PluginManager {
        <<singleton>>
        -m_plugins: Map~name, PluginInfo~
        -m_libraries: Map~name, QLibrary*~
        +loadPlugin(path) bool
        +unloadPlugin(name) bool
        +reloadPlugin(name) bool
        +getPlugin(name) IPlugin*
        +listPlugins() QStringList
        +signals: pluginLoaded, pluginUnloaded, pluginReloaded
    }
    
    class IPlugin {
        <<interface>>
        +pluginName() QString
        +initialize() bool
        +start() bool
        +stop() bool
        +version() QString
    }
    
    class ProcessLogicPlugin {
        <<extends IPlugin>>
        +executeStep(step) bool
        +processConfig(config) bool
    }
    
    PluginManager *-- IPlugin
    IPlugin <|-- ProcessLogicPlugin
```

**PluginManager.h**
```cpp
class PluginManager : public QObject, public IService {
    Q_OBJECT
public:
    static PluginManager& instance();
    
    bool loadPlugin(const QString& pluginPath);
    bool unloadPlugin(const QString& pluginName);
    bool reloadPlugin(const QString& pluginName);
    
    template<typename T>
    T* getPlugin(const QString& name);
    
signals:
    void pluginLoaded(const QString& name);
    void pluginUnloaded(const QString& name);
    void pluginReloaded(const QString& name);
    void pluginError(const QString& name, const QString& error);
};
```

### 2.3 流程脚本引擎

```mermaid
classDiagram
    class FlowScriptEngine {
        <<singleton>>
        -m_compiler: FlowCompiler
        -m_scripts: Map~name, CompiledFlow~
        +loadScript(path) bool
        +reloadScript(name) bool
        +executeScript(name) bool
        +stopScript(name) bool
        +isRunning(name) bool
        +signals: scriptLoaded, scriptStarted, scriptStopped
    }
    
    class FlowCompiler {
        +compile(source) CompiledFlow
        +validate(source) QList~Error~
        +generateCode(source) QString
    }
    
    class CompiledFlow {
        -steps: List~CompiledStep~
        -name: QString
        +execute() bool
        +stop() void
        +pause() void
        +resume() void
    }
    
    FlowScriptEngine *-- FlowCompiler
    FlowScriptEngine *-- CompiledFlow
```

**FlowScriptEngine.h**
```cpp
class FlowScriptEngine : public QObject, public IService {
    Q_OBJECT
public:
    static FlowScriptEngine& instance();
    
    bool loadScript(const QString& filePath);
    bool reloadScript(const QString& scriptName);
    
    bool executeScript(const QString& scriptName);
    void stopScript(const QString& scriptName);
    
signals:
    void scriptLoaded(const QString& name);
    void scriptStarted(const QString& name);
    void scriptCompleted(const QString& name, bool success);
    void scriptError(const QString& name, const QString& error);
};
```

---

## 三、状态持久化机制

### 3.1 状态快照流程

```mermaid
sequenceDiagram
    participant Timer as 定时触发器
    participant Service as StatePersistenceService
    participant Providers as IStateProvider[]
    participant DB as 状态存储
    
    loop 每10秒
        Timer->>Service: timeout()
        Service->>Providers: saveState()
        loop 遍历所有状态提供者
            Providers->>Providers: 收集状态数据
            Providers-->>Service: QVariantMap
        end
        Service->>DB: saveSnapshot(timestamp, states)
        DB-->>Service: OK
        Service->>Service: 保留最近10个快照
    end
```

### 3.2 重启恢复流程

```mermaid
sequenceDiagram
    participant App as Application
    participant Service as StatePersistenceService
    participant Providers as IStateProvider[]
    participant DB as 状态存储
    
    App->>Service: initialize()
    Service->>DB: loadLastSnapshot()
    DB-->>Service: 最新快照数据
    Service->>Providers: loadState(data)
    loop 遍历所有状态提供者
        Providers->>Providers: 恢复状态
        Providers-->>Service: OK
    end
    Service-->>App: 恢复完成
```

### 3.3 状态提供者示例

**StationStateProvider.h**
```cpp
class StationStateProvider : public QObject, public IStateProvider {
    Q_OBJECT
public:
    QString stateId() const override { return "Station"; }
    
    QVariantMap saveState() override {
        return {
            {"stationType", m_stationType},
            {"currentStep", m_currentStep},
            {"axisPositions", m_axisPositions},
            {"ioStates", m_ioStates},
            {"timestamp", QDateTime::currentMSecsSinceEpoch()}
        };
    }
    
    bool loadState(const QVariantMap& data) override {
        m_stationType = data["stationType"].toString();
        m_currentStep = data["currentStep"].toInt();
        m_axisPositions = data["axisPositions"].toMap();
        m_ioStates = data["ioStates"].toMap();
        return true;
    }
    
private:
    QString m_stationType;
    int m_currentStep = 0;
    QVariantMap m_axisPositions;
    QVariantMap m_ioStates;
};
```

---

## 四、动态加载机制

### 4.1 插件热更新流程

```mermaid
sequenceDiagram
    participant User as 用户
    participant Manager as PluginManager
    participant Library as QLibrary
    participant Factory as PluginFactory
    participant OldPlugin as 旧插件实例
    participant NewPlugin as 新插件实例
    
    User->>Manager: reloadPlugin("ProcessLogic")
    Manager->>OldPlugin: stop()
    OldPlugin-->>Manager: OK
    Manager->>Library: unload()
    Library-->>Manager: OK
    Manager->>Library: load(newPath)
    Library-->>Manager: OK
    Manager->>Factory: createInstance()
    Factory-->>Manager: NewPlugin
    Manager->>NewPlugin: initialize()
    NewPlugin-->>Manager: OK
    Manager->>NewPlugin: start()
    NewPlugin-->>Manager: OK
    Manager-->>User: emit pluginReloaded()
```

### 4.2 流程脚本热更新

```mermaid
sequenceDiagram
    participant User as 用户
    participant Engine as FlowScriptEngine
    participant Compiler as FlowCompiler
    participant Executor as FlowExecutor
    participant OldFlow as 旧流程
    participant NewFlow as 新流程
    
    User->>Engine: reloadScript("DieBonderFlow")
    Engine->>OldFlow: pause()
    OldFlow-->>Engine: 暂停成功
    Engine->>Compiler: compile(newSource)
    Compiler-->>Engine: CompiledFlow
    Engine->>NewFlow: 初始化(继承OldFlow状态)
    Engine->>OldFlow: stop()
    Engine->>Executor: 切换到NewFlow
    Engine->>NewFlow: resume()
    NewFlow-->>Engine: 继续执行
    Engine-->>User: emit scriptReloaded()
```

---

## 五、配置热加载

### 5.1 文件监控与自动重载

```mermaid
classDiagram
    class ConfigWatcher {
        -m_watcher: QFileSystemWatcher
        -m_configs: Map~path, ConfigInfo~
        +addConfig(path) void
        +removeConfig(path) void
        +reloadConfig(path) bool
        +signals: configChanged, configReloaded
    }
    
    class ConfigInfo {
        +path: QString
        +lastModified: QDateTime
        +checksum: QString
        +reloadOnChange: bool
    }
    
    ConfigWatcher *-- ConfigInfo
```

**ConfigWatcher.h**
```cpp
class ConfigWatcher : public QObject {
    Q_OBJECT
public:
    static ConfigWatcher& instance();
    
    void addConfig(const QString& filePath, bool autoReload = true);
    void removeConfig(const QString& filePath);
    
private slots:
    void onFileChanged(const QString& path);
    
signals:
    void configChanged(const QString& path);
    void configReloaded(const QString& path, bool success);
    void configError(const QString& path, const QString& error);
    
private:
    QFileSystemWatcher* m_watcher;
    QMap<QString, ConfigInfo> m_configs;
};
```

---

## 六、状态恢复优先级

### 6.1 恢复顺序

| 优先级 | 组件 | 恢复内容 |
|--------|------|----------|
| 1 | HAL层 | 轴状态、IO状态 |
| 2 | 运动抽象 | 坐标系、运动参数 |
| 3 | 状态机 | 当前状态、步骤 |
| 4 | 流程引擎 | 当前流程、步骤位置 |
| 5 | 工位编排 | 工位状态 |
| 6 | UI层 | 界面状态 |

### 6.2 状态恢复策略

```mermaid
graph TD
    A[启动] --> B{有快照?}
    B -->|是| C[加载最近快照]
    B -->|否| D[使用默认配置]
    C --> E{验证状态有效性}
    E -->|有效| F[恢复状态]
    E -->|无效| G[回滚到上一快照]
    G --> E
    F --> H[检查状态一致性]
    H -->|一致| I[启动服务]
    H -->|不一致| J[自动修复]
    J --> I
    D --> I
```

---

## 七、故障安全机制

### 7.1 更新失败回滚

```mermaid
sequenceDiagram
    participant User as 用户
    participant Manager as PluginManager
    participant Backup as 备份系统
    participant Library as QLibrary
    
    User->>Manager: updatePlugin(name, newPath)
    Manager->>Backup: createBackup(name)
    Backup-->>Manager: OK
    Manager->>Library: load(newPath)
    alt 加载成功
        Library-->>Manager: OK
        Manager-->>User: 更新成功
    else 加载失败
        Library-->>Manager: Error
        Manager->>Backup: restoreBackup(name)
        Backup-->>Manager: OK
        Manager-->>User: 更新失败，已回滚
    end
```

### 7.2 原子更新协议

```cpp
// 原子更新流程
bool updatePluginAtomically(const QString& name, const QString& newPath) {
    // 1. 备份旧版本
    createBackup(name);
    
    // 2. 验证新插件
    if (!validatePlugin(newPath)) {
        restoreBackup(name);
        return false;
    }
    
    // 3. 原子替换
    atomicReplace(oldPath, newPath);
    
    // 4. 加载新插件
    if (!loadPlugin(newPath)) {
        restoreBackup(name);
        return false;
    }
    
    // 5. 清理备份
    cleanupBackup(name);
    return true;
}
```

---

## 八、实现步骤

### 8.1 Phase 1: 状态持久化基础

| 任务 | 描述 |
|------|------|
| 实现 IStatePersistence 接口 | 定义状态持久化契约 |
| 实现 StatePersistenceService | 核心持久化服务 |
| 实现 IStateProvider 接口 | 状态提供者契约 |
| 添加定时快照功能 | 自动保存状态 |

### 8.2 Phase 2: 动态插件系统

| 任务 | 描述 |
|------|------|
| 实现 PluginManager | 插件加载/卸载/重载 |
| 定义 IPlugin 接口 | 插件契约 |
| 实现 PluginFactory | 插件工厂 |
| 添加插件热更新能力 | 无停机更新 |

### 8.3 Phase 3: 流程脚本引擎

| 任务 | 描述 |
|------|------|
| 实现 FlowScriptEngine | 脚本加载/执行/重载 |
| 实现 FlowCompiler | 脚本编译 |
| 支持状态继承 | 重载时保留状态 |
| 添加脚本监控 | 文件变化自动重载 |

### 8.4 Phase 4: 配置热加载

| 任务 | 描述 |
|------|------|
| 实现 ConfigWatcher | 文件系统监控 |
| 实现配置自动重载 | 检测变化自动加载 |
| 添加配置验证 | 验证配置有效性 |
| 实现配置回滚 | 配置错误时回滚 |

### 8.5 Phase 5: 集成测试

| 任务 | 描述 |
|------|------|
| 测试状态持久化 | 重启后状态恢复 |
| 测试插件热更新 | 更新不影响运行 |
| 测试脚本热更新 | 重载保留状态 |
| 测试故障恢复 | 更新失败自动回滚 |

---

## 九、关键代码示例

### 9.1 状态持久化注册

```cpp
// 在工位初始化时注册状态提供者
void StationOrchestrator::initialize() {
    auto provider = new StationStateProvider(this);
    StatePersistenceService::instance().registerStateProvider(provider);
}

// 状态提供者实现
QVariantMap StationStateProvider::saveState() {
    return {
        {"step", m_currentStep},
        {"axisPositions", serializeAxisPositions()},
        {"ioStates", serializeIOStates()},
        {"timestamp", QDateTime::currentMSecsSinceEpoch()}
    };
}
```

### 9.2 插件热更新

```cpp
// 重载工艺逻辑插件
bool reloadProcessLogic(const QString& newVersionPath) {
    auto& manager = PluginManager::instance();
    
    // 备份当前插件
    manager.backupPlugin("ProcessLogic");
    
    // 尝试加载新插件
    if (manager.loadPlugin(newVersionPath)) {
        // 切换到新插件
        manager.switchPlugin("ProcessLogic");
        return true;
    } else {
        // 回滚到旧版本
        manager.restorePlugin("ProcessLogic");
        return false;
    }
}
```

### 9.3 流程脚本重载

```cpp
// 重载流程脚本，保留当前状态
bool reloadFlowScript(const QString& scriptName) {
    auto& engine = FlowScriptEngine::instance();
    
    // 暂停当前流程
    engine.pauseScript(scriptName);
    
    // 编译新脚本
    auto compiledFlow = engine.compileScript(scriptName);
    
    // 继承状态
    auto currentState = engine.getCurrentState(scriptName);
    compiledFlow->setInitialState(currentState);
    
    // 切换到新流程
    engine.switchFlow(scriptName, compiledFlow);
    
    // 继续执行
    engine.resumeScript(scriptName);
    return true;
}
```

---

## 十、总结

### 10.1 核心特性

| 特性 | 实现方式 |
|------|----------|
| **无停机更新** | 动态插件加载 + 脚本热更新 |
| **状态持久化** | 定时快照 + 状态提供者模式 |
| **重启恢复** | 快照加载 + 状态恢复服务 |
| **原子更新** | 备份 + 验证 + 回滚 |
| **配置热加载** | 文件监控 + 自动重载 |

### 10.2 安全保障

1. **备份机制**：更新前自动备份
2. **验证机制**：更新前验证完整性
3. **回滚机制**：失败自动回滚
4. **状态一致性**：恢复后检查状态一致性
5. **错误隔离**：单个插件失败不影响系统

通过这套方案，您可以实现：
- **工艺更新无需重启**：动态加载新的工艺逻辑
- **工位逻辑热更新**：脚本化流程支持运行时修改
- **重启后自动恢复**：状态持久化确保断点续运行
- **更新失败自动回滚**：保障系统稳定性

这是工业软件的关键能力，确保生产连续性！
