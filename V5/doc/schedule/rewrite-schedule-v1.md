# Aeterna v2 重写计划 — 精确到小时

> 每日工作 6 小时：上午 2h（学习设计）+ 下午 3h（编码）+ 晚上 1h（验证）
> 总计 270 小时 / 45 天

---

## Phase 0: 工程基础设施（6小时 / 1天）

### Day 1

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 阅读旧项目 Aeterna.pro，理解 qmake 语法 | — |
| 09:30-10:00 | 0.5h | 创建 `v2/` 目录结构（core/types,state,channel,flow,motion,config,alarm,station + adapter + framework + ui + tests） | 目录树 |
| 10:00-10:30 | 0.5h | 编写 `v2/Aeterna.pro`（QT+=core gui widgets, C++14, -Wall） | `Aeterna.pro` |
| 10:30-11:00 | 0.5h | 编写 `v2/main.cpp`（QApplication + qDebug输出） | `main.cpp` |
| 14:00-14:30 | 0.5h | 配置 MinGW 编译环境，qmake && mingw32-make | — |
| 14:30-15:00 | 0.5h | 修复编译错误，确认运行输出 "Aeterna v2 started" | — |
| 15:00-15:30 | 0.5h | 初始化 Git 仓库，.gitignore（*.o, *.exe, moc_*, ui_*, Makefile*） | `.gitignore` |
| 15:30-16:00 | 0.5h | 首次 Git 提交，推送到远程（如有） | — |
| 16:00-16:30 | 0.5h | 编写 `v2/docs/coding-style.md`（命名规范、include顺序、禁止header-only非模板类） | `coding-style.md` |
| 20:00-21:00 | 1h | 验证：清理构建→全量编译→运行→确认无warning | — |

**Phase 0 检查点**：空项目可编译运行，Git仓库就绪

---

## Phase 1: 基础类型体系（18小时 / 3天）

### Day 2 — PackML类型 + 报警类型

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 阅读旧代码 `PackMLStateMachine.h` 中的枚举定义 | — |
| 09:30-10:30 | 1h | 编写 `core/types/PackMLTypes.h/.cpp` — 18个PackMLState + 11个PackMLCommand枚举，toString/fromString | `PackMLTypes.h/.cpp` |
| 10:30-11:00 | 0.5h | 编写 `core/types/PackMLTypes.h` 的转换表（static数组） | — |
| 14:00-14:30 | 0.5h | 阅读旧代码 `AlarmDefs.h` | — |
| 14:30-15:30 | 1h | 编写 `core/types/AlarmTypes.h/.cpp` — AlarmLevel/AlarmRecovery枚举 + AlarmCodeInfo结构体 | `AlarmTypes.h/.cpp` |
| 15:30-16:00 | 0.5h | 编写 `core/types/ChannelTypes.h` — ChannelMode枚举（Passthrough/DoubleHandshake/Queue/RequestResponse） | `ChannelTypes.h` |
| 16:00-16:30 | 0.5h | 更新 Aeterna.pro 添加新文件 | — |
| 20:00-21:00 | 1h | 编译验证，修复所有warning | — |

### Day 3 — 轴类型 + 工位类型

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 阅读旧代码 `StationDef.h` 中的 StationAxisDef | — |
| 09:30-10:30 | 1h | 编写 `core/types/AxisTypes.h/.cpp` — AxisParam结构体（18字段）+ toJson/fromJson | `AxisTypes.h/.cpp` |
| 10:30-11:00 | 0.5h | 编写 AxisParam 的 operator== 和 qFuzzyCompare | — |
| 11:00-11:30 | 0.5h | 阅读旧代码 `StationDef.h` 中的 StationDef | — |
| 14:00-15:30 | 1.5h | 编写 `core/types/StationTypes.h/.cpp` — StationParamDef/StationChannelDef/StationInputDef/StationOutputDef/StationDef/StationGroupDef | `StationTypes.h/.cpp` |
| 15:30-16:00 | 0.5h | 编写 `core/types/CoorSysTypes.h/.cpp` — CoorSysAxisMapping/CoorSysPosition/CoorSysDef | `CoorSysTypes.h/.cpp` |
| 16:00-16:30 | 0.5h | 编写 `core/types/ProductTypes.h` — ProductSlotState枚举 + ProductSlot结构体 | `ProductTypes.h` |
| 20:00-21:00 | 1h | 编译验证所有类型文件 | — |

### Day 4 — 类型测试 + 序列化验证

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-10:00 | 1h | 编写 `tests/test_types.cpp` — 枚举转换、序列化/反序列化往返测试 | `test_types.cpp` |
| 10:00-10:30 | 0.5h | 编写 `tests/test_axis_param.cpp` — AxisParam字段完整性测试 | `test_axis_param.cpp` |
| 10:30-11:00 | 0.5h | 编写 `tests/test_station_types.cpp` — StationDef嵌套结构测试 | `test_station_types.cpp` |
| 14:00-15:00 | 1h | 编写 `core/types/Types.pri` — 子目录 .pri 文件，统一管理 HEADERS/SOURCES | `Types.pri` |
| 15:00-15:30 | 0.5h | 重构 Aeterna.pro，用 include() 引入子目录 .pri | — |
| 15:30-16:00 | 0.5h | 编译运行所有测试，确认通过 | — |
| 16:00-16:30 | 0.5h | Git 提交 Phase 1 | — |
| 20:00-21:00 | 1h | 回顾：检查所有类型是否有遗漏字段，对比旧代码 | — |

**Phase 1 检查点**：所有类型可独立编译，序列化/反序列化测试通过

---

## Phase 2: 状态机引擎（18小时 / 3天）

### Day 5 — PackMLStateMachine 核心

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 阅读旧代码 `PackMLStateMachine.h` 全部实现 | — |
| 09:30-10:00 | 0.5h | 画状态转换图（18状态×11命令），确认转换表 | 纸/白板 |
| 10:00-11:00 | 1h | 编写 `core/state/PackMLStateMachine.h` — 类声明（atomic状态、recursive_mutex、回调、转换表） | `PackMLStateMachine.h` |
| 14:00-15:30 | 1.5h | 编写 `core/state/PackMLStateMachine.cpp` — transition()/canTransition()/autoAdvance()/changeState() | `PackMLStateMachine.cpp` |
| 15:30-16:00 | 0.5h | 实现状态转换表 s_transitionTable[18][11] 的初始化 | — |
| 16:00-16:30 | 0.5h | 实现 getState()/isRunning()/isSuspended()/isHeld() 原子读取方法 | — |
| 20:00-21:00 | 1h | 编译验证，修复编译错误 | — |

### Day 6 — PackMLStateMachine 测试 + SystemStateMachine

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-10:00 | 1h | 编写 `tests/test_packml.cpp` — 合法转换/非法转换/autoAdvance/回调测试 | `test_packml.cpp` |
| 10:00-10:30 | 0.5h | 编写多线程并发读取测试（2线程同时getState） | — |
| 10:30-11:00 | 0.5h | 阅读旧代码 `SystemStateManager.h` | — |
| 14:00-15:00 | 1h | 编写 `core/state/SystemStateMachine.h/.cpp` — 系统级状态机（单例，聚合PackMLStateMachine，管理Auto/Manual模式） | `SystemStateMachine.h/.cpp` |
| 15:00-15:30 | 0.5h | 实现系统模式切换逻辑（Auto下禁止Jog，Manual下禁止Start） | — |
| 15:30-16:00 | 0.5h | 编写 `core/state/State.pri` | `State.pri` |
| 16:00-16:30 | 0.5h | 编译验证 | — |
| 20:00-21:00 | 1h | 编写 `tests/test_system_state.cpp` — 模式切换+状态联动测试 | `test_system_state.cpp` |

### Day 7 — 状态机打磨

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 补充 autoAdvance 的递归 mutex 场景测试 | — |
| 09:30-10:00 | 0.5h | 补充边界测试：Undefined状态的转换、Aborted→Clearing→Stopped | — |
| 10:00-10:30 | 0.5h | 添加状态变更日志（qDebug输出） | — |
| 10:30-11:00 | 0.5h | 性能测试：100万次 transition() 调用耗时 | — |
| 14:00-14:30 | 0.5h | 代码审查：检查所有 atomic 操作的内存序是否正确 | — |
| 14:30-15:00 | 0.5h | 代码审查：检查 recursive_mutex 是否有死锁风险 | — |
| 15:00-15:30 | 0.5h | Git 提交 Phase 2 | — |
| 15:30-16:30 | 1h | **学习笔记**：记录 atomic/内存序/mutex 的使用心得 | `notes/phase2-atomic.md` |
| 20:00-21:00 | 1h | 回顾：对比旧代码，确认功能完整性 | — |

**Phase 2 检查点**：PackML状态机18状态11命令全部测试通过，多线程安全

---

## Phase 3: 无锁通道通信（24小时 / 4天）

### Day 8 — ChannelSlot + ChannelTable

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 学习 `std::atomic` 内存序（acquire/release/seq_cst） | — |
| 09:30-10:00 | 0.5h | 阅读旧代码 `AtomicChannelTable.h` | — |
| 10:00-11:00 | 1h | 编写 `core/channel/ChannelSlot.h` — alignas(64)缓存行对齐，atomic request/ack/sequence，double data[3]，char name[32] | `ChannelSlot.h` |
| 14:00-15:00 | 1h | 编写 `core/channel/ChannelTable.h/.cpp` — 模板类 ChannelTable<MaxSlots>，allocate/find/reset | `ChannelTable.h/.cpp` |
| 15:00-15:30 | 0.5h | 实现 allocate 的原子计数器（m_usedCount） | — |
| 15:30-16:00 | 0.5h | 实现 find 的线性搜索（QString比较） | — |
| 16:00-16:30 | 0.5h | 编译验证 | — |
| 20:00-21:00 | 1h | 编写 `tests/test_channel_table.cpp` — allocate/find/reset基本测试 | `test_channel_table.cpp` |

### Day 9 — Double Handshake 协议

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 学习 Double Handshake 协议原理（request/acknowledge交替递增） | — |
| 09:30-10:30 | 1h | 编写 `core/channel/DoubleHandshake.h/.cpp` — writeAndWait/readAndAck，memory_order_release/acquire | `DoubleHandshake.h/.cpp` |
| 10:30-11:00 | 0.5h | 实现超时机制（QElapsedTimer + maxWaitMs） | — |
| 14:00-15:00 | 1h | 编写双线程生产者-消费者测试 | — |
| 15:00-15:30 | 0.5h | 编写多通道并发测试（4个生产者+4个消费者） | — |
| 15:30-16:00 | 0.5h | 编译验证 | — |
| 16:00-16:30 | 0.5h | 修复测试中发现的问题 | — |
| 20:00-21:00 | 1h | **学习笔记**：记录 memory_order 的选择理由和测量数据 | `notes/phase3-memory-order.md` |

### Day 10 — ChannelRouter 跨工位路由

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 阅读旧代码 StationGroupExecutor.cpp 中的 writeChannel 路由逻辑 | — |
| 09:30-10:30 | 1h | 编写 `core/channel/ChannelRoute.h` — ChannelRoute结构体（sourceSlot/targetSlot/名称映射） | `ChannelRoute.h` |
| 10:30-11:00 | 0.5h | 编写 `core/channel/ChannelRouter.h` — 类声明 | `ChannelRouter.h` |
| 14:00-15:30 | 1.5h | 编写 `core/channel/ChannelRouter.cpp` — addRoute/writeAndRoute/findInputChannel | `ChannelRouter.cpp` |
| 15:30-16:00 | 0.5h | 实现 m_inputChannels 映射（目标工位输入→源slot指针） | — |
| 16:00-16:30 | 0.5h | 编写 `core/channel/Channel.pri` | `Channel.pri` |
| 20:00-21:00 | 1h | 编译验证 | — |

### Day 11 — 通道测试 + 打磨

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-10:00 | 1h | 编写 `tests/test_channel_router.cpp` — 路由写入测试、跨工位通信测试 | `test_channel_router.cpp` |
| 10:00-10:30 | 0.5h | 编写路由+DoubleHandshake组合测试 | — |
| 10:30-11:00 | 0.5h | 性能测试：100万次 writeAndRoute 耗时 | — |
| 14:00-14:30 | 0.5h | 代码审查：检查所有 atomic 操作 | — |
| 14:30-15:00 | 0.5h | 代码审查：检查 ChannelSlot 的内存布局（sizeof 应为 64 的倍数） | — |
| 15:00-15:30 | 0.5h | Git 提交 Phase 3 | — |
| 15:30-16:30 | 1h | **学习笔记**：记录 alignas/缓存行/false sharing 的理解 | `notes/phase3-cache.md` |
| 20:00-21:00 | 1h | 回顾：对比旧代码，确认功能完整性 | — |

**Phase 3 检查点**：双线程生产者-消费者测试通过，路由写入目标slot值正确

---

## Phase 4: 配置与序列化系统（18小时 / 3天）

### Day 12 — ConfigLoader 核心

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 阅读旧代码 `ConfigLoader.h/.cpp` | — |
| 09:30-10:00 | 0.5h | 设计 Result<T> 模板（成功返回T，失败返回错误信息） | — |
| 10:00-11:00 | 1h | 编写 `core/config/Result.h` — Result<T> 模板类 | `Result.h` |
| 14:00-15:00 | 1h | 编写 `core/config/ConfigLoader.h/.cpp` — readJsonFile/writeJsonFile + loadStationGroup | `ConfigLoader.h/.cpp` |
| 15:00-15:30 | 0.5h | 实现 loadStationGroup：解析stations数组→StationDef列表 | — |
| 15:30-16:00 | 0.5h | 实现 loadChannelMap：解析connections→ChannelRoute列表 | — |
| 16:00-16:30 | 0.5h | 编译验证 | — |
| 20:00-21:00 | 1h | 编写 `tests/test_config_loader.cpp` — 加载旧项目 station_group.json | `test_config_loader.cpp` |

### Day 13 — ConfigSaver + FlowParser

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 阅读旧代码 ConfigLoader 中的 save 方法 | — |
| 09:30-10:30 | 1h | 编写 `core/config/ConfigSaver.h/.cpp` — saveStationGroup/saveFlow/saveProject | `ConfigSaver.h/.cpp` |
| 10:30-11:00 | 0.5h | 实现保存后重新加载验证（round-trip test） | — |
| 14:00-15:00 | 1h | 编写 `core/config/FlowParser.h/.cpp` — 解析 .flow.json 文件→FlowGraphData | `FlowParser.h/.cpp` |
| 15:00-15:30 | 0.5h | 编写 `core/config/CoorSysParser.h/.cpp` — 解析 coorsys.json→CoorSysDef | `CoorSysParser.h/.cpp` |
| 15:30-16:00 | 0.5h | 编写 `core/config/Config.pri` | `Config.pri` |
| 16:00-16:30 | 0.5h | 编译验证 | — |
| 20:00-21:00 | 1h | 编写 `tests/test_config_saver.cpp` — round-trip 测试 | `test_config_saver.cpp` |

### Day 14 — 配置系统打磨

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 补充错误处理：文件不存在、JSON格式错误、必填字段缺失 | — |
| 09:30-10:00 | 0.5h | 补充向后兼容：旧格式JSON缺少新字段时使用默认值 | — |
| 10:00-10:30 | 0.5h | 添加日志输出（qDebug 加载了哪些工位、通道、轴） | — |
| 10:30-11:00 | 0.5h | 性能测试：加载完整项目配置耗时 | — |
| 14:00-14:30 | 0.5h | 代码审查：检查所有 QJsonObject 读取是否有 .toString("default") 保护 | — |
| 14:30-15:00 | 0.5h | Git 提交 Phase 4 | — |
| 15:00-16:00 | 1h | **学习笔记**：记录 Result<T> vs 异常 vs std::optional 的取舍 | `notes/phase4-error-handling.md` |
| 20:00-21:00 | 1h | 回顾：用旧项目的全部JSON文件做端到端验证 | — |

**Phase 4 检查点**：能加载旧项目全部JSON配置，保存后重新加载数据一致

---

## Phase 5: 流程引擎（42小时 / 7天）⭐ 核心难点

### Day 15 — FlowGraph 数据结构

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 学习 `std::variant` + `std::visit` | — |
| 09:30-10:00 | 0.5h | 阅读旧代码 `FlowGraph.h` 和 `FlowCompiler.h` | — |
| 10:00-11:00 | 1h | 编写 `core/flow/FlowNodeTypes.h` — 所有步骤参数结构体（MoveAbsParams/MoveRelParams/WaitTimeParams/WaitConditionParams/IOOutputParams/CylinderParams/HomingParams/MoveCoorSysParams） | `FlowNodeTypes.h` |
| 14:00-15:00 | 1h | 编写 `core/flow/FlowGraph.h` — FlowNode/FlowConnection/FlowGraphData | `FlowGraph.h` |
| 15:00-15:30 | 0.5h | 实现 FlowNode 的 std::variant<...> params | — |
| 15:30-16:00 | 0.5h | 编写 FlowGraphData 的 toJson/fromJson | — |
| 16:00-16:30 | 0.5h | 编译验证 | — |
| 20:00-21:00 | 1h | 编写 `tests/test_flow_graph.cpp` — 节点创建/连接/序列化测试 | `test_flow_graph.cpp` |

### Day 16 — FlowCompiler BFS 编译

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 学习 BFS 拓扑排序算法 | — |
| 09:30-10:00 | 0.5h | 阅读旧代码 FlowCompiler 的 compile() 方法 | — |
| 10:00-11:00 | 1h | 编写 `core/flow/CompiledFlow.h` — CompiledFlowStep/CompiledFlow 结构体 | `CompiledFlow.h` |
| 14:00-15:30 | 1.5h | 编写 `core/flow/FlowCompiler.h/.cpp` — compile() 方法：BFS遍历+线性化 | `FlowCompiler.h/.cpp` |
| 15:30-16:00 | 0.5h | 实现 nextStepIndices 分支预留 | — |
| 16:00-16:30 | 0.5h | 编译验证 | — |
| 20:00-21:00 | 1h | 编写 `tests/test_flow_compiler.cpp` — 线性流程编译测试 | `test_flow_compiler.cpp` |

### Day 17 — FlowCompiler 环检测 + 分支

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 学习 DAG 环检测算法 | — |
| 09:30-10:30 | 1h | 实现环检测：区分合法回边（ForLoop/WhileLoop）和非法环 | — |
| 10:30-11:00 | 0.5h | 实现条件分支编译（ConditionNode → nextStepIndices[0]=true, [1]=false） | — |
| 14:00-15:00 | 1h | 实现循环节点编译（ForLoopNode/WhileLoopNode → 回边索引） | — |
| 15:00-15:30 | 0.5h | 编写条件分支编译测试 | — |
| 15:30-16:00 | 0.5h | 编写循环流程编译测试 | — |
| 16:00-16:30 | 0.5h | 编写非法环检测测试 | — |
| 20:00-21:00 | 1h | 修复测试中发现的问题 | — |

### Day 18 — VariableResolver + DelayerTimer + EdgeDetector

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 阅读旧代码 VariableResolver.h | — |
| 09:30-10:30 | 1h | 编写 `core/flow/VariableResolver.h/.cpp` — $param/$Recipe/$Channel/$Global 解析 | `VariableResolver.h/.cpp` |
| 10:30-11:00 | 0.5h | 实现 isVariable()/hasChannel() 辅助方法 | — |
| 14:00-14:30 | 0.5h | 编写 `core/flow/DelayerTimer.h` — 非阻塞延时（QElapsedTimer + isElapsed） | `DelayerTimer.h` |
| 14:30-15:00 | 0.5h | 编写 `core/flow/EdgeDetector.h` — 上升沿/下降沿检测 | `EdgeDetector.h` |
| 15:00-15:30 | 0.5h | 编写 VariableResolver 测试 | `test_variable_resolver.cpp` |
| 15:30-16:00 | 0.5h | 编写 DelayerTimer 测试（start→isElapsed→progress） | — |
| 16:00-16:30 | 0.5h | 编写 EdgeDetector 测试（rising/falling/any） | — |
| 20:00-21:00 | 1h | 编译验证所有 flow 工具类 | — |

### Day 19 — FlowExecutor 核心（while循环执行）

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 阅读旧代码 FlowExecutor.h 的 executeLoop/executeStep | — |
| 09:30-10:30 | 1h | 编写 `core/flow/FlowExecutor.h` — 类声明（handler类型、信号、公有方法） | `FlowExecutor.h` |
| 10:30-11:00 | 0.5h | 设计 handler 类型：using MotionStepHandler/WaitConditionHandler/IOHandler | — |
| 14:00-15:30 | 1.5h | 编写 `core/flow/FlowExecutor.cpp` — loadFlow/start/requestPause/requestResume/requestStop/requestAbort | `FlowExecutor.cpp` |
| 15:30-16:00 | 0.5h | 实现 QThread 工作线程创建和启动 | — |
| 16:00-16:30 | 0.5h | 编译验证 | — |
| 20:00-21:00 | 1h | 编写 `tests/test_flow_executor.cpp` — 基本启动/停止测试 | `test_flow_executor.cpp` |

### Day 20 — FlowExecutor executeStep + resolveNextStep

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 设计 executeStep 分发逻辑 | — |
| 09:30-10:30 | 1h | 实现 executeStep() — WaitTime(DelayerTimer)/WaitCondition(EdgeDetector)/IOOutput/MotionStep/ITaskCmd | — |
| 10:30-11:00 | 0.5h | 实现 resolveNextStep() — ConditionNode/ForLoopNode/WhileLoopNode 跳转 | — |
| 14:00-14:30 | 0.5h | 实现 evaluateCondition() — 条件表达式求值 | — |
| 14:30-15:00 | 0.5h | 实现 resolveStepVars() — $变量替换 | — |
| 15:00-15:30 | 0.5h | 实现 executeLoop() — while循环 + maxIterations保护 | — |
| 15:30-16:00 | 0.5h | 编译验证 | — |
| 20:00-21:00 | 1h | 编写线性流程执行测试（A→B→C） | — |

### Day 21 — ITaskCmd + Flow测试 + 打磨

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 编写 `core/flow/ITaskCmd.h` — 纯虚接口 | `ITaskCmd.h` |
| 09:30-10:00 | 0.5h | 编写 `core/flow/TaskCmdRegistry.h/.cpp` — 注册/查找 | `TaskCmdRegistry.h/.cpp` |
| 10:00-10:30 | 0.5h | 编写自定义 TaskCmd 测试（注册→执行→验证） | — |
| 10:30-11:00 | 0.5h | 编写条件分支流程执行测试 | — |
| 14:00-14:30 | 0.5h | 编写循环流程执行测试 | — |
| 14:30-15:00 | 0.5h | 编写 WaitTime 非阻塞+暂停/中止测试 | — |
| 15:00-15:30 | 0.5h | 编写 `core/flow/Flow.pri` | `Flow.pri` |
| 15:30-16:00 | 0.5h | Git 提交 Phase 5 | — |
| 16:00-16:30 | 0.5h | **学习笔记**：记录 std::variant vs QVariantMap 的取舍 | `notes/phase5-variant.md` |
| 20:00-21:00 | 1h | 回顾：对比旧代码，确认功能完整性 | — |

**Phase 5 检查点**：线性/分支/循环流程编译执行通过，WaitTime非阻塞可暂停

---

## Phase 6: 运动抽象层（30小时 / 5天）

### Day 22 — IMotionEngine + IStationDataProvider

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 学习 Qt Plugin 机制（Q_PLUGIN_METADATA, Q_INTERFACES） | — |
| 09:30-10:00 | 0.5h | 阅读旧代码 IMotionEngine.h | — |
| 10:00-11:00 | 1h | 编写 `core/motion/IMotionEngine.h` — 纯虚接口（moveAbs/moveRel/moveJog/stop/home/getAxisState/lineInterpolation） | `IMotionEngine.h` |
| 14:00-14:30 | 0.5h | 编写 `core/motion/IStationDataProvider.h` — 纯虚接口（findChannel/writeChannel/axisId/axisDef） | `IStationDataProvider.h` |
| 14:30-15:00 | 0.5h | 编写 `core/motion/MotionBridge.h` — 类声明（双模式、回调、信号） | `MotionBridge.h` |
| 15:00-15:30 | 0.5h | 定义回调类型：IOPublishHandler/AxisStatePublishHandler | — |
| 15:30-16:00 | 0.5h | 编译验证 | — |
| 20:00-21:00 | 1h | **学习笔记**：记录纯虚接口 vs std::function 的选择理由 | `notes/phase6-interface.md` |

### Day 23 — TrajectoryPlanner

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 学习七段速 S 曲线轨迹规划原理 | — |
| 09:30-10:00 | 0.5h | 阅读旧代码 TrajectoryPlanner.h | — |
| 10:00-11:00 | 1h | 编写 `core/motion/TrajectoryPlanner.h/.cpp` — 数据结构（TrajectoryConstraints/TrajectoryResult/MotionPoint） | `TrajectoryPlanner.h/.cpp` |
| 14:00-15:30 | 1.5h | 实现 generateSevenSegmentTrajectory() — 七段速计算 | — |
| 15:30-16:00 | 0.5h | 编译验证 | — |
| 20:00-21:00 | 1h | 编写 `tests/test_trajectory.cpp` — 0→100mm 轨迹验证 | `test_trajectory.cpp` |

### Day 24 — SimulationEngine

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 阅读旧代码 SimulationEngine.h | — |
| 09:30-10:30 | 1h | 编写 `core/motion/SimulationEngine.h/.cpp` — 实现 IMotionEngine 接口 | `SimulationEngine.h/.cpp` |
| 10:30-11:00 | 0.5h | 实现 moveAbs/moveRel — 创建 SimAxisState + QTimer异步回放 | — |
| 14:00-15:00 | 1h | 实现 simulateMotion() — 轨迹生成 + QTimer逐点回放 | — |
| 15:00-15:30 | 0.5h | 实现 getAxisState() — 返回当前位置/速度/加速度 | — |
| 15:30-16:00 | 0.5h | 编译验证 | — |
| 20:00-21:00 | 1h | 编写 `tests/test_simulation_engine.cpp` — moveAbs位置验证 | `test_simulation_engine.cpp` |

### Day 25 — MotionBridge 实现

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 阅读旧代码 MotionHandlerBridge.h 的仿真/硬件双模式 | — |
| 09:30-10:30 | 1h | 编写 `core/motion/MotionBridge.cpp` — handleMotionStep/handleSimulationStep/handleHardwareStep | `MotionBridge.cpp` |
| 10:30-11:00 | 0.5h | 实现 handleWaitCondition — $Channel语法 + EdgeDetector | — |
| 14:00-14:30 | 0.5h | 实现 handleIOOutput — writeChannel + 回调发布 | — |
| 14:30-15:00 | 0.5h | 实现 handleCoorSysMove — CoorSysManager解析 + 多轴并行 | — |
| 15:00-15:30 | 0.5h | 实现 resolveAxisId/resolveAxisIdByName | — |
| 15:30-16:00 | 0.5h | 编写 `core/motion/Motion.pri` | `Motion.pri` |
| 16:00-16:30 | 0.5h | 编译验证 | — |
| 20:00-21:00 | 1h | 编写 `tests/test_motion_bridge.cpp` — 仿真运动测试 | `test_motion_bridge.cpp` |

### Day 26 — CoorSysManager + 运动层打磨

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 编写 `core/motion/CoorSysManager.h/.cpp` — 坐标系管理 | `CoorSysManager.h/.cpp` |
| 09:30-10:00 | 0.5h | 实现 resolvePosition — 逻辑名→物理轴位置映射 | — |
| 10:00-10:30 | 0.5h | 编写 CoorSysManager 测试 | — |
| 10:30-11:00 | 0.5h | 编写 MotionBridge CoorSysMove 测试 | — |
| 14:00-14:30 | 0.5h | 代码审查：检查所有 IStationDataProvider 调用 | — |
| 14:30-15:00 | 0.5h | 代码审查：检查回调是否为空调用 | — |
| 15:00-15:30 | 0.5h | Git 提交 Phase 6 | — |
| 15:30-16:30 | 1h | **学习笔记**：记录 Bridge 模式的实现心得 | `notes/phase6-bridge.md` |
| 20:00-21:00 | 1h | 回顾：对比旧代码，确认功能完整性 | — |

**Phase 6 检查点**：仿真运动轨迹正确，CoorSys命名位置解析正确

---

## Phase 7: 工位编排器（30小时 / 5天）

### Day 27 — StationOrchestrator 核心

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 学习组合模式（Composite Pattern） | — |
| 09:30-10:00 | 0.5h | 阅读旧代码 StationGroupExecutor.h 的组合模式部分 | — |
| 10:00-11:00 | 1h | 编写 `core/station/StationOrchestrator.h/.cpp` — 类声明（m_children, PackMLStateMachine, 递归操作） | `StationOrchestrator.h/.cpp` |
| 14:00-15:00 | 1h | 实现 startAll/stopAll/abortAll/resetAll — 递归遍历子节点 | — |
| 15:00-15:30 | 0.5h | 实现 holdAll/unholdAll/suspendAll/unsuspendAll | — |
| 15:30-16:00 | 0.5h | 实现 IStationDataProvider 接口（委托给内部组件） | — |
| 16:00-16:30 | 0.5h | 编译验证 | — |
| 20:00-21:00 | 1h | 编写 `tests/test_orchestrator.cpp` — 3层嵌套递归测试 | `test_orchestrator.cpp` |

### Day 28 — FlowScheduler + AxisRegistry

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 阅读旧代码 StationGroupExecutor 的 FlowExecutor 管理部分 | — |
| 09:30-10:30 | 1h | 编写 `core/station/FlowScheduler.h/.cpp` — loadFlowForStation/startStation/stopStation | `FlowScheduler.h/.cpp` |
| 10:30-11:00 | 0.5h | 实现 FlowExecutor 生命周期管理（创建/销毁/信号连接） | — |
| 14:00-14:30 | 0.5h | 编写 `core/station/AxisRegistry.h/.cpp` — 轴名→ID映射 + 轴参数查询 | `AxisRegistry.h/.cpp` |
| 14:30-15:00 | 0.5h | 实现 registerAxis/axisId/axisDef | — |
| 15:00-15:30 | 0.5h | 编写 FlowScheduler 测试 | — |
| 15:30-16:00 | 0.5h | 编写 AxisRegistry 测试 | — |
| 16:00-16:30 | 0.5h | 编译验证 | — |
| 20:00-21:00 | 1h | 修复测试中发现的问题 | — |

### Day 29 — AlarmHandler + ProductBuffer

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 阅读旧代码 AlarmManager.h | — |
| 09:30-10:30 | 1h | 编写 `core/alarm/AlarmManager.h/.cpp` — registerAlarmCode/raiseAlarm/acknowledge/clearAlarm | `AlarmManager.h/.cpp` |
| 10:30-11:00 | 0.5h | 编写 `core/station/AlarmHandler.h/.cpp` — 报警传播链（工位→系统） | `AlarmHandler.h/.cpp` |
| 14:00-14:30 | 0.5h | 编写 `core/station/ProductBuffer.h/.cpp` — ArrayBuffer（矩阵式，ProductSlot状态追踪） | `ProductBuffer.h/.cpp` |
| 14:30-15:00 | 0.5h | 实现 findEmpty/findByState/setState/setSlotData | — |
| 15:00-15:30 | 0.5h | 编写 AlarmManager 测试 | — |
| 15:30-16:00 | 0.5h | 编写 ProductBuffer 测试 | — |
| 16:00-16:30 | 0.5h | 编译验证 | — |
| 20:00-21:00 | 1h | 编写报警传播链测试（叶子→根） | — |

### Day 30 — 组装 StationOrchestrator

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 设计 StationOrchestrator 的组件注入方式 | — |
| 09:30-10:30 | 1h | 重构 StationOrchestrator — 聚合 ChannelRouter/AxisRegistry/FlowScheduler/AlarmHandler/ProductBuffer | — |
| 10:30-11:00 | 0.5h | 实现 configure() — 从 StationGroupDef 创建所有组件 | — |
| 14:00-15:00 | 1h | 实现 initialize() — 注册轴、创建通道、加载流程 | — |
| 15:00-15:30 | 0.5h | 实现 shutdown() — 清理所有组件 | — |
| 15:30-16:00 | 0.5h | 编写 `core/station/Station.pri` + `core/alarm/Alarm.pri` | — |
| 16:00-16:30 | 0.5h | 编译验证 | — |
| 20:00-21:00 | 1h | 编写集成测试（创建编排器→加载配置→启动→停止） | — |

### Day 31 — 工位层打磨

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 代码审查：检查组合模式递归是否有栈溢出风险 | — |
| 09:30-10:00 | 0.5h | 代码审查：检查 IStationDataProvider 委托是否完整 | — |
| 10:00-10:30 | 0.5h | 补充边界测试：空编排器、单工位、深层嵌套 | — |
| 10:30-11:00 | 0.5h | 性能测试：100工位编排器 startAll 耗时 | — |
| 14:00-14:30 | 0.5h | Git 提交 Phase 7 | — |
| 14:30-15:30 | 1h | **学习笔记**：记录组合模式 + unique_ptr 所有权管理心得 | `notes/phase7-composite.md` |
| 15:30-16:30 | 1h | 回顾：对比旧代码 God Object，确认拆分后功能完整 | — |
| 20:00-21:00 | 1h | 修复遗留问题 | — |

**Phase 7 检查点**：3层嵌套编排器递归正确，报警从叶子传播到根

---

## Phase 8: 服务容器与引导（18小时 / 3天）

### Day 32 — ServiceBus

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 学习 Service Locator 模式 | — |
| 09:30-10:00 | 0.5h | 阅读旧代码 ServiceBus.h | — |
| 10:00-11:00 | 1h | 编写 `framework/ServiceBus.h/.cpp` — 模板化 registerService/getService/unregisterService | `ServiceBus.h/.cpp` |
| 14:00-14:30 | 0.5h | 实现 serviceRegistered/serviceUnregistered 信号 | — |
| 14:30-15:00 | 0.5h | 编写 ServiceBus 测试 | — |
| 15:00-15:30 | 0.5h | 编写 `framework/CommandRouter.h/.cpp` — 命令路由（模式检查+状态检查+分发） | `CommandRouter.h/.cpp` |
| 15:30-16:00 | 0.5h | 编译验证 | — |
| 20:00-21:00 | 1h | 编写 CommandRouter 测试 | — |

### Day 33 — SignalWiring + Application

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 阅读旧代码 Application.cpp 中的信号连接 | — |
| 09:30-10:30 | 1h | 编写 `framework/SignalWiring.h/.cpp` — wireCore/wireMVC/wireUI 静态方法 | `SignalWiring.h/.cpp` |
| 10:30-11:00 | 0.5h | 编写 `framework/Application.h/.cpp` — 初始化顺序编排 | `Application.h/.cpp` |
| 14:00-15:30 | 1.5h | 实现 Application::init() — 创建所有核心对象→注册到ServiceBus→调用SignalWiring | — |
| 15:30-16:00 | 0.5h | 实现 Application::cleanup() — 按逆序销毁 | — |
| 16:00-16:30 | 0.5h | 编译验证 | — |
| 20:00-21:00 | 1h | 编写 Application 初始化测试 | — |

### Day 34 — 服务层打磨

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 代码审查：检查 ServiceBus 模板是否正确处理 void* 安全 | — |
| 09:30-10:00 | 0.5h | 代码审查：检查 Application 初始化顺序是否正确（依赖关系） | — |
| 10:00-10:30 | 0.5h | 补充错误处理：ServiceBus getService 找不到服务时的行为 | — |
| 10:30-11:00 | 0.5h | 补充日志：Application 初始化每步输出 | — |
| 14:00-14:30 | 0.5h | Git 提交 Phase 8 | — |
| 14:30-15:30 | 1h | **学习笔记**：记录 DI 容器设计心得 | `notes/phase8-di.md` |
| 15:30-16:30 | 1h | 回顾：对比旧代码，确认信号槽无重复连接 | — |
| 20:00-21:00 | 1h | 修复遗留问题 | — |

**Phase 8 检查点**：Application 引导所有服务，SignalWiring 无重复连接

---

## Phase 9: MVC 与 UI 层（42小时 / 7天）

### Day 35 — MVC 基类

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 学习 Qt 信号槽5种 connect 写法 | — |
| 09:30-10:00 | 0.5h | 阅读旧代码 BaseModel/BaseView/BaseController | — |
| 10:00-11:00 | 1h | 编写 `framework/mvc/BaseModel.h/.cpp` — m_data + dataChanged信号 + validator | `BaseModel.h/.cpp` |
| 14:00-15:00 | 1h | 编写 `framework/mvc/BaseView.h/.cpp` — m_model + m_controller + bindData + updateView | `BaseView.h/.cpp` |
| 15:00-16:00 | 1h | 编写 `framework/mvc/BaseController.h/.cpp` — m_model + m_view + handleUserAction | `BaseController.h/.cpp` |
| 16:00-16:30 | 0.5h | 编译验证 | — |
| 20:00-21:00 | 1h | 编写 MVC 基类测试 | — |

### Day 36 — StationModel + StationController

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 阅读旧代码 StationModel/StationController | — |
| 09:30-10:30 | 1h | 编写 `ui/models/StationModel.h/.cpp` — PackMLState + FixedParamTable + 轴状态 | `StationModel.h/.cpp` |
| 10:30-11:00 | 0.5h | 实现 setParamValue + syncToParamTable/syncFromParamTable | — |
| 14:00-15:00 | 1h | 编写 `ui/controllers/StationController.h/.cpp` — onStart/onStop/onAbort/onReset + FlowScheduler交互 | `StationController.h/.cpp` |
| 15:00-15:30 | 0.5h | 实现 loadFlowForStation/compileAndLoadFlow | — |
| 15:30-16:00 | 0.5h | 编译验证 | — |
| 20:00-21:00 | 1h | 编写 StationModel/Controller 测试 | — |

### Day 37 — StationDashboardWidget

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 阅读旧代码 StationDashboardWidget | — |
| 09:30-10:30 | 1h | 编写 `ui/views/StationDashboardWidget.h/.cpp` — Start/Stop/Abort/Reset按钮 + 状态标签 + 参数编辑 | `StationDashboardWidget.h/.cpp` |
| 10:30-11:00 | 0.5h | 实现 updateView() — 从 StationModel 读取状态和参数 | — |
| 14:00-15:00 | 1h | 实现参数编辑 → paramValueChanged 信号 → StationController | — |
| 15:00-15:30 | 0.5h | 编译验证 | — |
| 15:30-16:30 | 1h | 编写手动测试（点击按钮→Controller→Orchestrator→FlowExecutor→UI更新） | — |
| 20:00-21:00 | 1h | 修复UI布局问题 | — |

### Day 38 — ManualControlPanel + RunControlPanel

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 阅读旧代码 ManualControlPanel | — |
| 09:30-10:30 | 1h | 编写 `ui/panels/ManualControlPanel.h/.cpp` — 轴选择 + Jog+/Jog-/Abs/Rel/Home/Stop | `ManualControlPanel.h/.cpp` |
| 10:30-11:00 | 0.5h | 实现 Jog 按下/释放 → IMotionEngine | — |
| 14:00-15:00 | 1h | 编写 `ui/panels/RunControlPanel.h/.cpp` — Enable/Start/Hold/Suspend/Stop/Abort/Reset | `RunControlPanel.h/.cpp` |
| 15:00-15:30 | 0.5h | 实现 CommandRouter 交互 | — |
| 15:30-16:00 | 0.5h | 编译验证 | — |
| 16:00-16:30 | 0.5h | 手动测试控制面板 | — |
| 20:00-21:00 | 1h | 修复交互问题 | — |

### Day 39 — FlowEditorWidget（集成QtNodes）

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 阅读旧代码 FlowEditorWidget | — |
| 09:30-10:30 | 1h | 编写 `ui/flow/FlowEditorWidget.h/.cpp` — StationTreeWidget + QTabWidget + QtNodes场景 | `FlowEditorWidget.h/.cpp` |
| 10:30-11:00 | 0.5h | 编写 `ui/flow/NodeRegistry.cpp` — 注册所有节点类型 | `NodeRegistry.cpp` |
| 14:00-15:00 | 1h | 编写 `ui/flow/FlowBaseNodeModel.h` — 基类 | `FlowBaseNodeModel.h` |
| 15:00-15:30 | 0.5h | 编写 MoveAbs/MoveRel/WaitTime/WaitCondition/IOOutput 节点模型 | — |
| 15:30-16:00 | 0.5h | 编写 Homing/Condition/ForLoop/WhileLoop/MoveCoorSys 节点模型 | — |
| 16:00-16:30 | 0.5h | 编译验证 | — |
| 20:00-21:00 | 1h | 手动测试流程编辑器 | — |

### Day 40 — MainWindow（精简版）

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 设计 MainWindow 布局（菜单栏+左侧树+中央编辑器+右侧面板+底部状态栏） | — |
| 09:30-10:30 | 1h | 编写 `ui/MainWindow.h/.cpp` — 精简版（<200行），只做布局和菜单 | `MainWindow.h/.cpp` |
| 10:30-11:00 | 0.5h | 实现 File 菜单（New/Open/Save Project） | — |
| 14:00-15:00 | 1h | 实现 centralWidget 布局组装（FlowEditor + StationDashboard + ManualControl + AlarmPanel） | — |
| 15:00-15:30 | 0.5h | 连接 SignalWiring | — |
| 15:30-16:00 | 0.5h | 编译验证 | — |
| 16:00-16:30 | 0.5h | 手动测试主窗口 | — |
| 20:00-21:00 | 1h | 修复布局和交互问题 | — |

### Day 41 — UI层打磨

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 补充 AlarmPanelWidget | `AlarmPanelWidget.h/.cpp` |
| 09:30-10:00 | 0.5h | 补充 OscilloscopeWidget（简化版） | `OscilloscopeWidget.h/.cpp` |
| 10:00-10:30 | 0.5h | 补充 StatusManagerWidget | `StatusManagerWidget.h/.cpp` |
| 10:30-11:00 | 0.5h | 代码审查：检查所有 connect 调用是否在 SignalWiring 中 | — |
| 14:00-14:30 | 0.5h | 代码审查：检查 MainWindow 是否 < 200行 | — |
| 14:30-15:00 | 0.5h | Git 提交 Phase 9 | — |
| 15:00-16:00 | 1h | **学习笔记**：记录 Qt 信号槽 + QThread 心得 | `notes/phase9-qt.md` |
| 16:00-16:30 | 0.5h | 回顾：对比旧代码 MainWindow 355行构造函数，确认精简效果 | — |
| 20:00-21:00 | 1h | 修复遗留问题 | — |

**Phase 9 检查点**：点击Start→Controller→Orchestrator→FlowExecutor→UI更新

---

## Phase 10: 集成与打磨（30小时 / 5天）

### Day 42 — 全链路集成测试

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 设计场景1-14的测试用例 | — |
| 09:30-10:30 | 1h | 编写场景1-5测试（项目加载、工位创建、流程编译、单步执行、流程执行） | `test_scenario_1_5.cpp` |
| 10:30-11:00 | 0.5h | 编写场景6-10测试（通道通信、轴运动、报警、暂停恢复、坐标系） | `test_scenario_6_10.cpp` |
| 14:00-15:00 | 1h | 编写场景11-14测试（流程保存、参数同步、产品缓冲、多工位并行） | `test_scenario_11_14.cpp` |
| 15:00-15:30 | 0.5h | 运行所有场景测试，记录失败项 | — |
| 15:30-16:30 | 1h | 修复场景测试中发现的问题 | — |
| 20:00-21:00 | 1h | 继续修复 | — |

### Day 43 — 编译优化

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 尝试 -O1 编译，记录编译时间 | — |
| 09:30-10:00 | 0.5h | 尝试 -j2 并行编译 | — |
| 10:00-10:30 | 0.5h | 修复 -O1 暴露的未定义行为 | — |
| 10:30-11:00 | 0.5h | 尝试移除 -fpermissive，修复类型转换警告 | — |
| 14:00-15:00 | 1h | 逐步提升到 -O2 -j4 | — |
| 15:00-15:30 | 0.5h | 记录编译时间对比（-O0 -j1 vs -O2 -j4） | — |
| 15:30-16:00 | 0.5h | 运行所有测试确认 -O2 无功能回归 | — |
| 16:00-16:30 | 0.5h | Git 提交编译优化 | — |
| 20:00-21:00 | 1h | **学习笔记**：记录编译优化过程和遇到的问题 | `notes/phase10-optimization.md` |

### Day 44 — 内存泄漏检查

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 学习 valgrind / Dr. Memory 使用 | — |
| 09:30-10:30 | 1h | 运行内存泄漏检测工具 | — |
| 10:30-11:00 | 0.5h | 分析泄漏报告，定位问题 | — |
| 14:00-15:30 | 1.5h | 修复内存泄漏（主要是 new 但未 delete 的对象） | — |
| 15:30-16:00 | 0.5h | 重新运行检测确认泄漏已修复 | — |
| 16:00-16:30 | 0.5h | 检查 unique_ptr/shared_ptr 使用是否正确 | — |
| 20:00-21:00 | 1h | 继续修复 | — |

### Day 45 — 代码规范 + 最终验收

| 时间 | 时长 | 任务 | 产出文件 |
|------|------|------|---------|
| 09:00-09:30 | 0.5h | 运行 clang-tidy / cppcheck | — |
| 09:30-10:30 | 1h | 修复静态分析工具报告的问题 | — |
| 10:30-11:00 | 0.5h | 统一代码风格（命名、缩进、include顺序） | — |
| 14:00-14:30 | 0.5h | 最终全量编译 + 全量测试 | — |
| 14:30-15:00 | 0.5h | 更新项目记忆文件 | — |
| 15:00-15:30 | 0.5h | Git 最终提交 + 打 tag `v2.0` | — |
| 15:30-16:30 | 1h | **总结笔记**：记录整个重写过程的收获 | `notes/summary.md` |
| 20:00-21:00 | 1h | 庆祝 🎉 | — |

**Phase 10 检查点**：场景1-14全部通过，-O2 -j4编译成功，无内存泄漏

---

## 总时间统计

| Phase | 天数 | 小时 | 核心产出 |
|-------|------|------|---------|
| 0: 工程骨架 | 1天 | 6h | 可编译空项目 |
| 1: 基础类型 | 3天 | 18h | 6个类型文件 + 测试 |
| 2: 状态机 | 3天 | 18h | PackMLStateMachine + SystemStateMachine |
| 3: 无锁通道 | 4天 | 24h | ChannelSlot + ChannelTable + ChannelRouter |
| 4: 配置系统 | 3天 | 18h | ConfigLoader + ConfigSaver + FlowParser |
| 5: 流程引擎 | 7天 | 42h | FlowCompiler + FlowExecutor + VariableResolver |
| 6: 运动抽象 | 5天 | 30h | IMotionEngine + MotionBridge + SimulationEngine |
| 7: 工位编排 | 5天 | 30h | StationOrchestrator + 4个组件类 |
| 8: 服务容器 | 3天 | 18h | ServiceBus + Application + SignalWiring |
| 9: MVC+UI | 7天 | 42h | MVC基类 + 5个UI组件 + MainWindow |
| 10: 集成打磨 | 5天 | 30h | 场景测试 + 编译优化 + 内存检查 |
| **总计** | **46天** | **276h** | **完整可运行的Aeterna v2** |

## 每日时间分配模板

```
09:00-11:00  2h  学习+设计（读旧代码/画图/写接口）
14:00-16:30  2.5h 编码（从空白文件写，不复制粘贴）
20:00-21:00  1h  验证（编译/测试/记录问题）
              ──
              5.5h/天（有效编码时间）
```

## 风险与缓冲

| 风险 | 缓冲策略 |
|------|---------|
| Phase 5 流程引擎比预期难 | +3天缓冲（Day 15-21 → Day 15-24） |
| Phase 9 QtNodes集成问题 | +2天缓冲（Day 39-41 → Day 39-43） |
| MinGW 32位编译器限制 | 提前在 Phase 0 验证 -O2 可行性 |
| 某个Phase卡住超过2天 | 跳过细节先完成骨架，回头再补 |
