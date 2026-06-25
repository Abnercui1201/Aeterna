# Aeterna V5 — 状态机启动停止数据流仿真

> 详细模拟 PackML 双层状态机（系统级 + 工站级）在启动/停止/急停/复位全流程中的数据流转。
> 追踪每个状态转换时 L1~L9 各层的数据变化，验证状态机设计的完整性。

---

## 一、PackML 状态机完整转换图

### 1.1 ISA-88 标准状态转换矩阵

```
                        ┌─────────────────────────────────────────────────┐
                        │                                                 │
                        │     ┌─── Start ──→ Starting ──→ Execute ──┐    │
                        │     │                       │           │    │
                        │     │                       │ Hold      │    │
                        │     │                       ↓           ↓    │
                        │   Idle ←─── Reset ←── Aborted   Hold          │
                        │     ↑                  ↑        │              │
                        │     │                  │        ↓              │
                        │   Stopped ←── Stopping │     Unhold ──→ Execute│
                        │                        │                      │
                        │                        │                      │
                        │                  Aborting                    │
                        │                  (从任何状态)                   │
                        └─────────────────────────────────────────────────┘

17种标准状态：
  1. Idle          2. Starting      3. Execute       4. Holding
  5. Held          6. Unholding     7. Complete      8. Completing
  9. Stopping     10. Stopped      11. Aborting    12. Aborted
 13. Resetting    14. Unholding    15. Holding     16. Held
 17. Unholding

9种标准命令：
  Start / Stop / Reset / Hold / Unhold / Abort / Suspend / Unsuspend / Clear
```

### 1.2 V5 双层状态机结构

```
┌──────────────────────────────────────────────────────────────────┐
│                  系统级 (SystemStateManager)                      │
│                                                                  │
│   管理全局:                                                      │
│     - SystemMode: Idle / Manual / Auto                           │
│     - PackMLState: Idle/Execute/Hold/Stopped/Aborted/...        │
│     - 命令广播到所有工站                                         │
│     - 接收工站报警并升级                                         │
│                                                                  │
│   ┌──────────────────────────────────────────────────────────┐   │
│   │              命令分发器                                   │   │
│   │   UI命令 → SystemStateManager → 广播到所有Station       │   │
│   │   报警 → AlarmManager → 决定状态转换                     │   │
│   └──────────────────────────────────────────────────────────┘   │
└───────────────────────────┬──────────────────────────────────────┘
                            │ 广播命令
          ┌─────────────────┼─────────────────┐
          ↓                 ↓                 ↓
┌─────────────────┐ ┌─────────────────┐ ┌─────────────────┐
│ 工站级:         │ │ 工站级:         │ │ 工站级:         │
│ PickStation    │ │ BondStation    │ │ InspectStation │
│                 │ │                 │ │                 │
│ 独立PackML状态机│ │ 独立PackML状态机│ │ 独立PackML状态机│
│ FlowExecutor   │ │ FlowExecutor   │ │ FlowExecutor   │
│ Device Set     │ │ Device Set     │ │ Device Set     │
└─────────────────┘ └─────────────────┘ └─────────────────┘
```

### 1.3 全局初始状态

```
启动后系统快照：

[L2] ServiceBus:       全部服务 Started
[L3] SystemStateManager:
      m_mode = Idle
      m_packMLState = Idle
      m_stations = [PickStation, BondStation, InspectStation]
[L3] ScanEngine:        Running, 周期1ms
[L3] TaskScheduler:     全部任务Running
[L4] SimulationDriver:  Connected, 2轴, 8DI/8DO
[L5] IOMap:
      axisData[0]: {actualPos=0.0, statusWord=0x0003(使能+到位), ...}
      axisData[1]: {actualPos=0.0, statusWord=0x0003, ...}
      dioData: {inputs=0x00, outputs=0x00}
[L6] DeviceList:
      PickAxis(axis0), BondAxis(axis1)
      PickVacuum(DO0.0), PickSensor(DI0.2)
[L8] 所有Station:       PackML=Idle, FlowExecutor=Idle
      PickStation.m_hommingDone = true (假设已回零)
      BondStation.m_hommingDone = true
```

---

## 二、完整启动流程数据流模拟

### 场景：从 Idle 到自动运行

```
T=0ms   : 操作员点击"启动"按钮
T=0~5ms : 状态转换 Idle → Starting → Execute
T=5ms+  : 工艺流程开始执行
```

### 2.1 T=0ms：UI 命令产生

```
=== UI 线程（核-1）===

[UI] MainWindow 的"▶启动"按钮被点击
  QPushButton::clicked() signal
  ↓
[Controller] MainWindowController::onStartClicked()
  // 安全前置检查
  if (SystemStateManager::mode() != Manual && mode() != Idle) {
      showError("只能在手动或空闲模式启动");
      return;
  }
  ↓
  // 通过 MVC 的 Controller 分发
  emit actionRequested("Start");
  ↓
[Model] SystemModel::onAction("Start")
  // Model 发出命令请求信号
  emit commandRequested("Start", {});
  ↓
[CommandRouter] dispatch("Start", {})
  // 查找注册的处理器
  handler = m_handlers["Start"];
  // 执行
  handler({});
  ↓
  handler 实现:
    [](const QVariantMap&) {
        SystemStateManager::instance().handleCommand(
            PackMLCommand::Start);
    }
```

### 2.2 T=0.1ms：系统级状态转换 Idle → Starting

```
=== 扫描线程（核2）===

[L3] SystemStateManager::handleCommand(Start)

  ┌─ 状态转换合法性检查 ─────────────────────────────────┐
  │ 当前状态: m_state = PackMLState::Idle               │
  │ 当前模式: m_mode = Idle                             │
  │ 命令:     Start                                    │
  │                                                     │
  │ 查转换表:                                           │
  │   transTable[Idle][Start] = Starting  ✅ 合法       │
  │                                                     │
  │ 附加检查:                                           │
  │   - 所有工站已回零? → 是 ✅                          │
  │   - 无活跃报警?     → 是 ✅                          │
  │   - 急停正常?       → DI[0]=0 ✅                     │
  │   - 安全门关闭?     → DI[1]=1 ✅                     │
  └─────────────────────────────────────────────────────┘
  
  全部通过，执行转换:
  
  ┌─ Step 1: 进入 Starting 状态 ────────────────────────┐
  │ m_state = PackMLState::Starting                     │
  │ m_stateEnterTime = now()                             │
  │                                                     │
  │ 触发通知:                                            │
  │   TagEngine::write("SystemState", "Starting")        │
  │   emit stateChanged(m_state);                        │
  │     ↓                                                │
  │   [UI 订阅者收信号(异步)]:                            │
  │     - MainWindow 状态栏: "Starting..." (黄色)        │
  │     - SystemStateLED: 黄色闪烁                       │
  │     - 日志: "[INFO] 系统启动中 @ T=0.1ms"           │
  └─────────────────────────────────────────────────────┘
  ↓

  ┌─ Step 2: Starting 状态内执行启动序列 ────────────────┐
  │ 启动序列（在 onEnterState(Starting) 中执行）:        │
  │                                                     │
  │ (a) 检查所有工站就绪:                                 │
  │     for each station:                                │
  │       if (!station->isReady()) return; // 等待       │
  │     PickStation.isReady() → true (已回零)            │
  │     BondStation.isReady() → true                     │
  │     InspectStation.isReady() → true                  │
  │                                                     │
  │ (b) 切换到自动模式:                                  │
  │     m_mode = SystemMode::Auto;                       │
  │     TagEngine::write("SystemMode", "Auto");          │
  │                                                     │
  │ (c) 自动推进到 Execute:                              │
  │     transTable[Starting][自动推进] = Execute          │
  │     → 跳到 Step 3                                    │
  └─────────────────────────────────────────────────────┘
```

### 2.3 T=0.2ms：系统级转换 Starting → Execute

```
  ┌─ Step 3: 进入 Execute 状态 ─────────────────────────┐
  │ m_state = PackMLState::Execute                      │
  │ m_stateEnterTime = now()                             │
  │                                                     │
  │ 触发通知:                                            │
  │   TagEngine::write("SystemState", "Execute")         │
  │   TagEngine::write("AutoStartTime", now())           │
  │   emit stateChanged(m_state);                        │
  │     ↓                                                │
  │   [UI 订阅者]:                                       │
  │     - 状态栏: "▶ 自动运行中" (绿色)                  │
  │     - 启动按钮禁用，停止/暂停按钮启用                 │
  │     - 日志: "[INFO] 进入自动运行 @ T=0.2ms"         │
  └─────────────────────────────────────────────────────┘
  ↓

  ┌─ Step 4: 广播命令到所有工站 ─────────────────────────┐
  │ // 系统级进入Execute后，转发到每个工站               │
  │ for each station in m_stations:                      │
  │     station->handleCommand(PackMLCommand::Start);    │
  │     ↓                                                │
  │     工站级各自执行自己的状态转换（见2.4）              │
  └─────────────────────────────────────────────────────┘
```

### 2.4 T=0.3ms：工站级状态转换

```
=== 每个工站独立执行（串行，在扫描线程内）===

[L8] PickStation::handleCommand(Start)

  ┌─ PickStation 状态转换 ──────────────────────────────┐
  │ 当前状态: m_state = Idle                            │
  │ 命令: Start                                        │
  │ 转换: Idle + Start → Starting → Execute            │
  │                                                     │
  │ (a) 进入 Starting:                                  │
  │     m_state = Starting                              │
  │     → 设备就绪检查:                                  │
  │       m_pickAxis->isServoOn() → true ✅             │
  │       m_pickVacuum->isOff() → true ✅               │
  │                                                     │
  │ (b) 进入 Execute:                                   │
  │     m_state = Execute                               │
  │     → 启动流程执行器:                                │
  │       m_flowExecutor->load("flow/pick-flow.json")   │
  │       m_flowExecutor->start();                      │
  │         // 解析流程图 JSON                           │
  │         // mCurrentNode = StartNode                 │
  │         // m_state = Running                        │
  │                                                     │
  │ (c) 工站级通知:                                      │
  │     TagEngine::write("PickStation.State", "Execute")│
  │     emit stationStateChanged(this, Execute);        │
  └─────────────────────────────────────────────────────┘

[L8] BondStation::handleCommand(Start)
  // 同样的 Idle → Starting → Execute 流程
  // 加载 "flow/bond-flow.json"
  
[L8] InspectStation::handleCommand(Start)
  // 同样的流程，加载 "flow/inspect-flow.json"
```

### 2.5 T=0.5ms：第一个扫描周期（流程开始执行）

```
=== 扫描线程（核2）— ScanEngine 周期 #1 ===

[L3] ScanEngine::onScanTick()

  ┌─ Phase 1: Input Exchange (T=0.5~0.55ms) ────────────┐
  │ m_driver->exchangeInput(&m_ioMap);                   │
  │                                                     │
  │ SimulationDriver 读取物理模型:                        │
  │   axis0: actualPos=0.000, statusWord=0x0003         │
  │   axis1: actualPos=0.000, statusWord=0x0003         │
  │   DI[0]=0(急停), DI[1]=1(门关), DI[2]=0(无料)       │
  │ 写入 IOMap.InputArea                                 │
  └─────────────────────────────────────────────────────┘
  ↓
  ┌─ Phase 2: Logic Scan (T=0.55~0.8ms) ────────────────┐
  │                                                     │
  │ // (a) 系统级状态机 tick                            │
  │ SystemStateManager::onTick();                       │
  │   // 当前 Execute，无需自动转换                     │
  │                                                     │
  │ // (b) 工站级状态机 + 流程执行                      │
  │ for each station:                                   │
  │     station->onExecuteScan();                       │
  │                                                     │
  │   [PickStation::onExecuteScan()]:                   │
  │     // PackML=Execute, 推进流程                     │
  │     m_flowExecutor->onTick();                       │
  │       节点 StartNode:                               │
  │         → 无操作，推进到下一节点                     │
  │       下一节点 MoveAbs(PickAxis, -20, 200):         │
  │         → DeviceList::axis("PickAxis")              │
  │         → axis->moveTo(-20, 200);                   │
  │           ┌─ [L6 ServoAxis::moveTo] ─────────────┐  │
  │           │ m_ioMap->setAxisTarget(0, -20, 200)  │  │
  │           │   axisData[0].targetPos = -20.0      │  │
  │           │   axisData[0].targetVel = 200        │  │
  │           │ m_ioMap->setAxisControl(0, START)    │  │
  │           │   axisData[0].controlWord = 0x0001   │  │
  │           └──────────────────────────────────────┘  │
  │         → 推进到 WaitCondition(isInPosition)        │
  │                                                     │
  │   [BondStation::onExecuteScan()]:                   │
  │     m_flowExecutor->onTick();                       │
  │       节点 StartNode → 推进                         │
  │       节点 WaitDI(PickReady信号):                   │
  │         → 读 DI[3] (来自PickStation的DO)            │
  │         → DI[3]=0 (PickStation还没准备好)            │
  │         → 不推进，等待                               │
  │                                                     │
  │   [InspectStation]: 同样等待上游信号                 │
  │                                                     │
  │ // (c) 报警检查                                     │
  │ AlarmChecker::onTick();                             │
  │   // 检查所有规则，无异常                            │
  │                                                     │
  │ // (d) 示波器采样                                   │
  │ ScopeSampler::onTick();                             │
  │   // 采样 PickAxis.Pos=0.0, BondAxis.Pos=0.0        │
  │                                                     │
  │ // (e) IOMap → TagEngine 同步                       │
  │ TagEngine::write("PickAxis.Pos", ioMap.axisActualPos(0))│
  │ TagEngine::write("BondAxis.Pos", ioMap.axisActualPos(1))│
  └─────────────────────────────────────────────────────┘
  ↓
  ┌─ Phase 3: Output Exchange (T=0.8~0.85ms) ───────────┐
  │ m_driver->exchangeOutput(&m_ioMap);                  │
  │                                                     │
  │ 读取 IOMap.OutputArea:                               │
  │   axis0.targetPos=-20, targetVel=200, ctrl=0x0001  │
  │ 写入仿真物理模型:                                    │
  │   simAxis[0].targetPos = -20.0                      │
  │   simAxis[0].targetVel = 200                        │
  │   simAxis[0].active = true (开始运动)                │
  └─────────────────────────────────────────────────────┘
  ↓
  ┌─ Phase 4: Watchdog (T=0.85~0.86ms) ─────────────────┐
  │ 周期耗时: 0.36ms < 1ms ✅                           │
  │ 急停检查: DI[0]=0 ✅                                │
  │ 任务超时: 无 ✅                                     │
  └─────────────────────────────────────────────────────┘

=== UI 线程（异步，100ms 后）===

T=100ms: StationDashboard 100ms 定时器触发
  读取 TagEngine:
    "SystemState" = "Execute"
    "PickStation.State" = "Execute"
    "PickAxis.Pos" = -2.0mm (已运动100ms)
  更新 UI:
    状态栏绿色 "▶ 自动运行"
    PickStation 面板: 状态=Execute, 位置=-2.0mm
    示波器: 绘制 PickAxis.Pos 下降曲线
```

### 2.6 启动流程时序总结

```
时间轴（微秒级）:

T=0μs     UI 按钮点击
T=10μs    Controller 收到信号
T=20μs    Model 发出 commandRequested
T=30μs    CommandRouter 分发
T=100μs   SystemStateManager 收到 Start 命令
T=110μs   安全检查通过
T=120μs   进入 Starting 状态
            → TagEngine 更新
            → emit stateChanged
T=130μs   Starting 内部启动序列
            → 检查工站就绪
            → 切换 Auto 模式
T=200μs   进入 Execute 状态
            → TagEngine 更新
            → emit stateChanged
T=300μs   广播 Start 到工站
            → PickStation: Idle→Starting→Execute
            → BondStation: Idle→Starting→Execute
            → InspectStation: Idle→Starting→Execute
T=500μs   第一个扫描周期开始执行工艺

延迟分析:
  UI → 状态机: ~100μs    ✅ 极快
  状态转换:     ~100μs    ✅ 极快
  工站广播:     ~200μs    ✅ 极快
  首次指令下发: ~500μs    ✅ 在第1个扫描周期内

  总启动延迟: <1ms（操作员无感知）
```

---

## 三、正常停止流程数据流模拟

### 场景：自动运行中点击"停止"

```
T=5000ms : 系统在 Execute 状态运行
T=5000ms : 操作员点击"■停止"按钮
```

### 3.1 T=5000ms：停止命令产生

```
=== UI 线程 ===

[UI] "■停止" 按钮点击
  ↓
[Controller] MainWindowController::onStopClicked()
  // 检查: 当前是否在可停止的状态
  if (SystemStateManager::state() != Execute && 
      state() != Hold) {
      showError("只能在运行或暂停状态停止");
      return;
  }
  ↓
  emit actionRequested("Stop");
  ↓
[CommandRouter] dispatch("Stop", {})
  → SystemStateManager::handleCommand(PackMLCommand::Stop)
```

### 3.2 T=5000.1ms：系统级 Execute → Stopping

```
=== 扫描线程 ===

[L3] SystemStateManager::handleCommand(Stop)

  ┌─ 状态转换合法性检查 ─────────────────────────────────┐
  │ 当前状态: Execute                                   │
  │ 命令: Stop                                         │
  │ 转换表: transTable[Execute][Stop] = Stopping  ✅    │
  └─────────────────────────────────────────────────────┘
  
  ┌─ Step 1: 进入 Stopping 状态 ────────────────────────┐
  │ m_state = Stopping                                  │
  │                                                     │
  │ TagEngine::write("SystemState", "Stopping")          │
  │ emit stateChanged(Stopping);                         │
  │   ↓                                                  │
  │ [UI]:                                                │
  │   - 状态栏: "正在停止..." (橙色)                     │
  │   - 日志: "[INFO] 操作员请求停止 @ T=5000ms"        │
  └─────────────────────────────────────────────────────┘
  ↓

  ┌─ Step 2: Stopping 内部执行减速序列 ─────────────────┐
  │ onEnterState(Stopping):                             │
  │                                                     │
  │ (a) 通知所有工站进入停止:                             │
  │     for each station:                                │
  │         station->handleCommand(Stop);                │
  │         ↓                                            │
  │         // 工站级 Execute → Stopping（见3.3）         │
  │                                                      │
  │ (b) 等待所有工站停止完成:                             │
  │     // 在后续扫描周期中检查                          │
  │     // 每个tick: if (allStationsStopped()) → Stopped │
  └─────────────────────────────────────────────────────┘
```

### 3.3 T=5000.2ms：工站级停止

```
[L8] PickStation::handleCommand(Stop)

  ┌─ PickStation: Execute → Stopping ───────────────────┐
  │ m_state = Stopping                                  │
  │                                                     │
  │ 停止序列:                                            │
  │   (a) 停止流程执行器（非 abort，是优雅停止）:          │
  │       m_flowExecutor->requestStop();                │
  │       // FlowExecutor 标记 m_stopRequested = true    │
  │       // 当前节点完成后不再推进到下一节点              │
  │       // 如果当前在 WaitCondition, 立即可停止         │
  │       // 如果当前在运动中, 等运动到位后停止            │
  │                                                     │
  │   (b) 减速停止所有轴:                                 │
  │       // 不是急停，而是优雅减速                        │
  │       m_pickAxis->stop();                            │
  │         → ioMap.axisData[0].controlWord = CTRL_STOP  │
  │         → 驱动层执行减速曲线停止                       │
  │                                                     │
  │   (c) 关闭输出（安全）:                               │
  │       m_pickVacuum->off();  // 关真空                │
  │         → ioMap.dioData.outputs[0] &= ~(1<<0)        │
  │                                                     │
  │   (d) 检查是否完全停止:                               │
  │       if (m_pickAxis->isInPosition() &&              │
  │           !m_pickAxis->isMoving() &&                 │
  │           m_flowExecutor->state() == Idle) {          │
  │           m_state = Stopped;                         │
  │           emit stationStateChanged(Stopped);         │
  │       }                                              │
  └─────────────────────────────────────────────────────┘

[BondStation / InspectStation] 同样流程
```

### 3.4 T=5000ms~5050ms：减速停止过程

```
=== 扫描线程 — 持续扫描直到所有工站停止 ===

周期 #5001 (T=5001ms):
  Phase 1: exchangeInput
    axis0: actualPos=-15.2mm (仍在减速中), statusWord=0x0002(运动中)
    axis1: actualPos=30.5mm (仍在减速中), statusWord=0x0002
  Phase 2:
    PickStation: m_state=Stopping
      flowExecutor.state() = Idle (流程已停止)
      pickAxis.isMoving() = true (仍在减速)
      → 还不能进入 Stopped，等待
    
    BondStation: 同样等待
    
  Phase 3: exchangeOutput
    controlWord = CTRL_STOP (已设置)
    驱动执行减速

周期 #5005 (T=5005ms):
  Phase 1:
    axis0: actualPos=-15.0mm (停稳), statusWord=0x0003(到位+使能)
    axis1: actualPos=30.0mm (停稳), statusWord=0x0003
  Phase 2:
    PickStation:
      flowExecutor.state() = Idle ✅
      pickAxis.isMoving() = false ✅
      pickAxis.isInPosition() = true ✅
      → 全部满足！
      → m_state = Stopped
      → emit stationStateChanged(Stopped)
      → TagEngine::write("PickStation.State", "Stopped")
    
    BondStation: 同样进入 Stopped
    InspectStation: 同样进入 Stopped

周期 #5006 (T=5006ms):
  Phase 2:
    SystemStateManager::onTick():
      检查: allStationsStopped()?
        PickStation.state() == Stopped ✅
        BondStation.state() == Stopped ✅
        InspectStation.state() == Stopped ✅
      → 全部停止！
      → 自动转换: Stopping → Stopped
```

### 3.5 T=5006ms：系统级进入 Stopped

```
  ┌─ 系统级 Stopping → Stopped ─────────────────────────┐
  │ m_state = Stopped                                   │
  │ m_mode = Manual (回到手动模式)                       │
  │                                                     │
  │ TagEngine::write("SystemState", "Stopped")           │
  │ TagEngine::write("SystemMode", "Manual")             │
  │ emit stateChanged(Stopped);                          │
  │   ↓                                                  │
  │ [UI]:                                                │
  │   - 状态栏: "■ 已停止" (灰色)                        │
  │   - 启动按钮重新启用                                  │
  │   - 日志: "[INFO] 系统已停止 @ T=5006ms"            │
  └─────────────────────────────────────────────────────┘

此时系统状态:
  PackML = Stopped
  所有轴: 已停稳，伺服仍使能
  所有真空/阀门: 已关闭
  流程执行器: Idle
  可以通过 Reset 命令回到 Idle
```

### 3.6 正常停止时序总结

```
T=5000.0ms  UI 停止按钮点击
T=5000.1ms  系统级 Execute → Stopping
T=5000.2ms  工站级 Execute → Stopping
             → 流程优雅停止（不等当前节点完成）
             → 轴减速停止指令下发
T=5000.5ms  驱动开始执行减速曲线
T=5005.0ms  所有轴物理停稳
T=5006.0ms  所有工站 → Stopped
T=5006.1ms  系统级 → Stopped

特点:
  ✅ 优雅停止（非急停），轴有减速过程
  ✅ 流程可恢复（记录了停止位置）
  ✅ 所有输出安全关闭
  ✅ 伺服保持使能（可手动移动）
  停止延迟: ~6ms（取决于减速时间）
```

---

## 四、急停流程数据流模拟

### 场景：硬件急停按钮

```
T=10000ms : 系统在 Execute 状态高速运行
T=10000ms : 急停按钮按下 (DI[0]: 0→1)
```

### 4.1 T=10000ms：硬件输入（独立高优先级路径）

```
=== 核0线程 — EtherCatMaster 任务 (125μs周期, 优先级95) ===

T=10000.000ms: EtherCatMaster::exchangeInput()
  → 读取硬件 DI 寄存器
  → DI[0] = 1 (急停按钮按下！)
  → 写入 IOMap.dioData.inputs[0] |= (1<<0)

T=10000.125ms: 下一个 EtherCat 周期

=== 核0线程 — Watchdog 任务 (10ms周期, 优先级99) ===

T=10000.130ms: Watchdog::onTick()
  // Watchdog 在核0，与 EtherCatMaster 串行
  // 读 IOMap（已被 EtherCatMaster 更新）
  quint32 di = ioMap.readDIBank(0);
  bool estop = (di >> 0) & 1;
  
  if (estop) {
      // ★★★ 急停触发！不走 PackML 正常转换路径 ★★★
      EmergencyStopHandler::trigger();
  }
```

### 4.2 T=10000.131ms：紧急处理（最高优先级）

```
=== EmergencyStopHandler::trigger() ===

  这个方法绕过 PackML 状态机的正常转换，直接执行物理安全操作。
  
  ┌─ Phase A: 物理急停（<10μs，最高优先级）─────────────┐
  │                                                     │
  │ // 1. 驱动层立即急停（不等状态机）                    │
  │ for each driver:                                     │
  │     driver->emergencyStop();                         │
  │   ↓                                                  │
  │   [SimulationDriver::emergencyStop()]:               │
  │     for each axis:                                   │
  │         simAxis[i].vel = 0        // 立即停止        │
  │         simAxis[i].active = false                    │
  │     for each DO:                                     │
  │         ioMap.dioData.outputs[bank] = 0  // 全部断电  │
  │   ↓                                                  │
  │   [LeadshineDriver::emergencyStop()]:                │
  │     dmc_emg_stop(card);  // 硬件急停指令             │
  │     // 所有轴立即停止，最大减速度                     │
  │     // 所有DO输出断电                                │
  │                                                     │
  │ 耗时: <10μs ✅                                      │
  └─────────────────────────────────────────────────────┘
  ↓

  ┌─ Phase B: 逻辑急停（<20μs）─────────────────────────┐
  │                                                     │
  │ // 2. 系统级状态机强制 Abort（从任何状态）            │
  │ SystemStateManager::forceAbort();                    │
  │   // 不检查转换表合法性，直接设置                     │
  │   m_state = PackMLState::Aborting;                  │
  │   emit stateChanged(Aborting);                      │
  │   ↓                                                  │
  │   // 自动推进: Aborting → Aborted                    │
  │   m_state = Aborted;                                │
  │   TagEngine::write("SystemState", "Aborted");        │
  │   emit stateChanged(Aborted);                        │
  │                                                     │
  │ // 3. 所有工站强制 Abort                             │
  │ for each station:                                    │
  │     station->forceAbort();                           │
  │     ↓                                                │
  │     [PickStation::forceAbort()]:                     │
  │       m_state = Aborted;                             │
  │       m_flowExecutor->abort();                       │
  │         // 清除当前节点                              │
  │         // 记录中断位置（用于恢复）                    │
  │         // m_state = Aborted                         │
  │       // 不等待运动到位（已急停）                      │
  │                                                     │
  │ 耗时: <20μs ✅                                      │
  └─────────────────────────────────────────────────────┘
  ↓

  ┌─ Phase C: 报警记录（<10μs）─────────────────────────┐
  │ AlarmManager::raise({                                │
  │     level: Critical,                                 │
  │     code: "EMERGENCY_STOP",                          │
  │     message: "急停按钮触发",                          │
  │     source: "DI[0]",                                 │
  │     timestamp: now()                                 │
  │ });                                                  │
  │ // 加入活跃报警表                                     │
  │ // 加入历史报警表                                     │
  │ // emit alarmRaised(Critical);                       │
  └─────────────────────────────────────────────────────┘
```

### 4.3 T=10000.150ms：UI 更新

```
=== UI 线程（通过信号槽，异步）===

  TagEngine 变更通知（立即触发）:
    "SystemState" = "Aborted"
      → MainWindow 状态栏变红: "!!! 急停 !!!"
      → 全屏红色闪烁边框
    "EmergencyStop" = true
      → 所有工站 Dashboard 显示 "ABORTED" (红色)
  
  alarmRaised 信号:
    → AlarmPanel 立即添加:
      [CRITICAL] 急停按钮触发 @ T=10000ms
    → 播放急停报警音（连续蜂鸣）
    → 日志: "[CRITICAL] 急停按钮触发 @ T=10000ms"
```

### 4.4 急停后系统状态快照

```
T=10000.150ms 系统状态:

[L3] SystemStateManager:
      m_state = Aborted
      m_mode = Manual (强制回到手动)
[L3] 所有Station:
      m_state = Aborted
      FlowExecutor: Aborted (记录了中断节点 #7)
[L4] Driver:
      所有轴: 硬件急停状态，电机锁定
      所有DO: 断电（真空/阀门关闭）
[L5] IOMap:
      axisData[0]: actualPos=-15.0mm (急停位置), statusWord=0x0000
      dioData.outputs: 0x00 (全部断电)
      dioData.inputs: DI[0]=1 (急停仍按下)
[L6] 设备状态:
      所有 ServoAxis: isMoving()=false, isInPosition()=false
      所有 Vacuum: off, hasPart()=unknown
```

### 4.5 急停时序总结

```
T=10000.000ms  急停按钮按下（硬件DI变化）
T=10000.125ms  EtherCatMaster 更新 IOMap.DI[0]=1 (+125μs)
T=10000.130ms  Watchdog 检测到急停 (+5μs)
T=10000.131ms  驱动物理急停 (+1μs)
T=10000.140ms  状态机强制 Abort (+9μs)
T=10000.150ms  报警记录 + UI 更新 (+10μs)

总延迟: 150μs
  其中 EtherCAT 等待: 125μs (83%)
  处理逻辑: 25μs (17%)

⚠️ 文档声称"<10μs急停响应"（第16章优化#14）
   实际: 从按钮到驱动急停 = 131μs
   从检测到驱动急停 = 1μs ✅
   建议: 文档区分"检测延迟"和"总延迟"
```

---

## 五、复位流程数据流模拟

### 场景：急停解除后复位

```
T=15000ms : 急停已触发5秒
T=15000ms : 操作员排除故障，急停按钮机械复位 (DI[0]: 1→0)
T=15010ms : 操作员点击"复位"按钮
```

### 5.1 T=15000ms：急停解除检测

```
=== 核0线程 — Watchdog ===

T=15000.130ms: Watchdog::onTick()
  di = ioMap.readDIBank(0);
  estop = (di >> 0) & 1;
  
  if (!estop && m_state == Aborted) {
      // 急停已解除！
      // 但不自动复位，等操作员确认
      TagEngine::write("EmergencyStop", false);
      TagEngine::write("CanReset", true);  // 允许复位
      emit emergencyReleased();
      ↓
      [UI]:
        - 状态栏: "急停已解除，请点击复位" (黄色)
        - 复位按钮启用（之前禁用）
  }
```

### 5.2 T=15010ms：复位命令

```
=== UI 线程 ===

[UI] "⟲复位" 按钮点击
  ↓
[Controller] onResetClicked()
  // 检查: 是否允许复位
  if (!TagEngine::read("CanReset").toBool()) {
      showError("急停未解除，无法复位");
      return;
  }
  // 检查: 是否有未确认的报警
  if (AlarmManager::hasUnacknowledged()) {
      showError("请先确认所有报警");
      return;
  }
  ↓
  emit actionRequested("Reset");
  ↓
[CommandRouter] dispatch("Reset", {})
  → SystemStateManager::handleCommand(PackMLCommand::Reset)
```

### 5.3 T=15010.1ms：系统级 Aborted → Resetting

```
=== 扫描线程 ===

[L3] SystemStateManager::handleCommand(Reset)

  ┌─ 转换合法性检查 ─────────────────────────────────────┐
  │ 当前状态: Aborted                                   │
  │ 命令: Reset                                        │
  │ 转换表: transTable[Aborted][Reset] = Resetting ✅   │
  │                                                     │
  │ 附加检查:                                           │
  │   - 急停已解除? DI[0]=0 ✅                           │
  │   - 所有报警已确认? ✅                               │
  │   - 安全门关闭? DI[1]=1 ✅                           │
  └─────────────────────────────────────────────────────┘
  
  ┌─ 进入 Resetting ────────────────────────────────────┐
  │ m_state = Resetting                                 │
  │ TagEngine::write("SystemState", "Resetting")         │
  │ emit stateChanged(Resetting);                        │
  │   ↓                                                  │
  │ [UI]: 状态栏 "正在复位..." (黄色)                    │
  └─────────────────────────────────────────────────────┘
  ↓

  ┌─ Resetting 内部执行复位序列 ─────────────────────────┐
  │ onEnterState(Resetting):                             │
  │                                                     │
  │ (a) 清除报警:                                        │
  │     AlarmManager::clearAll();                        │
  │       // 清除所有已确认的活跃报警                     │
  │       // 活跃报警表清空                              │
  │                                                     │
  │ (b) 复位设备:                                        │
  │     for each driver:                                 │
  │         driver->resetAlarm();                        │
  │         // 清除驱动器报警位                           │
  │         // 重新使能轴                                 │
  │     for each axis:                                   │
  │         axis->clearAlarm();                          │
  │         axis->servoOn(true);                         │
  │         → ioMap.axisData[i].controlWord = CTRL_SERVO_ON│
  │                                                     │
  │ (c) 复位工站:                                        │
  │     for each station:                                │
  │         station->handleCommand(Reset);               │
  │         ↓                                            │
  │         [PickStation]: Aborted → Resetting → Idle    │
  │           m_flowExecutor->reset();                   │
  │             // 清除中断记录                           │
  │             // mCurrentNode = StartNode              │
  │             // m_state = Idle                        │
  │           m_needHoming = true;  // ⚠️ 需要重新回零!   │
  │                                                     │
  │ (d) 检查复位完成:                                    │
  │     if (allStationsInIdle() &&                       │
  │         allAxesServoOn() &&                          │
  │         noActiveAlarms()) {                           │
  │         → 自动转换到 Idle                            │
  │     }                                                │
  └─────────────────────────────────────────────────────┘
```

### 5.4 T=15010.5ms：系统级 Resetting → Idle

```
  ┌─ 进入 Idle ─────────────────────────────────────────┐
  │ m_state = Idle                                      │
  │ m_mode = Manual                                     │
  │                                                     │
  │ TagEngine::write("SystemState", "Idle")              │
  │ TagEngine::write("SystemMode", "Manual")             │
  │ TagEngine::write("NeedHoming", true)  // 需要回零    │
  │ emit stateChanged(Idle);                             │
  │   ↓                                                  │
  │ [UI]:                                                │
  │   - 状态栏: "● 就绪 (手动)" (绿色)                   │
  │   - 启动按钮禁用（需先回零）                          │
  │   - 回零按钮启用 + 闪烁提示                           │
  │   - 日志: "[INFO] 系统复位完成 @ T=15010.5ms"       │
  └─────────────────────────────────────────────────────┘

此时系统状态:
  PackML = Idle
  所有轴: 伺服已使能，但位置可能不准 → NeedHoming=true
  所有报警: 已清除
  流程执行器: Idle，已重置到起始节点
  可以: 手动操作 / 回零 / 回零后启动
```

### 5.5 复位流程时序总结

```
T=15010.0ms  复位按钮点击
T=15010.1ms  系统级 Aborted → Resetting
T=15010.2ms  清除报警
T=15010.3ms  驱动复位 + 轴使能
T=15010.4ms  工站复位
T=15010.5ms  系统级 → Idle

特点:
  ✅ 复位是安全恢复过程
  ✅ 清除所有报警状态
  ✅ 重新使能设备
  ✅ 标记 NeedHoming（急停后位置可能不准）
  复位延迟: ~500μs
```

---

## 六、暂停/恢复流程数据流模拟

### 场景：运行中暂停

```
T=8000ms : 系统在 Execute 状态
T=8000ms : 操作员点击"⏸暂停"按钮
T=8500ms : 操作员点击"▶恢复"按钮
```

### 6.1 T=8000ms：暂停命令

```
[UI] "⏸暂停" 按钮点击
  ↓
[CommandRouter] dispatch("Hold", {})
  → SystemStateManager::handleCommand(PackMLCommand::Hold)

[L3] SystemStateManager:
  当前: Execute
  转换: transTable[Execute][Hold] = Holding ✅
  
  ┌─ Execute → Holding → Held ──────────────────────────┐
  │                                                     │
  │ Step 1: 进入 Holding (正在暂停)                      │
  │   m_state = Holding                                 │
  │   TagEngine::write("SystemState", "Holding")         │
  │                                                     │
  │ Step 2: 执行暂停操作                                 │
  │   // 与 Stop 不同，Hold 不停止运动！                  │
  │   // 只暂停流程推进，运动继续到位                     │
  │   for each station:                                  │
  │       station->handleCommand(Hold);                  │
  │       ↓                                              │
  │       [PickStation]:                                 │
  │         Execute → Holding → Held                     │
  │         m_flowExecutor->pause();                     │
  │           // 标记 m_paused = true                    │
  │           // 当前节点完成后不推进                     │
  │           // 如果在 WaitCondition, 立即暂停           │
  │           // 如果在运动中, 运动继续但下一节点不执行    │
  │                                                     │
  │ Step 3: 检查所有工站已暂停                            │
  │   if (allStationsInHeld()) {                         │
  │       m_state = Held                                 │
  │       TagEngine::write("SystemState", "Held")        │
  │   }                                                  │
  └─────────────────────────────────────────────────────┘
  
[UI]:
  状态栏: "⏸ 已暂停" (黄色)
  恢复按钮启用
```

### 6.2 T=8000ms~8500ms：暂停状态（保持）

```
=== 暂停期间的扫描周期 ===

每个 1ms 周期:
  Phase 1: exchangeInput (正常读取硬件状态)
  Phase 2: Logic Scan
    SystemStateManager::onTick():
      m_state = Held → 无自动转换
    
    PickStation::onExecuteScan():
      m_state = Held
      m_flowExecutor->onTick():
        // m_paused = true
        // 不推进节点
        // 但仍执行当前节点的检查（如 isInPosition）
        // 这样恢复时可以立即知道是否到位
    
    AlarmChecker: 正常运行（暂停时仍需检测报警）
    ScopeSampler: 正常采样
  
  Phase 3: exchangeOutput (正常输出)
  
注意:
  暂停不停止运动！当前运动指令仍会执行到位。
  只是流程不推进到下一节点。
  这是 Hold 和 Stop 的关键区别。
```

### 6.3 T=8500ms：恢复命令

```
[UI] "▶恢复" 按钮点击
  ↓
[CommandRouter] dispatch("Unhold", {})
  → SystemStateManager::handleCommand(PackMLCommand::Unhold)

[L3] SystemStateManager:
  当前: Held
  转换: transTable[Held][Unhold] = Unholding ✅
  
  ┌─ Held → Unholding → Execute ────────────────────────┐
  │                                                     │
  │ Step 1: m_state = Unholding                         │
  │ Step 2: 恢复工站                                    │
  │   for each station:                                  │
  │       station->handleCommand(Unhold);                │
  │       ↓                                              │
  │       [PickStation]:                                 │
  │         Held → Unholding → Execute                   │
  │         m_flowExecutor->resume();                    │
  │           // m_paused = false                        │
  │           // 下一个 tick 正常推进节点                 │
  │ Step 3: m_state = Execute                            │
  │   TagEngine::write("SystemState", "Execute")         │
  └─────────────────────────────────────────────────────┘
  
[UI]:
  状态栏: "▶ 自动运行中" (绿色)
  恢复按钮禁用，暂停按钮启用
```

### 6.4 暂停/恢复时序总结

```
暂停延迟: <1ms (只设置标志位)
恢复延迟: <1ms (只清除标志位)

关键区别:
  ┌──────────┬──────────────────┬──────────────────────┐
  │          │ Hold (暂停)      │ Stop (停止)          │
  ├──────────┼──────────────────┼──────────────────────┤
  │ 运动状态  │ 继续到位         │ 减速停止             │
  │ 流程状态  │ 暂停推进         │ 停止                 │
  │ 恢复方式  │ Unhold直接继续   │ 需重新Start          │
  │ 输出状态  │ 保持             │ 关闭                 │
  │ 伺服状态  │ 保持使能         │ 保持使能             │
  └──────────┴──────────────────┴──────────────────────┘
```

---

## 七、状态转换完整性验证

### 7.1 所有合法转换路径

```
从 Idle:
  Idle + Start    → Starting     ✅ (场景: 启动)
  Idle + Stop     → (无意义,忽略) ⚠️ 应明确拒绝或忽略
  Idle + Abort    → Aborting     ✅ (场景: Idle时急停)

从 Starting:
  Starting + (自动) → Execute   ✅ (启动序列完成)
  Starting + Stop  → Stopping    ✅ (启动中取消)
  Starting + Abort → Aborting    ✅

从 Execute:
  Execute + Stop   → Stopping   ✅ (场景: 正常停止)
  Execute + Hold   → Holding    ✅ (场景: 暂停)
  Execute + Abort  → Aborting   ✅ (场景: 运行中急停)
  Execute + Complete → Completing ✅ (工艺完成自动)

从 Hold/Held:
  Held + Unhold    → Unholding  ✅ (场景: 恢复)
  Held + Stop      → Stopping   ✅ (暂停时停止)
  Held + Abort     → Aborting   ✅

从 Stopping/Stopped:
  Stopping + (自动) → Stopped   ✅
  Stopped + Reset   → Idle      ✅ (从停止复位)

从 Aborting/Aborted:
  Aborting + (自动) → Aborted   ✅
  Aborted + Reset   → Resetting ✅ (场景: 急停后复位)

从 Resetting:
  Resetting + (自动) → Idle     ✅ (复位完成)
```

### 7.2 发现的非法/未定义转换

```
⚠️ 问题1: Idle + Stop 未定义
   场景: 系统已空闲，操作员误点停止
   当前: 未定义行为
   建议: 忽略（Idle已经停止），记录日志

⚠️ 问题2: Stopping + Hold 未定义
   场景: 正在停止过程中按暂停
   建议: 拒绝（正在停止无法暂停），或忽略

⚠️ 问题3: Stopped + Start 未定义
   场景: 从 Stopped 直接启动（不经 Reset）
   建议: 拒绝，必须先 Reset 到 Idle
         或自动转换: Stopped + Start → (Reset) → Idle → Starting

⚠️ 问题4: Aborted + Start 必须拒绝
   场景: 急停状态未复位就启动
   建议: 强制拒绝，必须先 Reset
```

### 7.3 状态机数据一致性检查表

```
┌────────┬────────────┬────────────┬────────────┬────────────┬───────────┐
│ 状态   │ 轴运动     │ 伺服使能   │ 流程执行   │ 输出(DO)   │ 报警影响  │
├────────┼────────────┼────────────┼────────────┼────────────┼───────────┤
│ Idle   │ 禁止       │ 可手动     │ 不执行     │ 保持       │ 无        │
│ Starting│ 禁止      │ 使能       │ 加载中     │ 保持       │ 无        │
│ Execute │ 允许       │ 使能       │ 推进中     │ 活跃       │ Error→Hold│
│ Holding │ 允许到位   │ 使能       │ 暂停       │ 保持       │ -         │
│ Held    │ 禁止新运动 │ 使能       │ 暂停       │ 保持       │ -         │
│ Unholding│ 允许     │ 使能       │ 恢复       │ 活跃       │ -         │
│ Stopping│ 减速中     │ 使能       │ 停止       │ 关闭       │ -         │
│ Stopped │ 禁止       │ 使能       │ Idle       │ 关闭       │ -         │
│ Aborting│ 急停中     │ 锁定       │ Abort      │ 断电       │ -         │
│ Aborted │ 禁止       │ 锁定       │ Aborted    │ 断电       │ -         │
│Resetting│ 禁止       │ 恢复使能   │ Reset      │ 保持断电   │ 清除      │
└────────┴────────────┴────────────┴────────────┴────────────┴───────────┘
```

---

## 八、双层状态机同步验证

### 8.1 系统级与工站级状态同步

```
场景: 系统级 Execute，某个工站报警触发 Hold

T=0: 
  SystemState = Execute
  PickStation = Execute
  BondStation = Execute
  
T=1ms: PickStation 触发 Error 级报警（跟随误差超限）
  AlarmManager.raise(Error, "PickAxis跟随误差超限")
  ↓
  Error级处理规则（文档5.5章）:
    工站级 Stop + 系统级 Hold
  
  执行:
    PickStation: Execute → Stopping → Stopped (工站停止)
    SystemState: Execute → Holding → Held (系统暂停)
    BondStation: Execute → (收到系统级Hold广播) → Holding → Held
    InspectStation: 同样 → Held
  
  问题: BondStation 和 InspectStation 并没有报警，为什么也被暂停？
  回答: 因为系统级进入 Held，广播 Hold 到所有工站
        这是 PackML 的设计理念——一个工站的 Error 影响整个系统
  
  数据流:
    AlarmManager.raise(Error)
      → SystemStateManager::handleAlarm(Error)
        → SystemStateManager: Execute → Hold
          → 广播 Hold 到所有工站
            → PickStation: 已在 Stopping（自己触发的）
            → BondStation: Execute → Hold
            → InspectStation: Execute → Hold
  
  结果:
    SystemState = Held
    PickStation = Stopped (独立停止)
    BondStation = Held (被系统级暂停)
    InspectStation = Held
```

### 8.2 同步时序

```
T=0μs      PickStation 检测到跟随误差超限
T=1μs      AlarmChecker 触发报警
T=5μs      AlarmManager 处理 Error 级
T=10μs     通知 SystemStateManager
T=15μs     SystemStateManager: Execute → Holding
T=20μs     广播 Hold 到 BondStation, InspectStation
T=25μs     BondStation: → Holding → Held
T=30μs     InspectStation: → Holding → Held
T=35μs     SystemStateManager: → Held (所有工站已暂停)
T=40μs     TagEngine 更新 + UI 更新

同步延迟: <40μs ✅
```

---

## 九、状态机验证总结

### 9.1 合理性评分

```
┌─────────────────────┬──────┬───────────────────────────────┐
│ 验证维度            │ 评分 │ 说明                          │
├─────────────────────┼──────┼───────────────────────────────┤
│ 启动流程            │ 10   │ 全链路<1ms，无死锁             │
│ 正常停止            │ 9    │ 优雅减速，需定义 Stop/Idle 边界│
│ 急停流程            │ 9    │ 安全优先，延迟需修正文档       │
│ 复位流程            │ 9    │ NeedHoming 设计合理            │
│ 暂停/恢复           │ 10   │ 与 Stop 区别明确              │
│ 双层同步            │ 9    │ 传播延迟<40μs                  │
│ 转换完整性          │ 8    │ 4个未定义转换需补充            │
├─────────────────────┼──────┼───────────────────────────────┤
│ 总体                │ 9.1  │ 状态机设计完整可靠             │
└─────────────────────┴──────┴───────────────────────────────┘
```

### 9.2 发现的问题与建议

```
┌────┬────────────────────────┬────────┬──────────────────────────────┐
│ #  │ 问题                   │ 严重度 │ 建议                         │
├────┼────────────────────────┼────────┼──────────────────────────────┤
│ 1  │ Idle+Stop 未定义       │ 低     │ 忽略+记录日志                │
│ 2  │ Stopping+Hold 未定义   │ 低     │ 拒绝（正在停止）             │
│ 3  │ Stopped+Start 未定义   │ 中     │ 拒绝，必须先Reset            │
│ 4  │ Aborted+Start 拒绝     │ 高     │ 强制拒绝+报警                │
│ 5  │ 急停延迟文档不一致     │ 中     │ 区分检测/总延迟              │
│ 6  │ Hold vs Stop 输出差异  │ 中     │ 明确 Hold保持/Stop关闭       │
│ 7  │ 工站报警影响其他工站   │ 低     │ PackML标准行为，文档需说明   │
│ 8  │ NeedHoming 未在状态机  │ 中     │ 增加回零检查到启动前置条件   │
│    │ 层面定义               │        │                              │
└────┴────────────────────────┴────────┴──────────────────────────────┘
```

### 9.3 关键结论

```
✅ PackML 双层状态机设计完整，覆盖了所有标准场景
✅ 启动延迟 <1ms，满足实时性要求
✅ 急停路径独立于扫描周期，安全优先级最高
✅ 暂停/恢复与停止的区别明确（Hold保持，Stop关闭）
✅ 双层同步延迟 <40μs，可接受
✅ 复位流程包含 NeedHoming 检查，安全合理

建议将8个发现的问题补充到全框架文档第5.4章，然后开始编码实现。
```
