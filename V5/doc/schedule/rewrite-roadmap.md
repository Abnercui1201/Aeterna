# Aeterna 框架重写路线图 — 以 C++ 能力成长为核心

## 总体原则

1. **从零开始，逐步构建**：不复制粘贴旧代码，每个类自己从空白文件写起
2. **每步可编译可运行**：每个 Phase 结束时必须能编译通过并运行验证
3. **先纯 C++，后 Qt**：核心层尽量用标准 C++，Qt 仅用于 UI 和信号槽
4. **旧代码作为参考**：旧项目保留在 `260510/` 目录，新项目另建目录
5. **写测试先行**：每个模块写完立即写简单测试验证

## 目录规划

```
Aeterna/
├── v2/                          ← 新项目根目录
│   ├── Aeterna.pro
│   ├── main.cpp
│   ├── core/                    ← 纯C++核心（零Qt依赖目标）
│   │   ├── types/               ← 基础类型定义
│   │   ├── state/               ← 状态机
│   │   ├── channel/             ← 通道通信
│   │   ├── flow/                ← 流程引擎
│   │   ├── motion/              ← 运动抽象
│   │   ├── config/              ← 配置系统
│   │   ├── alarm/               ← 报警系统
│   │   └── station/             ← 工位编排
│   ├── adapter/                 ← Qt适配层（连接core和Qt）
│   │   ├── DataFlowAdapter.cpp
│   │   └── MotionBridge.cpp
│   ├── framework/               ← 框架层
│   │   ├── ServiceBus.h/cpp
│   │   └── Application.h/cpp
│   ├── ui/                      ← UI层
│   └── tests/                   ← 测试
└── 260510/                      ← 旧项目（只读参考）
```

---

## Phase 0: 工程基础设施

### C++ 技能目标
- CMake/qmake 构建系统
- 编译器选项理解（-Wall -Wextra -Werror -std=c++14）
- 头文件守卫、前向声明、include 顺序
- Git 版本管理

### 任务清单
1. 创建新项目目录 `v2/`
2. 编写 `Aeterna.pro`，最小配置（QT += core，暂不需要 widgets）
3. 编写 `main.cpp`，输出 "Aeterna v2 started"
4. 编译运行验证
5. 初始化 Git 仓库

### 验证标准
- [x] `mingw32-make` 编译通过
- [x] 运行输出 "Aeterna v2 started"
- [x] Git 首次提交

### 参考旧代码
- `260510/Aeterna/Aeterna.pro` — .pro 文件结构
- `260510/Aeterna/main.cpp` — 入口文件

---

## Phase 1: 基础类型体系

### C++ 技能目标
- `enum class` 强类型枚举
- `struct` 聚合类型设计
- `QJsonObject` / `QJsonArray` 序列化
- `operator==` / `qFuzzyCompare` 浮点比较
- `constexpr` 编译期常量
- `std::array` vs `QVector` 选择

### 任务清单
1. **`core/types/PackMLTypes.h`** — PackML 状态和命令枚举
   ```cpp
   enum class PackMLState : uint8_t {
       Undefined = 0, Stopped = 1, Starting = 2, Idle = 3,
       // ... 共18个状态
   };
   enum class PackMLCommand : uint8_t {
       Enable = 1, Start = 2, Hold = 3, // ...
   };
   QString packMLStateToString(PackMLState s);  // .cpp中实现
   PackMLState packMLStateFromString(const QString& s);
   ```

2. **`core/types/AxisTypes.h`** — 轴参数定义
   ```cpp
   struct AxisParam {
       QString name;
       double maxVelocity = 100.0;
       double maxAcceleration = 1000.0;
       double maxJerk = 10000.0;
       int homeMode = 0;
       double homeSpeed = 10.0;
       // ... toJson/fromJson
   };
   ```

3. **`core/types/AlarmTypes.h`** — 报警级别和恢复策略
   ```cpp
   enum class AlarmLevel : uint8_t { Warning = 0, Error = 1, Critical = 2 };
   enum class AlarmRecovery : uint8_t { ManualReset = 0, AutoRetry = 1, SkipAndContinue = 2 };
   ```

4. **`core/types/ChannelTypes.h`** — 通道模式枚举
5. **`core/types/StationTypes.h`** — 工位定义结构体

### 关键约束
- **每个类型头文件只 include `<QString>` 和必要的 Qt 类型**
- **toJson()/fromJson() 放在 .cpp 中**（避免 .h 依赖 QJsonObject）
- **enum class 必须指定底层类型**（: uint8_t）

### 验证标准
- [x] 所有类型可独立编译
- [x] 写一个 `tests/test_types.cpp` 验证枚举转换和序列化

### 参考旧代码
- `260510/Aeterna/core/PackMLStateMachine.h` — PackMLState 枚举
- `260510/Aeterna/core/StationDef.h` — StationAxisDef, StationDef
- `260510/Aeterna/core/AlarmDefs.h` — AlarmLevel

---

## Phase 2: 状态机引擎

### C++ 技能目标
- `std::atomic` 无锁状态管理
- `std::recursive_mutex` + `std::lock_guard` 线程安全
- `std::function` 回调机制
- 二维数组/查找表（状态转换表）
- **设计模式：State Machine**

### 任务清单
1. **`core/state/PackMLStateMachine.h/.cpp`** — ISA-TR88 状态机
   ```cpp
   class PackMLStateMachine {
   public:
       using StateChangeCallback = std::function<void(PackMLState, PackMLState)>;
       bool transition(PackMLCommand cmd);     // 状态转换
       bool canTransition(PackMLCommand cmd);  // 前置检查
       void autoAdvance(PackMLState target);   // 自动推进
       PackMLState getState() const;           // 原子读取
       void setCallback(StateChangeCallback cb);
   private:
       std::atomic<PackMLState> m_currentState{PackMLState::Undefined};
       std::recursive_mutex m_mutex;
       StateChangeCallback m_callback;
       static bool s_transitionTable[18][11];  // 状态×命令 转换表
   };
   ```

2. **`core/state/SystemStateMachine.h/.cpp`** — 系统级状态机（单例）
   - 管理全局模式：Auto / Manual
   - 聚合工位状态

### 关键学习点
- **为什么用 `std::atomic<PackMLState>` 而不是 `QAtomicInt`？** — 标准 C++ 可移植
- **为什么状态转换表用二维数组而不是 switch/case？** — O(1) 查找，可配置
- **为什么 `autoAdvance` 需要递归 mutex？** — 回调中可能再次触发转换

### 验证标准
- [x] 所有合法转换成功，非法转换返回 false
- [x] 多线程并发读取状态不崩溃
- [x] 回调在状态变更后被调用

### 参考旧代码
- `260510/Aeterna/core/PackMLStateMachine.h` — 完整实现

---

## Phase 3: 无锁通道通信

### C++ 技能目标
- `std::atomic` 内存序（memory_order_acquire/release/seq_cst）
- 双缓冲/Double Handshake 协议
- `alignas` 缓存行对齐
- `static_assert` 编译期检查
- **设计模式：Producer-Consumer**

### 任务清单
1. **`core/channel/ChannelSlot.h`** — 单个通道槽位
   ```cpp
   struct alignas(64) ChannelSlot {  // 缓存行对齐，避免 false sharing
       std::atomic<uint32_t> request{0};
       std::atomic<uint32_t> acknowledge{0};
       std::atomic<uint64_t> sequence{0};
       double data[3] = {0, 0, 0};
       char name[32] = "";
       char station[32] = "";
   };
   ```

2. **`core/channel/ChannelTable.h/.cpp`** — 通道表（固定大小）
   ```cpp
   template<size_t MaxSlots = 256>
   class ChannelTable {
   public:
       ChannelSlot* allocate(const QString& station, const QString& name);
       ChannelSlot* find(const QString& station, const QString& name) const;
       void reset();
   private:
       std::array<ChannelSlot, MaxSlots> m_slots;
       std::atomic<uint32_t> m_usedCount{0};
   };
   ```

3. **`core/channel/ChannelRouter.h/.cpp`** — 跨工位通道路由
   ```cpp
   struct ChannelRoute {
       ChannelSlot* sourceSlot;
       ChannelSlot* targetSlot;
       QString sourceStation, sourceChannel;
       QString targetStation, targetChannel;
   };
   class ChannelRouter {
   public:
       void addRoute(const ChannelRoute& route);
       bool writeAndRoute(const QString& station, const QString& channel,
                          double v0, double v1 = 0, double v2 = 0);
   private:
       ChannelTable<256> m_table;
       std::vector<ChannelRoute> m_routes;
       // 目标工位输入 → 源slot指针映射
       std::unordered_map<QString, ChannelSlot*> m_inputChannels;
   };
   ```

### 关键学习点
- **为什么 `alignas(64)`？** — 避免多线程 false sharing，64字节 = 典型缓存行大小
- **为什么用 `memory_order_acquire/release` 而不是默认的 `seq_cst`？** — 性能优化，写入用 release，读取用 acquire
- **为什么 ChannelSlot 用 `char[]` 而不是 `QString`？** — 避免堆分配，固定布局可序列化

### 验证标准
- [x] 双线程生产者-消费者测试通过
- [x] 路由写入后目标 slot 值正确
- [x] 无数据竞争（可用 ThreadSanitizer 检测）

### 参考旧代码
- `260510/Aeterna/core/AtomicChannelTable.h` — ChannelSlot 和 DoubleHandshake
- `260510/Aeterna/core/StationGroupExecutor.cpp` — writeChannel 路由逻辑

---

## Phase 4: 配置与序列化系统

### C++ 技能目标
- JSON 解析和生成（QJsonDocument）
- 文件 I/O（QFile）
- 错误处理策略（返回值 vs 异常 vs std::optional）
- **设计模式：Builder（构建复杂配置对象）**

### 任务清单
1. **`core/config/ConfigLoader.h/.cpp`** — JSON 配置加载器
2. **`core/config/ConfigSaver.h/.cpp`** — JSON 配置保存器
3. **`core/config/StationGroupParser.h/.cpp`** — 工站组配置解析
4. **`core/config/FlowParser.h/.cpp`** — 流程配置解析

### 关键学习点
- **加载和保存分离** — 旧代码混在一个类中，职责不清
- **返回 `std::optional<T>` 或 `Result<T>` 而不是 `bool`** — 调用者可获取错误信息
- **Parser 只负责解析，不负责创建对象** — 由调用者组装

### 验证标准
- [x] 能加载旧项目的 `station_group.json` 并正确解析
- [x] 保存后重新加载，数据一致

### 参考旧代码
- `260510/Aeterna/core/ConfigLoader.h/.cpp`

---

## Phase 5: 流程引擎（核心难点）

### C++ 技能目标
- 图数据结构（邻接表）
- BFS/拓扑排序算法
- `std::variant` + `std::visit` 类型安全联合体
- `std::function` 策略模式
- **设计模式：Compiler/Interpreter, Strategy, Template Method**

### 任务清单
1. **`core/flow/FlowGraph.h`** — 流程图数据结构
   ```cpp
   struct FlowNode {
       QUuid id;
       QString nodeType;
       QString caption;
       // 使用 std::variant 替代 QVariantMap
       std::variant<MoveAbsParams, MoveRelParams, WaitTimeParams,
                    WaitConditionParams, IOOutputParams, CylinderParams,
                    HomingParams, MoveCoorSysParams, QVariantMap> params;
   };
   ```

2. **`core/flow/FlowCompiler.h/.cpp`** — 编译器（DAG → 线性序列）
   - BFS 拓扑排序
   - 环检测（区分合法回边和非法环）
   - 分支预留（nextStepIndices）

3. **`core/flow/FlowExecutor.h/.cpp`** — 执行器
   - while 循环 + resolveNextStep() 跳转
   - DelayerTimer 非阻塞延时
   - EdgeDetector 边沿检测
   - 暂停/恢复/中止

4. **`core/flow/ITaskCmd.h`** + **`core/flow/TaskCmdRegistry.h/.cpp`** — 插件式步骤处理器

5. **`core/flow/VariableResolver.h/.cpp`** — $变量解析

### 关键学习点
- **为什么用 `std::variant` 替代 `QVariantMap`？** — 编译期类型安全，IDE 可补全
- **为什么 FlowExecutor 用 while 而不是 for？** — 支持分支跳转和循环回跳
- **为什么编译和执行分离？** — 编译只做一次，执行可多次；编译错误在执行前发现

### 验证标准
- [x] 编译简单线性流程（A→B→C）成功
- [x] 编译条件分支流程（A→B/C→D）成功
- [x] 编译循环流程（A→B→A）成功
- [x] 执行线性流程，步骤按序完成
- [x] WaitTime 非阻塞，暂停/中止可响应

### 参考旧代码
- `260510/Aeterna/core/FlowCompiler.h` — BFS 编译
- `260510/Aeterna/core/FlowExecutor.h` — while 循环执行
- `260510/Aeterna/util/DelayerTimer.h` — 非阻塞延时
- `260510/Aeterna/util/EdgeDetector.h` — 边沿检测

---

## Phase 6: 运动抽象层

### C++ 技能目标
- 纯虚接口（=0）设计
- Qt Plugin 机制（Q_PLUGIN_METADATA, Q_INTERFACES）
- `std::function` 回调 vs 虚函数选择
- **设计模式：Bridge, Strategy, Adapter**

### 任务清单
1. **`core/motion/IMotionEngine.h`** — 运动引擎接口
   ```cpp
   class IMotionEngine {
   public:
       virtual ~IMotionEngine() = default;
       virtual bool initialize(const QVariantMap& config) = 0;
       virtual bool moveAbs(int axis, double pos, double vel) = 0;
       virtual bool moveRel(int axis, double dist, double vel) = 0;
       // ...
   };
   ```

2. **`core/motion/IStationDataProvider.h`** — 数据提供者接口
   - 解除 MotionBridge ↔ StationGroupExecutor 双向耦合

3. **`core/motion/MotionBridge.h/.cpp`** — 运动桥接器
   - 仿真/硬件双模式
   - 回调式 DataFlow 发布（不依赖 framework 层）

4. **`core/motion/SimulationEngine.h/.cpp`** — 仿真引擎
   - 异步轨迹回放（QTimer + QElapsedTimer）

5. **`core/motion/TrajectoryPlanner.h/.cpp`** — 七段速 S 曲线

6. **`core/motion/CoorSysManager.h/.cpp`** — 坐标系管理

### 关键学习点
- **为什么接口用纯虚而不是 `std::function`？** — 接口稳定，实现可替换
- **为什么 MotionBridge 不依赖 StationGroupExecutor？** — 单向依赖，可独立测试
- **为什么 DataFlow 发布用回调而不是直接调用？** — 解除 core → framework 层级违规

### 验证标准
- [x] 仿真模式下 moveAbs 位置正确更新
- [x] 切换引擎（仿真→硬件接口）不崩溃
- [x] CoorSys 命名位置解析正确

### 参考旧代码
- `260510/Aeterna/shared/IMotionEngine.h`
- `260510/Aeterna/core/MotionHandlerBridge.h`
- `260510/Aeterna/core/IStationDataProvider.h`
- `260510/Aeterna/core/SimulationEngine.h`

---

## Phase 7: 工位编排器

### C++ 技能目标
- 组合模式（递归树结构）
- `std::unique_ptr` / `std::shared_ptr` 所有权管理
- `QMap` / `std::unordered_map` 选择
- **设计模式：Composite, Facade, Mediator**

### 任务清单
1. **`core/station/StationOrchestrator.h/.cpp`** — 工位编排器（核心）
   - 组合模式：`QList<StationOrchestrator*> m_children`
   - 递归操作：startAll/stopAll/abortAll
   - 实现 `IStationDataProvider` 接口

2. **`core/station/FlowScheduler.h/.cpp`** — 流程调度器
   - 管理 FlowExecutor 生命周期
   - loadFlowForStation / startStation

3. **`core/station/AlarmHandler.h/.cpp`** — 报警处理器
   - 报警传播链
   - 恢复策略管理

4. **`core/station/ProductBuffer.h/.cpp`** — 产品缓冲区
   - 矩阵式 ArrayBuffer

5. **`core/station/AxisRegistry.h/.cpp`** — 轴注册表
   - 轴名→ID映射
   - 轴参数查询

### 关键学习点
- **为什么拆分为4个类而不是1个God Object？** — 单一职责，每个类 < 200行
- **StationOrchestrator 是 Facade** — 对外暴露简单接口，内部委托给4个组件
- **组合模式递归时注意** — startAll 要先检查所有子节点状态再统一启动

### 验证标准
- [x] 创建3层嵌套的编排器树，startAll 递归正确
- [x] 报警从叶子节点传播到根节点
- [x] FlowScheduler 加载并执行流程

### 参考旧代码
- `260510/Aeterna/core/StationGroupExecutor.h` — 旧版God Object
- `260510/Aeterna/core/ArrayBuffer.h` — 产品缓冲

---

## Phase 8: 服务容器与引导

### C++ 技能目标
- 依赖注入（DI）容器
- 模板方法 + SFINAE / if constexpr
- 生命周期管理（创建顺序、销毁顺序）
- **设计模式：Service Locator, Bootstrap, Template Method**

### 任务清单
1. **`framework/ServiceBus.h/.cpp`** — 服务定位器
   ```cpp
   class ServiceBus : public QObject {
   public:
       static ServiceBus& instance();
       template<typename T>
       void registerService(const QString& name, T* service);
       template<typename T>
       T* getService(const QString& name) const;
   signals:
       void serviceRegistered(const QString& name);
       void serviceUnregistered(const QString& name);
   };
   ```

2. **`framework/Application.h/.cpp`** — 应用引导
   - 初始化顺序编排
   - 信号槽集中注册（SignalWiring）

3. **`framework/SignalWiring.h/.cpp`** — 信号槽集中管理
   ```cpp
   class SignalWiring {
   public:
       static void wireCore(StationOrchestrator*, SystemStateMachine*, AlarmManager*);
       static void wireMVC(StationModel*, StationDashboard*, StationController*);
       static void wireUI(MainWindow*, CommandRouter*);
   };
   ```

### 关键学习点
- **为什么 ServiceBus 用模板而不是 void*？** — 类型安全，调用者不需要 static_cast
- **为什么信号槽集中注册？** — 旧代码分散在4个文件81处，难以维护
- **为什么 Application 只做引导不做业务？** — 单一职责，业务在核心层

### 验证标准
- [x] ServiceBus 注册/获取服务正确
- [x] Application 初始化所有服务
- [x] 信号槽连接无重复

### 参考旧代码
- `260510/Aeterna/framework/Core/ServiceBus.h`
- `260510/Aeterna/framework/Core/Application.h`

---

## Phase 9: MVC 与 UI 层

### C++ 技能目标
- Qt 信号槽机制（connect 5种写法）
- QWidget 布局管理
- Model/View 数据绑定
- QThread + moveToThread 工作线程
- **设计模式：Observer (Qt signals/slots), MVC**

### 任务清单
1. **MVC 基类**：`BaseModel.h/.cpp`, `BaseView.h/.cpp`, `BaseController.h/.cpp`
2. **具体 MVC**：`StationModel`, `StationDashboard`, `StationController`
3. **流程编辑器**：`FlowEditorWidget`（集成 QtNodes）
4. **控制面板**：`RunControlPanel`, `ManualControlPanel`
5. **主窗口**：`MainWindow`（精简为 < 200行）

### 关键学习点
- **MainWindow 应该多精简？** — 只做布局和菜单，所有业务通过 Controller
- **为什么用 MVC 而不是 MVVM？** — Qt 的信号槽天然适合 MVC，MVVM 需要额外的绑定框架
- **QThread 正确用法** — 创建 Worker 对象 → moveToThread → 信号触发执行

### 验证标准
- [x] 点击 Start → Controller → Orchestrator → FlowExecutor 执行 → UI 更新
- [x] 报警从 FlowExecutor 传播到 UI 显示
- [x] 手动控制面板可操作轴运动

### 参考旧代码
- `260510/Aeterna/framework/MVC/` — MVC 基类
- `260510/Aeterna/ui/` — 所有 UI 组件

---

## Phase 10: 集成与打磨

### C++ 技能目标
- 性能分析（QElapsedTimer, valgrind）
- 内存泄漏检测
- 多线程竞态检测（ThreadSanitizer）
- 代码质量（clang-tidy, cppcheck）

### 任务清单
1. 全链路集成测试（场景1-14复现）
2. 编译优化（-O2, -j4）
3. 内存泄漏检查
4. 代码规范清理

---

## 技能成长对照表

| Phase | C++ 核心技能 | 设计模式 | 工程实践 |
|-------|-------------|---------|---------|
| 0 | 构建系统 | — | Git, .pro |
| 1 | enum class, struct, constexpr | Value Object | 序列化/反序列化 |
| 2 | atomic, mutex, lock_guard | State Machine | 线程安全 |
| 3 | memory_order, alignas, static_assert | Producer-Consumer | 无锁编程 |
| 4 | std::optional, QFile | Builder | 错误处理策略 |
| 5 | std::variant, std::visit, BFS | Compiler, Strategy | 算法实现 |
| 6 | 纯虚接口, Qt Plugin | Bridge, Adapter | 接口设计 |
| 7 | unique_ptr, 组合模式 | Composite, Facade | 所有权管理 |
| 8 | 模板, SFINAE | Service Locator, DI | 生命周期管理 |
| 9 | Qt signals/slots, QThread | Observer, MVC | UI架构 |
| 10 | 性能分析, Sanitizer | — | 质量保证 |

---

## 每日开发节奏建议

```
上午 (2h):  学习 + 设计 — 阅读旧代码对应模块，画类图，写接口
下午 (3h):  编码 — 从空白文件开始写，不复制粘贴
晚上 (1h):  验证 — 编译运行，写简单测试，记录问题
```

## 里程碑检查点

| 里程碑 | 完成标志 | 预计耗时 |
|--------|---------|---------|
| M1: 骨架可编译 | Phase 0-1 完成，类型定义全部编译通过 | 3天 |
| M2: 状态机可用 | Phase 2 完成，状态转换测试通过 | 3天 |
| M3: 通道通信可用 | Phase 3 完成，双线程测试通过 | 4天 |
| M4: 配置可加载 | Phase 4 完成，能加载旧项目JSON | 3天 |
| M5: 流程可执行 | Phase 5 完成，简单流程跑通 | 7天 |
| M6: 运动可仿真 | Phase 6 完成，仿真运动轨迹正确 | 5天 |
| M7: 工位可编排 | Phase 7 完成，多工位并行执行 | 5天 |
| M8: 服务可注入 | Phase 8 完成，Application引导成功 | 3天 |
| M9: UI可交互 | Phase 9 完成，点击按钮触发执行 | 7天 |
| M10: 全链路通 | Phase 10 完成，场景1-14复现 | 5天 |

**总计约 45 天（6.5周）**
