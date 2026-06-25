# Aeterna V5 开发指南

> 本文档为手写代码提供逐模块的开发指南。
> 严格遵循 [design-philosophy-v5.md](design/design-philosophy-v5.md) 的 27 条原则。
> 按照 [requirements-v5.md](../requirements-v5.md) 的需求清单逐条实现。

---

## 目录

1. [开发顺序总览](#1-开发顺序总览)
2. [编码规范](#2-编码规范)
3. [模块开发指南](#3-模块开发指南)
4. [每个模块的验收标准](#4-每个模块的验收标准)

---

## 1. 开发顺序总览

### 第一阶段：基础骨架（自底向上）

| 步骤 | 模块 | 依赖 | 关键文件 |
|------|------|------|---------|
| 1 | 工程骨架 | 无 | Aeterna.pro, main.cpp |
| 2 | 类型系统 | 无 | core/types/*.h (9个文件) |
| 3 | 微内核接口 | 类型系统 | framework/kernel/IService.h |
| 4 | ServiceBus | IService | framework/kernel/ServiceBus.h |
| 5 | TagEngine | 类型系统 | framework/kernel/TagEngine.h |
| 6 | CommandRouter | 类型系统 | framework/kernel/CommandRouter.h |

**检查点**：main.cpp 中注册所有服务并启动，控制台输出正常。

### 第二阶段：核心引擎

| 步骤 | 模块 | 依赖 | 关键文件 |
|------|------|------|---------|
| 7 | ChannelSlot + RingBuffer | 类型系统 | core/channel/*.h |
| 8 | PackMLStateMachine | PackMLTypes | core/state/PackMLStateMachine.h |
| 9 | MicroStateMachine | ChannelSlot | core/state/MicroStateMachine.h |
| 10 | ScanEngine | ChannelSlot | core/scan/ScanEngine.h |
| 11 | SoftTimerScheduler | ScanEngine | core/scan/SoftTimerScheduler.h |
| 12 | FlowExecutor | FlowTypes, Channel | core/flow/FlowExecutor.h |
| 13 | FlowCompiler | FlowExecutor | core/flow/FlowCompiler.h |
| 14 | AlarmManager | AlarmTypes | core/alarm/AlarmManager.h |

**检查点**：编写 main.cpp 测试 FlowExecutor 执行一个简单流程图。

### 第三阶段：HAL 层

| 步骤 | 模块 | 依赖 | 关键文件 |
|------|------|------|---------|
| 15 | IAxis/IDigitalIO/ICrdChannel | AxisTypes | hal/interface/*.h |
| 16 | ICardManager | IAxis等 | hal/interface/ICardManager.h |
| 17 | IHALPlugin | ICardManager | framework/kernel/IHALPlugin.h |
| 18 | SimulationPlugin | IHALPlugin | hal/plugins/simulation/*.h |
| 19 | PluginManager | IHALPlugin | framework/kernel/PluginManager.h |
| 20 | MotionBridge | ICardManager | core/motion/MotionBridge.h |

**检查点**：加载仿真插件，执行单轴运动。

### 第四阶段：框架层

| 步骤 | 模块 | 依赖 | 关键文件 |
|------|------|------|---------|
| 21 | BaseModel/BaseView/BaseController | 无 | framework/mvc/*.h |
| 22 | MVCManager | MVC三基类 | framework/mvc/MVCManager.h |
| 23 | PlacementFunction | MotionBridge | framework/function/*.h |
| 24 | SoftLandFunction | MotionBridge | framework/function/SoftLandFunction.h |
| 25 | VisionAlignment | 无 | framework/function/VisionAlignment.h |
| 26 | ParamConverter | 无 | framework/transformation/ParamConverter.h |
| 27 | ComponentLibrary | ConfigTypes | framework/transformation/ComponentLibrary.h |
| 28 | NozzleMappingTable | 无 | framework/transformation/NozzleMapping.h |

**检查点**：功能层能独立测试，不依赖 UI。

### 第五阶段：业务层

| 步骤 | 模块 | 依赖 | 关键文件 |
|------|------|------|---------|
| 29 | StationBase | PackMLStateMachine, MotionBridge | business/station/StationBase.h |
| 30 | DieBonderStation | StationBase | business/station/DieBonderStation.h |
| 31 | SmtStation | StationBase | business/station/SmtStation.h |
| 32 | RecipeManager | ConfigTypes | business/process/RecipeManager.h |
| 33 | ProcessExecutor | StationBase | business/process/ProcessExecutor.h |
| 34 | SystemStateManager | PackMLStateMachine | core/state/SystemStateManager.h |
| 35 | StationGroupExecutor | StationBase, FlowExecutor | core/station/StationGroupExecutor.h |

**检查点**：固晶工站完整工艺循环可执行。

### 第六阶段：持久化层

| 步骤 | 模块 | 依赖 | 关键文件 |
|------|------|------|---------|
| 36 | ConfigManager | 无 | persistence/ConfigManager.h |
| 37 | StatePersistenceService | 无 | persistence/StatePersistenceService.h |

### 第七阶段：UI 层

| 步骤 | 模块 | 依赖 | 关键文件 |
|------|------|------|---------|
| 38 | MainWindow | MVCManager | ui/MainWindow.h |
| 39 | StationDashboardWidget | BaseModel | ui/StationDashboardWidget.h |
| 40 | AlarmPanelWidget | AlarmManager | ui/AlarmPanelWidget.h |
| 41 | ManualControlPanel | MotionBridge | ui/ManualControlPanel.h |
| 42 | RunControlPanel | SystemStateManager | ui/RunControlPanel.h |
| 43 | FlowEditorWidget | FlowCompiler | ui/FlowEditorWidget.h |
| 44 | OscilloscopeWidget | SPSCRingBuffer | ui/OscilloscopeWidget.h |
| 45 | DebugTerminal | CommandRouter | ui/DebugTerminal.h |

### 第八阶段：集成与测试

| 步骤 | 模块 |
|------|------|
| 46 | main.cpp 完整启动流程 |
| 47 | 端到端集成测试 |
| 48 | 性能基准测试 |

---

## 2. 编码规范

### 2.1 文件组织

```
ClassName.h      — 类声明（小型类可内联实现）
ClassName.cpp    — 大型类的实现（FlowExecutor/PackMLStateMachine/PluginManager等）
```

**规则**：
- 超过 200 行的类必须有 .cpp 文件
- 模板类可以 header-only
- 纯接口类（纯虚函数）可以 header-only

### 2.2 命名规范

| 类型 | 风格 | 示例 |
|------|------|------|
| 类名 | PascalCase | `ServiceBus` |
| 函数名 | camelCase | `initializeAll()` |
| 成员变量 | m_ + camelCase | `m_services` |
| 常量 | UPPER_SNAKE | `MAX_AXIS_COUNT` |
| 模板参数 | T_ + PascalCase | `typename T_Data` |
| 信号 | x...Changed | `stateChanged()` |
| 槽函数 | on... | `onStartClicked()` |

### 2.3 Include 顺序

```cpp
// 1. 对应的头文件（如果在.cpp中）
#include "ClassName.h"

// 2. Qt 头文件
#include <QObject>
#include <QMap>

// 3. 项目头文件（按路径排序）
#include "core/types/PackMLTypes.h"
#include "framework/kernel/IService.h"

// 4. 标准库
#include <memory>
#include <vector>
```

### 2.4 内存管理规则

| 场景 | 选择 | 原因 |
|------|------|------|
| Qt 对象树 | 原始指针 + parent | Qt 自动管理 |
| 接口指针 | 原始指针 | 遵循设计哲学第11条 |
| 工厂返回 | `std::unique_ptr` | 明确所有权转移 |
| 共享资源 | `QSharedPointer` | 引用计数 |
| 实时路径 | 预分配 + 原始指针 | 禁止动态分配 |

### 2.5 错误处理

```cpp
// ✅ 正确：有日志的条件返回
if (!m_initialized) {
    qWarning() << "[ServiceBus] Cannot start: not initialized";
    return false;
}

// ❌ 错误：静默失败
if (!m_initialized) return false;
```

### 2.6 信号槽连接

```cpp
// ✅ 推荐方式
connect(m_model, &StationModel::stateChanged,
        m_view, &StationDashboardWidget::onStateChanged);

// ✅ 队列连接（跨线程）
connect(worker, &WorkerThread::resultReady,
        this, &MainWindow::onResult,
        Qt::QueuedConnection);
```

---

## 3. 模块开发指南

### 3.1 类型系统（步骤2）

**目标**：定义全部基础枚举和结构体。

**开发顺序**：
1. `SystemTypes.h` — SystemMode/SystemState 枚举
2. `AxisTypes.h` — AxisState 枚举、AxisParam 结构体
3. `PackMLTypes.h` — PackMLState（17种）、PackMLCommand（9种）
4. `AlarmTypes.h` — AlarmLevel、AlarmRecord
5. `ChannelTypes.h` — ChannelMode、ChannelMessage
6. `StationTypes.h` — StationType、StationDef
7. `CoorSysTypes.h` — CoorSysDef、AxisMapping
8. `FlowTypes.h` — NodeType（13种）、FlowNode、FlowGraph
9. `ConfigTypes.h` — SystemConfig、AxisHardwareConfig 等

**关键决策**：
- 所有枚举使用 `enum class`（类型安全）
- 所有结构体支持 JSON 序列化（`QJsonValue` / `QJsonObject`）
- 使用 `Q_DECLARE_METATYPE` 注册自定义类型（信号槽支持）

### 3.2 ServiceBus（步骤4）

**核心算法**：
- **拓扑排序**：Kahn 算法（BFS）。每个服务声明 dependencies()，ServiceBus 根据依赖关系排序。
- **循环依赖检测**：DFS 三色标记法（白→灰→黑，灰→灰即为环）。

**API 设计**：
```cpp
template<typename T>
void registerService(const QString& name, T* service);

template<typename T>
T* getService(const QString& name) const;

bool initializeAll();  // 拓扑排序后按序初始化
bool startAll();       // 按序启动
void shutdownAll();    // 逆序关闭
```

### 3.3 TagEngine（步骤5）

**数据结构**：
```cpp
struct alignas(64) TagSlot {
    QAtomicInteger<qint64> version{0};  // 版本号，acquire-release
    QVariant value;                      // 实际值
};
```

**关键点**：
- `alignas(64)` 避免 CPU 缓存行伪共享
- 读：`version.acquire()` + 读值（无锁）
- 写：改值 + `version.release()`（版本号+1）
- 变更通知：Qt 信号 `tagChanged(name, value)`

### 3.4 PackMLStateMachine（步骤8）

**17种状态**（ISA-TR88 标准）：
```
Idle → Starting → Execute → Complete
                ↗ Hold → Un-Holding ↘
               ↗ Suspend → Un-Suspending ↘
Stopping → Stopped
Aborting → Aborted
Resetting → Idle
```

**9种命令**：Start, Stop, Hold, Unhold, Suspend, Unsuspend, Reset, Abort, Clear

**实现要点**：
- 使用 `QStateMachine` + `QState` 映射 17 个状态
- 转换规则用静态表（`QMap<QPair<State,Command>, State>`）
- 每次转换发出 `stateChanged(oldState, newState)` 信号

### 3.5 FlowExecutor（步骤12）

**13种节点类型**：
```cpp
enum class NodeType {
    Start, End, Action, Condition,
    Delay, WaitDI, SetDO,
    MoveAbs, MoveRel, CallFlow,
    Parallel, Merge
};
```

**执行模型**：
- 非阻塞！运动指令发送后立即返回
- 每个 tick 检查当前节点是否完成
- Condition 节点：求值后跳转到 True/False 分支
- Parallel/Merge：fork-join 模型

**关键接口**：
```cpp
void loadGraph(const FlowGraph& graph);
void start();
void pause();
void resume();
void abort();
void tick();  // 由外部定时器驱动，每次推进一个节点
```

### 3.6 HAL 插件（步骤15-19）

**接口层次**：
```
ICardManager（卡管理器，工厂角色）
├── IAxis（伺服轴：moveAbs/moveRel/home/isInPosition）
├── IDigitalIO（数字IO：getDi/getDo/setDo）
└── ICrdChannel（插补通道：moveLine/waitDI）
```

**仿真插件实现要点**：
- QTimer 50ms 驱动物理模型
- 轴运动：线性插值当前位置→目标位置
- DI/DO：内存数组
- 不依赖任何外部 SDK

### 3.7 StationBase（步骤29）

**模板方法模式**：
```cpp
class StationBase : public QObject {
    // 框架流程（不可重写）
    bool start() {
        if (!onInitialize()) return false;
        m_packML->triggerCommand(PackMLCommand::Start);
        return onStart();
    }
    
    // 子类钩子（必须实现）
protected:
    virtual bool onInitialize() = 0;
    virtual bool onStart() = 0;
    virtual void onStop() = 0;
    virtual void onExecuteRecipe(const Recipe& recipe) = 0;
};
```

### 3.8 StationGroupExecutor（步骤35）

**组合模式**：
```cpp
class StationGroupExecutor : public QObject {
    QList<StationGroupExecutor*> m_children;  // 子执行器
    FlowExecutor* m_flow;                     // 叶子节点的流程
    PackMLStateMachine* m_packML;             // 工位级状态机
    
    void tick() {
        if (m_children.isEmpty()) {
            m_flow->tick();  // 叶子：执行流程
        } else {
            for (auto* child : m_children) {
                child->tick();  // 组合：调度子节点
            }
        }
    }
};
```

---

## 4. 每个模块的验收标准

### 4.1 类型系统

- [ ] 所有枚举使用 `enum class`
- [ ] 所有结构体有 `toJson()` / `fromJson()` 方法
- [ ] 自定义类型已注册 `Q_DECLARE_METATYPE`

### 4.2 ServiceBus

- [ ] 注册 3 个有依赖关系的服务
- [ ] `initializeAll()` 按拓扑排序执行
- [ ] 故意制造循环依赖，检测并报错
- [ ] `shutdownAll()` 逆序执行

### 4.3 TagEngine

- [ ] 写入后读取值正确
- [ ] 版本号递增
- [ ] `tagChanged` 信号正确发出
- [ ] 100 万次读写耗时 < 100ms

### 4.4 PackMLStateMachine

- [ ] Idle → Start → Execute → Complete → Idle 完整循环
- [ ] Execute → Hold → Unhold → Execute 恢复
- [ ] 任意状态 → Abort → Aborted
- [ ] 非法转换被拒绝并记录日志

### 4.5 FlowExecutor

- [ ] 线性流程（Start→Action→End）正确执行
- [ ] 条件分支（Condition True/False）正确跳转
- [ ] 延时节点（Delay 100ms）正确等待
- [ ] pause/resume 正确工作
- [ ] 运动指令立即返回（非阻塞）

### 4.6 HAL 仿真插件

- [ ] 8 轴可创建并独立控制
- 32 个 DI/DO 可读写
- [ ] 单轴移动：moveAbs(100) 后位置从 0 线性变化到 100
- [ ] 到位检测：isInPosition() 在到达后返回 true

### 4.7 StationBase + DieBonderStation

- [ ] start/stop 生命周期正确
- [ ] PackML 状态正确转换
- [ ] loadWafer/pickDie/bondDie/inspectDie/unloadWafer 全部可调用
- [ ] good/bad Die 计数正确

### 4.8 完整系统

- [ ] `--hal simulation` 启动成功
- [ ] 仿真插件加载成功
- [ ] 所有服务初始化成功
- [ ] 主窗口显示
- [ ] 手动控制轴移动
- [ ] 自动模式执行一个完整工艺循环
- [ ] 急停按钮立即停止所有运动
- [ ] 报警触发后正确显示
- [ ] 状态快照保存/恢复正常
