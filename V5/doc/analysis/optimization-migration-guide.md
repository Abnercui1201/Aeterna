# Aeterna 框架优化实施指南

**版本:** 1.0  
**日期:** 2026-05-17

---

## 快速开始 (Quick Start)

### Step 1: 包含新头文件

在需要优化的源文件顶部添加:

```cpp
// 必须包含
#include "util/ErrorMacros.h"
#include "core/PhysicalConstants.h"
```

### Step 2: 批量替换脚本

使用以下PowerShell命令批量替换常见模式:

```powershell
# 在Aeterna目录下执行
# 替换裸 return false;
Get-ChildItem -Recurse -Filter "*.cpp" | ForEach-Object {
    $content = Get-Content $_.FullName -Raw
    # 匹配 if (cond) return false; 模式
    $content = $content -replace 'if \((.+?)\)\s*\{\s*return false;\s*\}', 
        'RETURN_FALSE_IF_NOT($1, "Condition failed: $1");'
    Set-Content $_.FullName $content
}
```

---

## 常见代码模式迁移示例

### 1. 静默返回 → 带日志返回

**Before:**
```cpp
bool ConfigLoader::load(const QString& path) {
    if (path.isEmpty()) return false;
    if (!QFile::exists(path)) return false;
    // ...
}
```

**After:**
```cpp
#include "util/ErrorMacros.h"

bool ConfigLoader::load(const QString& path) {
    ENSURE_NOT_EMPTY(path, false);
    RETURN_FALSE_IF_NOT(QFile::exists(path), "Config file not found: " + path);
    // ...
}
```

### 2. 魔法数字 → 物理常量

**Before:**
```cpp
void TriggerManager::startTrigger(const QString& taskId) {
    QTimer* timer = new QTimer(this);
    timer->setInterval(1000);  // 魔法数字!
    timer->start();
}
```

**After:**
```cpp
#include "core/PhysicalConstants.h"

void TriggerManager::startTrigger(const QString& taskId) {
    QTimer* timer = new QTimer(this);
    // PHYSICAL: 125个PLC扫描周期，确保可靠检测
    timer->setInterval(Physical::DEFAULT_TRIGGER_INTERVAL_MS);
    timer->start();
}
```

### 3. ServiceBus 超时获取

**Before:**
```cpp
TaskEngine* TaskEngineService::getTaskEngine() {
    return ServiceBus::instance().getService<TaskEngine>("TaskEngine");
    // 可能返回nullptr，无超时
}
```

**After (过渡期 - 兼容旧代码):**
```cpp
TaskEngine* TaskEngineService::getTaskEngine() {
    auto* service = ServiceBus::instance().getService<TaskEngine>("TaskEngine");
    if (!service) {
        qWarning() << "TaskEngine not available";
    }
    return service;
}
```

**After (使用增强版):**
```cpp
#include "framework/Core/ServiceBusEnhanced.h"

TaskEngine* TaskEngineService::getTaskEngine(int timeoutMs) {
    ACQUIRE_SERVICE(TaskEngine, taskEngine, timeoutMs);
    if (!taskEngine) {
        return nullptr;
    }
    return taskEngine.get();  // 注意: 生命周期由ServiceHandle管理
}
```

### 4. UI定时器标准化

**Before:**
```cpp
StationDashboardWidget::StationDashboardWidget(QWidget* parent) 
    : QWidget(parent) {
    m_updateTimer = new QTimer(this);
    m_updateTimer->setInterval(50);  // 随意设置
    connect(m_updateTimer, &QTimer::timeout, this, &StationDashboardWidget::updateUI);
}
```

**After:**
```cpp
#include "core/PhysicalConstants.h"

StationDashboardWidget::StationDashboardWidget(QWidget* parent) 
    : QWidget(parent) {
    m_updateTimer = new QTimer(this);
    // PHYSICAL: 10Hz = 100ms，人眼可感知阈值
    m_updateTimer->setInterval(Physical::UI_REFRESH_INTERVAL_MS);
    connect(m_updateTimer, &QTimer::timeout, this, &StationDashboardWidget::updateUI);
    
    // 使用异步模式
    m_updateTimer->setTimerType(Qt::PreciseTimer);
}
```

---

## 文件级别迁移清单

### configmanager.cpp

```cpp
// 第19行
// Before:
if (params.isEmpty()) return false;

// After:
RETURN_FALSE_IF_NOT(!params.isEmpty(), "Configuration parameters are empty");
```

### framework/MVC/BaseModel.cpp

```cpp
// 第19行
// Before:
if (!beforeDataChange(key, oldValue, value)) return false;

// After:
RETURN_FALSE_IF_NOT(beforeDataChange(key, oldValue, value), 
    "beforeDataChange validation failed for key: " + key);
```

### framework/MVC/BaseController.cpp

```cpp
// 第52行
// Before:
if (!validateAction(action, data)) {
    logAction(action, data, false);
    return false;
}

// After:
RETURN_FALSE_IF_NOT(validateAction(action, data),
    "Action validation failed: " + action);
```

### core/TriggerManager.cpp

```cpp
// 第103行
// Before:
if (m_timers.contains(taskId)) { return; }

// After:
if (m_timers.contains(taskId)) {
    qWarning() << "Trigger already exists, skipping:" << taskId;
    return;
}

// 第111行
// Before:
int intervalMs = 1000;

// After:
#include "core/PhysicalConstants.h"
int intervalMs = Physical::DEFAULT_TRIGGER_INTERVAL_MS;
```

### core/StationGroupExecutor.cpp

```cpp
// 第58行
// Before:
if (!m_stationConfig.contains(stationName)) return false;

// After:
RETURN_FALSE_IF_NOT(m_stationConfig.contains(stationName),
    "Station configuration not found: " + stationName);
```

### util/ThreadManager.cpp

```cpp
// 第45行
// Before:
worker->wait(1000);

// After:
#include "core/PhysicalConstants.h"
if (!worker->wait(Physical::THREAD_SHUTDOWN_TIMEOUT_MS)) {
    qWarning() << "Thread shutdown timeout, forcing termination";
    worker->terminate();
    worker->wait();
}
```

### util/LogThread.cpp

```cpp
// BATCH_SIZE定义
// Before:
const int BATCH_SIZE = 100;  // 或宏定义

// After:
#include "core/PhysicalConstants.h"
// 使用 Physical::LOG_BATCH_SIZE
```

---

## Qt项目文件更新

### Aeterna.pro 修改

```pro
# 添加新头文件路径
INCLUDEPATH += \
    $$PWD/core \
    $$PWD/util \
    $$PWD/framework/Core \
    # ... 其他路径

# 添加新源文件
HEADERS += \
    util/ErrorMacros.h \
    core/PhysicalConstants.h \
    # 后续添加:
    # framework/Core/ServiceBusEnhanced.h \
    # framework/Core/ThreadManagerEnhanced.h \
    # shared/SignalChannel.h \
    # ...
```

---

## 编译验证

### 1. 确保新文件被包含

```bash
# 在WSL中
cd /mnt/c/Project/A02_QTProject/Aeterna/260510/Aeterna

# 检查文件是否存在
ls -la util/ErrorMacros.h
ls -la core/PhysicalConstants.h
```

### 2. 测试编译

```bash
# 清理旧构建
rm -rf build-Aeterna-*

# 重新qmake
/mnt/c/Qt/5.14.0/mingw73_64/bin/qmake.exe Aeterna.pro

# 编译
/mnt/c/Qt/Tools/mingw730_64/bin/mingw32-make.exe -j4
```

### 3. 验证无警告

确保编译输出无以下警告:
- "unused variable"
- "implicit conversion"
- "comparison of integers"

---

## 测试策略

### Phase 1 测试

1. **日志验证测试**
```cpp
// 在测试代码中
void testErrorLogging() {
    ConfigLoader loader;
    
    // 应输出警告日志
    bool result = loader.load("");  // 空路径
    Q_ASSERT(!result);
    // 检查日志输出包含 "[RETURN_FALSE]" 和 "Configuration parameters are empty"
}
```

2. **常量值测试**
```cpp
void testPhysicalConstants() {
    // 验证计算正确
    Q_ASSERT(Physical::DEFAULT_TRIGGER_INTERVAL_MS == 1000);
    Q_ASSERT(Physical::THREAD_SHUTDOWN_TIMEOUT_MS == 1000);
    Q_ASSERT(Physical::UI_REFRESH_INTERVAL_MS == 100);
    Q_ASSERT(Physical::PLC_SCAN_CYCLE_MS == 8);
    
    // 验证辅助函数
    Q_ASSERT(Physical::msToScanCycles(1000) == 125);
    Q_ASSERT(Physical::calculateTimeoutMs(50) == 56);  // 向上取整到8的倍数
}
```

---

## 渐进迁移策略

### 第1周: 低风险文件

优先修改纯工具类文件:
1. `util/LogThread.cpp`
2. `util/ThreadManager.cpp`
3. `core/TriggerManager.cpp`

### 第2周: 核心业务

修改业务逻辑文件:
1. `core/StationGroupExecutor.cpp`
2. `framework/MVC/BaseModel.cpp`
3. `framework/MVC/BaseController.cpp`

### 第3周: 配置和初始化

修改配置相关:
1. `configmanager.cpp`
2. `core/ConfigLoader.cpp`
3. `core/ServiceBus.cpp` (最后，因为影响面广)

### 第4周: 验证与修复

1. 完整回归测试
2. 性能基准测试
3. 修复发现的问题

---

## 常见问题

### Q: 为什么不用异常处理?
**A:** Qt框架和工业控制领域通常避免异常。使用宏可以在不破坏API的情况下增加日志。

### Q: 物理常量命名空间会不会太长?
**A:** 可以使用:
```cpp
using namespace Physical;  // 在cpp文件顶部
// 或
using Physical::DEFAULT_TRIGGER_INTERVAL_MS;  // 单个引入
```

### Q: 旧代码如何兼容?
**A:** 保持原API不变，仅添加日志。增强版ServiceBus等会提供新接口，旧接口仍可用。

### Q: 会不会影响性能?
**A:** qDebug/qWarning在Release模式下可通过配置禁用，宏展开后无运行时开销。

---

## 成功标准

Phase 1完成时:
- [ ] 所有裸`return false`都有日志
- [ ] 无未注释的魔法数字
- [ ] 编译无警告
- [ ] 单元测试通过
- [ ] 现有功能测试通过
- [ ] 代码审查通过（对照设计哲学检查清单）

---

## 支持

- 架构问题: 参考 `OPTIMIZATION_FRAMEWORK.md`
- 设计原则: 参考 `DESIGN_PHILOSOPHY.md`
- 代码审查: 使用检查清单
