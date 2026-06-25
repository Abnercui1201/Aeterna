# Aeterna 重写建议书

## 一、当前代码库核心问题诊断

### 1.1 致命级架构问题 (必须解决)

| 问题 | 现状 | 影响 |
|------|------|------|
| **Header-Only 重量级类** | FlowExecutor.h(517行)、MotionHandlerBridge.h(516行) 全部内联 | 修改任何细节→全项目重编译；MinGW 32位内存溢出 |
| **双向紧耦合** | MotionHandlerBridge ↔ StationGroupExecutor 互相持有指针并直接调用方法 | 改一个必须改另一个，无法独立测试 |
| **层级违规** | core/MotionHandlerBridge.h include 了 framework/DataFlowManager.h | core层不应依赖framework层，分层架构名存实亡 |
| **God Object** | StationGroupExecutor 35+公有方法、MainWindow构造函数355行 | 职责不清，改一处牵动全局 |

### 1.2 编译环境硬约束

- MinGW 7.3.0 **32位**编译器，2GB虚拟内存上限
- 被迫使用 `-O0 -j1 -fpermissive` 编译
- 78个SOURCES + 121个HEADERS，43个header-only文件
- 每次全量编译耗时极长

### 1.3 技术债务清单

- 8个DEPRECATED方法未清理（~170行死代码）
- 4处重复的connect注册（stateChanged信号）
- FlowExecutor::TODO 类型推断应改为显式声明
- Application::currentEngineName() 死代码（第二个return不可达）
- 空壳函数（initEngineSelector、空lambda连接）

---

## 二、重写策略建议

### 2.1 核心原则：渐进式替换，不是推倒重来

**反对完全推倒重写**的理由：
1. 当前代码已经过场景1-14端到端验证，核心链路是通的
2. 推倒重写会丢失所有已验证的边界条件处理
3. 工业控制软件的可靠性来自"运行过"而非"设计过"

**推荐策略**：**Strangler Fig Pattern（绞杀者模式）**
- 新架构在旧架构旁边生长，逐步替代
- 每次替换一个模块，保持系统始终可编译可运行
- 旧接口保留为适配层，新代码走新接口

### 2.2 重写优先级路线图

```
Phase 0: 基础设施准备 (1周)
├── 建立自动化构建+测试脚本
├── 建立接口契约测试（每个核心类的输入输出快照）
└── 目标：每次修改后5分钟内知道是否破坏了功能

Phase 1: 解除双向耦合 (2周)
├── 提取 IStationDataProvider 接口
├── MotionHandlerBridge 只依赖接口，不依赖 StationGroupExecutor
├── 移除 core → framework 的违规依赖
└── 目标：每个核心类可独立编译和测试

Phase 2: 拆分 God Object (3周)
├── StationGroupExecutor 拆分为：
│   ├── StationOrchestrator (组合模式+PackML)
│   ├── ChannelRouter (通道表+路由)
│   ├── AxisRegistry (轴名→ID映射+AxisDef)
│   └── FlowScheduler (FlowExecutor生命周期)
├── MainWindow 拆分为：
│   ├── UIAssembler (控件创建+布局)
│   ├── SignalWiring (信号槽集中注册)
│   └── ProjectController (新建/打开/保存)
└── 目标：每个类职责单一，<200行

Phase 3: Header-Only 拆分 (2周)
├── FlowExecutor → .h声明 + .cpp实现
├── MotionHandlerBridge → .h声明 + .cpp实现
├── SimulationDemo → .h声明 + .cpp实现
├── ProductionStatsService → .h声明 + .cpp实现
├── PackMLStateMachine → .h声明 + .cpp实现
└── 目标：消除-O0 -j1编译限制，编译时间减半

Phase 4: 数据类型体系重构 (2周)
├── CompiledFlowStep 独立头文件 (CompiledFlowDef.h)
├── StationAxisDef 独立头文件 (AxisParam.h)
├── 统一 QVariantMap → 强类型参数结构体
├── FlowCompiler 输出强类型 CompiledFlow
└── 目标：消除类型安全隐患，IDE可自动补全

Phase 5: 信号槽集中管理 (1周)
├── 创建 SignalRegistry 类集中注册所有连接
├── 移除分散在4个文件中的重复connect
├── 清理DEPRECATED方法和死代码
└── 目标：连接关系一目了然，无重复注册
```

---

## 三、重写时的架构改进建议

### 3.1 接口隔离——解除双向耦合

**当前问题**：
```
MotionHandlerBridge ──持有──→ StationGroupExecutor
StationGroupExecutor ──持有──→ MotionHandlerBridge
```

**改进方案**：提取接口，依赖倒置
```cpp
// core/IStationDataProvider.h — MotionHandlerBridge 只需要这些
class IStationDataProvider {
public:
    virtual ~IStationDataProvider() = default;
    virtual int axisId(const QString& station, const QString& axisName) const = 0;
    virtual StationAxisDef axisDef(const QString& station, const QString& axisName) const = 0;
    virtual ChannelSlot* findChannel(const QString& station, const QString& name) const = 0;
    virtual ChannelSlot* findInputChannel(const QString& station, const QString& name) const = 0;
    virtual bool writeChannel(const QString& station, const QString& name,
                              double v0, double v1, double v2) = 0;
};

// MotionHandlerBridge 只依赖 IStationDataProvider
class MotionHandlerBridge : public QObject {
    IStationDataProvider* m_dataProvider;  // 不再依赖 StationGroupExecutor
};
```

### 3.2 StationGroupExecutor 拆分方案

**当前**：1个类 35+方法 899行

**拆分后**：
```
StationOrchestrator (核心编排)
  ├── PackMLStateMachine m_stateMachine
  ├── QList<StationOrchestrator*> m_children  // 组合模式
  ├── startAll/stopAll/abortAll/resetAll      // 递归控制
  └── ~150行

ChannelRouter (通道通信)
  ├── AtomicChannelTable m_channelTable
  ├── QList<ChannelRoute> m_channelRoutes
  ├── writeChannel / findChannel / findInputChannel
  └── ~120行

AxisRegistry (轴管理)
  ├── QMap<QString, int> m_axisNameToId
  ├── QMap<QString, StationAxisDef> m_axisDefs
  ├── axisId / axisDef / registerAxis
  └── ~80行

FlowScheduler (流程调度)
  ├── QMap<QString, FlowExecutor*> m_flowExecutors
  ├── loadFlowForStation / startStation / stopStation
  └── ~100行

// StationOrchestrator 聚合以上组件
class StationOrchestrator {
    ChannelRouter m_channelRouter;
    AxisRegistry m_axisRegistry;
    FlowScheduler m_flowScheduler;
    // 同时实现 IStationDataProvider 接口，委托给内部组件
};
```

### 3.3 强类型参数替代 QVariantMap

**当前问题**：
```cpp
// 运动步骤参数是 QVariantMap，键名靠约定
step.parameters.value("axis", 0)         // axis 可以是 int 也可以是 QString
step.parameters.value("position", 0.0)   // 还是 targetPos?
step.parameters.value("acceleration", aDef.maxAcceleration) // 还是 accel?
```

**改进方案**：
```cpp
// 每种步骤类型有独立的参数结构体
struct MoveAbsParams {
    QString axis;
    double position;
    double velocity;
    double acceleration;
    double jerk;
};

struct WaitConditionParams {
    QString sourceType;
    QString sourceName;
    QString condition;
    double targetValue;
    QString edge;  // none/rising/falling/any
    int timeoutMs;
};

struct MoveCoorSysParams {
    QString coorSys;
    QString position;
};

// CompiledFlowStep 使用 std::variant
struct CompiledFlowStep {
    QString nodeType;
    QString caption;
    std::variant<QVariantMap, MoveAbsParams, WaitConditionParams, MoveCoorSysParams> params;
    int timeoutMs = 0;
};
```

### 3.4 信号槽集中注册

**当前问题**：connect 分散在 mainwindow.cpp(26个)、StationGroupExecutor.cpp(14个)、Application.cpp(8个) 等

**改进方案**：
```cpp
// framework/Core/SignalWiring.h — 集中管理所有信号槽连接
class SignalWiring {
public:
    static void wireCoreSignals(StationOrchestrator* orchestrator,
                                SystemStateManager* ssm,
                                AlarmManager* alarmMgr);

    static void wireMVCSignals(StationModel* model,
                               StationDashboardWidget* view,
                               StationController* controller);

    static void wireUISignals(MainWindow* window,
                              CommandRouter* router);
};
```

### 3.5 编译优化路径

**当前**：`-O0 -j1 -fpermissive` → 编译极慢且掩盖问题

**改进路径**：
1. Phase 3 完成后（header-only拆分），尝试 `-O1 -j2`
2. 修复 `-fpermissive` 掩盖的类型转换问题后，移除该标志
3. 逐步提升到 `-O2 -j4`
4. 最终目标：Release模式 `-O2`，Debug模式 `-O0 -g`

---

## 四、重写时的工程实践建议

### 4.1 必须建立的基础设施

| 基础设施 | 说明 | 优先级 |
|---------|------|--------|
| **契约测试** | 每个核心类的输入/输出快照，重写后对比验证 | P0 |
| **编译时间监控** | 每次提交记录编译耗时，超过阈值告警 | P0 |
| **CI脚本** | `build.ps1` 一键编译+运行+报告 | P1 |
| **内存使用监控** | MinGW 32位 2GB限制，需监控峰值 | P1 |

### 4.2 代码规范强制执行

- **禁止新增 header-only 类**（模板类除外）
- **禁止 core 层 include framework 层头文件**
- **禁止 QVariantMap 作为步骤参数**（使用强类型结构体）
- **禁止在构造函数中写超过50行业务逻辑**
- **每个类公有方法不超过15个**（超过则拆分）
- **connect 调用必须集中在 SignalWiring 中**

### 4.3 保留 vs 重写决策表

| 模块 | 建议 | 理由 |
|------|------|------|
| PackMLStateMachine | **保留，拆分到.cpp** | 逻辑正确，仅编译方式需改 |
| FlowCompiler | **保留，提取CompiledFlowDef.h** | BFS算法正确，仅类型定义需独立 |
| AtomicChannelTable | **保留** | 无锁通道实现正确 |
| FixedParamTable | **保留** | 模板类，header-only合理 |
| ArrayBuffer | **保留** | 新增组件，设计合理 |
| CoorSysManager | **保留** | 新增组件，设计合理 |
| TaskCmdRegistry | **保留** | 新增组件，设计合理 |
| StationGroupExecutor | **重写，拆分为4个类** | God Object，职责过多 |
| FlowExecutor | **重写，拆分到.cpp** | 逻辑正确但编译方式需改 |
| MotionHandlerBridge | **重写，依赖接口** | 双向耦合+层级违规 |
| MainWindow | **重写，拆分为3个类** | 构造函数355行 |
| Application | **重写，简化为纯引导** | 初始化逻辑应更清晰 |
| SimulationEngine | **保留，小改** | 异步回放已验证 |
| ConfigLoader | **保留，小改** | 功能完整 |
| VariableResolver | **保留，小改** | $语法解析正确 |
| MVC框架 | **保留** | 设计合理，连接方式需改 |
| 所有NodeModel | **保留** | UI组件，无架构问题 |

### 4.4 重写节奏建议

**不要一次性重写所有模块**。推荐节奏：

1. **每次只改一个模块**，改完编译→运行→验证
2. **保留旧接口2周**，新接口稳定后再删除旧代码
3. **每周末做一次全量编译+运行验证**
4. **重写顺序**：从叶子节点开始（无依赖的类），逐步向根节点推进

```
重写顺序（依赖关系从底到顶）：
  1. IStationDataProvider 接口提取
  2. PackMLStateMachine → .cpp 拆分
  3. FlowExecutor → .cpp 拆分
  4. MotionHandlerBridge → 接口依赖 + .cpp 拆分
  5. StationGroupExecutor → 拆分为4个类
  6. MainWindow → 拆分为3个类
  7. Application → 简化为纯引导
  8. SignalWiring → 集中注册
```

---

## 五、总结

| 维度 | 当前状态 | 重写后目标 |
|------|---------|-----------|
| 最大类行数 | 1095 (MainWindow) | <300 |
| Header-only重量级类 | 5个 (517+516+484+350+344行) | 0 (模板类除外) |
| 双向耦合 | MotionHandlerBridge ↔ StationGroupExecutor | 通过接口单向依赖 |
| 层级违规 | core → framework | 严格单向依赖 |
| 编译配置 | -O0 -j1 -fpermissive | -O2 -j4 |
| connect分散 | 4个文件81处 | 1个SignalWiring类 |
| 死代码 | ~170行DEPRECATED | 0 |
| 公有方法最多 | 35+ (StationGroupExecutor) | <15 |
