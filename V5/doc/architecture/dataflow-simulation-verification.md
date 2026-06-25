# Aeterna V5 — 数据流仿真验证

> 通过6个典型输入事件场景，追踪数据从输入到输出在全9层架构中的流转路径，
> 验证各层接口一致性、数据完整性、时序合理性，暴露潜在设计缺陷。

---

## 验证方法论

### 仿真模型

```
仿真假设：
  - 硬件驱动：SimulationDriver（物理模型仿真）
  - 扫描周期：1ms（ScanEngine）
  - 轴数：2（PickAxis=axis0, BondAxis=axis1）
  - IO：DI[0]=急停, DI[1]=安全门, DI[2]=取料传感器, DO[0]=取料真空
  - 工站：DieBonderStation（固晶工站）

验证维度：
  ┌─────────────┬──────────────────────────────────────────┐
  │ 维度        │ 检查内容                                  │
  ├─────────────┼──────────────────────────────────────────┤
  │ 数据完整性  │ 每个输入是否都能到达正确的输出             │
  │ 接口一致性  │ 上下层接口参数是否匹配                    │
  │ 时序合理性  │ 是否存在死锁/饿死/竞态                    │
  │ 状态机一致  │ PackML状态转换是否完整                    │
  │ 线程安全    │ 多线程访问IOMap是否安全                   │
  │ 降级路径    │ 异常时是否有合理的fallback                │
  └─────────────┴──────────────────────────────────────────┘
```

### 全局初始状态

```
启动后系统状态快照：
  L2 ServiceBus:     全部服务 Started
  L3 TaskScheduler:  全部任务 Running
  L3 ScanEngine:     周期1ms，第0个周期
  L4 SimulationDriver: 已连接，8轴，32DI/32DO
  L5 IOMap:          axisData[0..1]全零, DI/DO全零
  L6 DeviceList:     PickAxis(axis0), BondAxis(axis1), PickVacuum(DO0.0)
  L7 FlowExecutor:   Idle
  L8 DieBonderStation: PackML=Idle, 未回零
  L9 Process:        未启动
```

---

## 场景1：操作员点击"启动"按钮（UI输入事件）

### 事件描述
```
T=-∞ : 系统处于 Idle 模式，所有轴已回零完成
T=0   : 操作员在 MainWindow 点击"▶启动"按钮
```

### 全链路数据流追踪

```
=== T=0μs：UI 事件产生 ===

[L2 MVC] MainWindowController
  用户动作: "actionStart" 被触发
  → BaseController 通过 QMetaObject::invokeMethod 分发
  → 调用 SystemModel::requestStart()

[L2 Model] SystemModel
  → emit commandRequested("Start")
  ↓

[L2 CommandRouter]
  收到命令 "Start"
  查找注册表: handlers["Start"] = [](params) { ... }
  执行 handler:
    → SystemStateManager::handleCommand(PackMLCommand::Start)
  ↓

[L3 StateMachine] SystemStateManager
  当前状态: Idle
  收到命令: Start
  PackML 转换表检查: Idle + Start → Starting (合法)
  → setState(PackMLState::Starting)
  → 记录转换日志
  → emit stateChanged(Starting)
  ↓
  继续自动转换: Starting → Execute (PackML标准自动推进)
  → setState(PackMLState::Execute)
  → emit stateChanged(Execute)
  ↓

[L3 状态广播]（通过 TagEngine）
  TagEngine::write("SystemMode", "Auto")
  TagEngine::write("SystemState", "Execute")
  → 触发订阅者:
    - UI 的 ModeLabel 更新为 "Auto"
    - UI 的 StateLabel 更新为 "Execute"（绿色）
    - AlarmPanel 记录 "系统进入自动运行"
  ↓

=== T=100μs：命令转发到工站 ===

[L3 FlowExecutor]
  收到 SystemStateManager 的 "Execute" 通知
  → 加载 flow/die-bonder-flow.json
  → 解析流程图: Start→MoveAbs→WaitDI→...
  → setState(Running)
  → mCurrentNode = StartNode
  ↓

=== T=200μs：第一个扫描周期开始 ===

[L3 ScanEngine] 周期 #1 (T=0~1ms)
  Phase 1: Input Exchange
    SimulationDriver::exchangeInput(&ioMap)
    → 读取仿真物理模型:
      axis0.actualPos = 0.000mm (初始位置)
      axis0.statusWord = 0x0003 (使能+到位)
      DI[0] = 0 (急停未触发)
      DI[2] = 0 (取料传感器无料)
    → 写入 IOMap.InputArea
  ↓

  Phase 2: Logic Scan
    FlowExecutor::onTick():
      节点 StartNode → 直接跳到下一节点
      下一节点 = MoveAbs(axis="PickAxis", pos=120.5, vel=100)
      ↓
      MoveAbs 节点执行:
        DeviceList::axis("PickAxis") → ServoAxis* (axis0)
        pickAxis->moveTo(120.5, 100)
        ↓
    [L6 ServoAxis]
      moveTo(120.5, 100):
        m_ioMap->setAxisTarget(m_axisId=0, 120.5, 100)
          → ioMap.axisData[0].targetPos = 120.5
          → ioMap.axisData[0].targetVel = 100
        m_ioMap->setAxisControl(0, CTRL_START_MOVE)
          → ioMap.axisData[0].controlWord = 0x0001
      ↓ (非阻塞，立即返回)
    
    FlowExecutor 推进: mCurrentNode = WaitCondition(PickAxis.isInPosition)
    ↓
    
    Station::onExecuteScan():
      DieBonderStation 状态机检查 PackML=Execute → 正常
  ↓

  Phase 3: Output Exchange
    SimulationDriver::exchangeOutput(&ioMap)
    → 读取 IOMap.OutputArea:
      axis0.targetPos = 120.5
      axis0.targetVel = 100
      axis0.controlWord = 0x0001 (启动运动)
    → 写入仿真物理模型:
      simAxis[0].targetPos = 120.5
      simAxis[0].targetVel = 100
      simAxis[0].active = true
  ↓

  Phase 4: Watchdog
    周期耗时: ~50μs < 1000μs ✅ 正常
    急停检查: DI[0]=0 ✅ 正常
  ↓

=== T=1ms~3ms：轴运动中（仿真物理模型）===

[L3 ScanEngine] 周期 #2 (T=1~2ms)
  Phase 1: exchangeInput
    仿真物理模型计算:
      simPos += simVel * dt = 0 + 100mm/s * 1ms = 0.1mm
    → ioMap.axisData[0].actualPos = 0.1mm
    → ioMap.axisData[0].statusWord = 0x0002 (运动中，未到位)
  ↓
  Phase 2: Logic Scan
    FlowExecutor: 当前节点=WaitCondition
    → pickAxis.isInPosition() 读 IOMap.axisData[0].statusWord
    → bit1=0 (未到位) → false
    → 不推进，等待下一周期
  ↓
  Phase 3: exchangeOutput (无新指令)

... 重复 ~1200 个周期 ...

=== T=1205ms：到位（仿真）===

[L3 ScanEngine] 周期 #1206
  Phase 1: exchangeInput
    仿真物理模型:
      simPos ≈ 120.5mm (到达目标)
      statusWord |= bit0 (到位标志)
    → ioMap.axisData[0].actualPos = 120.499mm
    → ioMap.axisData[0].statusWord = 0x0003 (使能+到位)
  ↓
  Phase 2: Logic Scan
    FlowExecutor: WaitCondition 节点
    → pickAxis.isInPosition() = true ✅
    → 推进到下一节点: SetDO(PickVacuum, ON)
    ↓
    SetDO 节点执行:
      DeviceList::digitalOut("PickVacuum") → DigitalOutput* (DO0.0)
      → dout->on()
      → ioMap.dioData.outputs[0] |= (1<<0)  // DO[0.0]=1
    → 推进到下一节点: Delay(500ms)
  ↓
  Phase 3: exchangeOutput
    → DO[0.0] = 1 (开真空，仿真)
  ↓

=== UI 更新（异步，100ms 定时器）===

[L2 View] StationDashboard
  100ms 定时器触发:
    读取 TagEngine:
      "SystemState" = "Execute"
      "PickAxis.Pos" = 120.499mm (从IOMap读取后写入Tag)
    → 更新 UI 标签
    → replot 示波器（如果有通道绑定 PickAxis.Pos）
```

### 场景1验证结论

```
✅ 数据完整性：UI点击 → 命令路由 → 状态机 → 流程执行 → IOMap写入 → 驱动输出
   全链路贯通，无断点

✅ 接口一致性：
   CommandRouter::dispatch("Start") ↔ SystemStateManager::handleCommand(Start) ✅
   FlowExecutor MoveAbs节点参数 ↔ ServoAxis::moveTo(pos, vel) ✅
   ServoAxis → IOMap.setAxisTarget ↔ Driver.exchangeOutput 读 targetPos ✅

✅ 时序合理性：
   命令传递延迟: <100μs (UI→Model→Router→StateMachine)
   首次指令下发: 在第1个扫描周期的Phase 2内完成
   到位检测延迟: ≤1ms (下一个扫描周期即可检测)
   无死锁/竞态: 流程节点非阻塞，IOMap无锁

✅ 线程安全：
   UI线程写 SystemModel → 通过信号槽（QueuedConnection）到扫描线程
   扫描线程独占 Phase 2 的 IOMap 读写
   驱动线程独占 Phase 1/3 的 IOMap 读写
   时序保证：Phase 2 不会和 Phase 1/3 同时执行

⚠️ 发现问题1：TagEngine 的写入时机未明确
   问题: "PickAxis.Pos" 何时写入 TagEngine？文档未定义
   影响: UI 读取的可能是旧数据
   建议: 在 Phase 2 结束后，由 ScanEngine 统一将关键 IOMap 字段同步到 TagEngine

⚠️ 发现问题2：FlowExecutor 启动延迟
   问题: SystemStateManager 进入 Execute 后，FlowExecutor 的启动
         是同步还是下一个扫描周期？
   建议: 明确定义为"下一个扫描周期的 Phase 2"，避免同步调用的栈溢出风险
```

---

## 场景2：急停按钮按下（安全关键事件）

### 事件描述
```
T=5000ms : 系统自动运行中（PackML=Execute），固晶工站正在执行 Pick 流程
T=5000ms : 急停按钮被按下（硬件 DI[0] 从 0→1）
```

### 全链路数据流追踪

```
=== T=5000ms：硬件输入（最高优先级线程）===

[L3 Watchdog任务] 核0线程（优先级99，周期10ms）
  T=5000.000ms: Watchdog::onTick()
  → 读取 IOMap DI（注意：Watchdog 独立读硬件，不等扫描周期）
  
  ⚠️ 关键路径分析：
  方案A（当前设计）：Watchdog 读 IOMap.InputArea
    → 但 IOMap.InputArea 由 EtherCatMaster（125μs）更新
    → 最坏延迟: 125μs（等下一个 EtherCAT 周期）
  
  方案B（更安全）：Watchdog 直接读硬件 DI
    → 零延迟，但违反"IOMap唯一数据源"原则
  
  假设采用方案A：
  T=5000.125ms: EtherCatMaster::exchangeInput 写入 IOMap.DI[0]=1
  T=5000.130ms: Watchdog::onTick() 读到 DI[0]=1
  ↓

[L3 Watchdog] 检测到急停
  → EmergencyStop::trigger()
  ↓

=== T=5000.130ms：紧急处理（级联触发）===

  第1步：驱动层紧急停止（最高优先级）
    → driver->emergencyStop()
    → SimulationDriver:
      所有轴 simVel = 0
      所有轴 simActive = false
      所有 DO = 0 (断电安全)
    → 雷赛真实驱动:
      dmc_emg_stop(card)  // 硬件急停
    耗时: <10μs ✅
  ↓

  第2步：状态机 Abort
    SystemStateManager::handleCommand(PackMLCommand::Abort)
    当前状态: Execute
    转换: Execute + Abort → Aborting → Aborted
    → setState(Aborting)
    → setState(Aborted)
    → emit stateChanged(Aborted)
    耗时: <5μs
  ↓

  第3步：工站停止
    → for each station: station->onAbort()
    DieBonderStation::onAbort():
      FlowExecutor::abort()
      → mCurrentNode = nullptr
      → setState(Aborted)
      → 记录中断位置（用于恢复）
    耗时: <10μs
  ↓

  第4步：报警记录
    AlarmManager::raise({
      level: Critical,
      code: "EMERGENCY_STOP",
      message: "急停按钮触发",
      timestamp: 5000.130ms
    })
    → 加入活跃报警表
    → 加入历史报警表
    → emit alarmRaised(Critical)
    → UI AlarmPanel 更新（红色闪烁）
  ↓

=== T=5000.140ms：UI 更新（异步）===

  TagEngine 立即更新（信号槽）:
    "SystemState" = "Aborted" (红色)
    "EmergencyStop" = true
  → 所有订阅的 UI 控件更新
  → MainWindow 状态栏变红，显示"!!急停!!"
  → 所有工站 Dashboard 显示"ABORTED"
  ↓

  AlarmPanel（事件驱动）:
    立即收到 alarmRaised 信号
    → 添加到报警列表顶部
    → 播放报警音
    → 日志记录: "[CRITICAL] 急停按钮触发 @ T=5000ms"
```

### 场景2验证结论

```
✅ 安全关键路径延迟：
   硬件DI变化 → Watchdog检测: ≤125μs (等EtherCAT周期)
   Watchdog → 驱动急停: <10μs
   Watchdog → 状态机Abort: <5μs
   总计: <140μs ✅ 远优于"<10μs"目标（文档第16章优化#14）
   
   ⚠️ 注意: 文档声称"<10μs"，但实际包含 EtherCAT 周期等待(125μs)
   建议: 文档修正为"<150μs（含EtherCAT周期）"或采用方案B直接读硬件

✅ 级联触发的顺序正确：
   驱动急停（物理安全）→ 状态机Abort（逻辑安全）→ 工站停止 → 报警记录
   物理安全优先于逻辑处理 ✅

✅ 所有输出断电：
   急停后 DO 全部清零（真空/阀门关闭）✅ 符合安全规范

✅ PackML 状态转换完整：
   Execute → Aborting → Aborted → (Resetting → Idle) 恢复路径完整

⚠️ 发现问题3：Watchdog 读 IOMap 的竞态
   问题: Watchdog(10ms周期,核0) 和 EtherCatMaster(125μs周期,核0) 在同一核
         如果 Watchdog 正好读 DI[0] 时 EtherCatMaster 正在写 → 可能读到旧值
   分析: 由于在同一核，是串行执行，不会真正并发 → 无竞态
   但如果未来分到不同核 → 需要无锁保护
   建议: 文档明确"核内串行执行保证一致性"

⚠️ 发现问题4：恢复流程未定义急停后的轴状态
   问题: 急停后所有轴位置可能丢失（电机断电漂移）
         Resetting → Idle 后如何重新校准？
   建议: 增加 "AbortRecovery" 流程定义
```

---

## 场景3：手动模式 JOG+ 按下（调试事件）

### 事件描述
```
T=0 : 系统在 Manual 模式，操作员在 ManualDebugPanel 选 "PickAxis"，按住 JOG+ 按钮
T=0~2000ms : 持续按住
T=2000ms : 松开按钮
```

### 全链路数据流追踪

```
=== T=0μs：UI 事件 ===

[L4 调试层] ManualDebugPanel
  按钮事件: jogPlusPressed()
  ↓ 安全检查 checkSafety():
    1. 系统模式 == Manual ✅
    2. 急停未触发 (DI[0]=0) ✅
    3. 安全门已关 ✅
    4. 无活跃报警 ✅
    5. 目标在软限位内 ✅
    6. 轴已使能 ✅
  → 全部通过，允许运动
  ↓

  发送命令（通过 CommandRouter 统一路径）:
  emit jogStartRequested("PickAxis", direction=+1, speed=50)
  ↓

[L2 CommandRouter]
  handlers["JogStart"] = [](params) {
    axis = DeviceList::axis(params["axis"])
    axis->jogStart(params["dir"], params["speed"])
  }
  ↓

[L6 ServoAxis] jogStart(+1, 50)
  → ioMap.axisData[0].targetVel = 50 (JOG速度)
  → ioMap.axisData[0].controlWord = CTRL_JOG_PLUS (0x0010)
  → (非阻塞，立即返回)
  ↓

=== T=0ms~1ms：驱动执行 ===

[L3 ScanEngine] 周期 #1
  Phase 1: exchangeInput
    axis0.actualPos = 0.0mm
  Phase 2: Logic Scan
    Station::onExecuteScan():
      PackML=Manual → 跳过自动逻辑（手动模式不执行Flow）
  Phase 3: exchangeOutput
    读取 controlWord = CTRL_JOG_PLUS
    → SimulationDriver: simAxis[0].jogMode = true, jogDir = +1, jogVel = 50
  ↓

=== T=1ms~2000ms：持续运动（每个周期推进）===

周期 #2 (T=1ms):
  Phase 1: simPos += 50mm/s * 1ms = 0.05mm
  → ioMap.axisData[0].actualPos = 0.05mm
  Phase 3: controlWord 仍为 CTRL_JOG_PLUS（未被清除）
  → 持续运动

周期 #2000 (T=2000ms):
  simPos = 0.05 * 2000 = 100.0mm
  → ioMap.axisData[0].actualPos = 100.0mm

  UI 更新（每50ms）:
    ManualDebugPanel::onStatusTimer():
      → 读 ioMap.axisData[0].actualPos = 最新位置
      → 显示: "位置: 100.000mm  速度: 50.0mm/s"
      → 示波器（如果绑定 PickAxis.Pos）实时绘制上升曲线
  ↓

=== T=2000ms：松开按钮 ===

[L4 ManualDebugPanel]
  按钮事件: jogPlusReleased()
  ↓
  emit jogStopRequested("PickAxis")
  ↓

[L2 CommandRouter]
  handlers["JogStop"] = [](params) {
    axis = DeviceList::axis(params["axis"])
    axis->jogStop()
  }
  ↓

[L6 ServoAxis] jogStop()
  → ioMap.axisData[0].controlWord = CTRL_STOP (0x0020)
  ↓

[L3 ScanEngine] 下一个周期
  Phase 3: exchangeOutput
    → controlWord = CTRL_STOP
    → SimulationDriver: simAxis[0].jogMode = false, simVel = 0
  ↓

下一个周期:
  Phase 1: simPos 不变, statusWord |= bit0 (到位)
  → axis0.actualPos = 100.0mm (停止位置)
```

### 场景3验证结论

```
✅ 手动与自动走相同命令路径：
   ManualDebugPanel → CommandRouter → ServoAxis → IOMap → Driver
   与 FlowExecutor → ServoAxis → IOMap → Driver 完全一致 ✅

✅ JOG 安全机制：
   按住运动、松开停止（press-and-release）✅
   安全联锁6项检查 ✅

✅ 手动模式不执行自动流程：
   PackML=Manual 时 Station::onExecuteScan 跳过 Flow ✅

⚠️ 发现问题5：JOG 期间安全条件变化未持续检查
   问题: JOG 开始时检查了安全条件，但 JOG 持续期间
         如果急停被按下，依赖 Watchdog 而非 JOG 循环检查
   分析: Watchdog 会在 125μs 内急停，这是可接受的
   建议: 在 ManualDebugPanel 的 50ms 定时器中增加 checkSafety()，
         如果变为不安全则自动 jogStop()

⚠️ 发现问题6：JOG 到软限位边界的处理
   问题: 如果 JOG 到正软限位，谁负责停止？
   方案A: 驱动层硬件限位停止（可靠但可能超程）
   方案B: IOMap 层检查（软件限位）
   建议: 文档明确"软限位检查在 ServoAxis::jogStart 中预检，
         硬限位由驱动层保障"，双层保护

✅ UI 刷新与运动解耦：
   运动: 每毫秒推进（扫描周期）
   显示: 每50ms刷新（定时器）
   示波器: 每毫秒采样，每16ms渲染 ✅ 无卡顿
```

---

## 场景4：固晶完整工艺周期（端到端数据流）

### 事件描述
```
系统自动运行中，追踪一颗芯片从取料到检测的完整数据流
目标: 验证 L9→L1 全链路数据一致性
```

### 全链路数据流追踪（单颗芯片）

```
初始状态:
  PickAxis(axis0): pos=0.0mm (安全高度)
  BondAxis(axis1): pos=0.0mm
  DO[0.0]=0 (真空关闭)
  Flow: Start → [1.PickApproach] → [2.PickWaitArrival] → 
        [3.PickVacuumOn] → [4.PickLift] → [5.VisionMove] →
        [6.VisionCapture] → [7.BondMove] → [8.BondDescend] →
        [9.BondPlace] → [10.BondLift] → [11.InspectCapture] → End

===================================================================
节点1: PickApproach (MoveAbs PickAxis, target=-20mm, vel=200)
===================================================================
Tick#0 Phase2:
  FlowExecutor 解析 MoveAbs 节点
  → pickAxis.moveTo(-20, 200)
  → ioMap.axisData[0].targetPos = -20.0
  → ioMap.axisData[0].targetVel = 200
  → ioMap.axisData[0].controlWord = CTRL_START_MOVE
  → 推进到节点2

Tick#0 Phase3:
  Driver 读 Output → simAxis[0].targetPos=-20, active=true

Tick#1~100 Phase1:
  仿真: simPos += vel*dt = -0.2mm/period
  Tick#100: simPos = -20.0mm (到位)

Tick#100 Phase2:
  节点2 PickWaitArrival:
  pickAxis.isInPosition() → 读 statusWord bit0 = true ✅
  → 推进到节点3

===================================================================
节点3: PickVacuumOn (SetDO PickVacuum=ON)
===================================================================
Tick#100 Phase2:
  → dout->on()
  → ioMap.dioData.outputs[0] |= (1<<0)
  → 推进到节点4

Tick#100 Phase3:
  Driver: DO[0.0] = 1 (开真空)

Tick#101 Phase1:
  仿真: DI[2] (取料传感器) = 1 (模拟吸到料)
  → ioMap.dioData.inputs[0] |= (1<<2)

===================================================================
节点4: PickLift (MoveAbs PickAxis, target=0mm, vel=100)
===================================================================
Tick#101 Phase2:
  pickAxis.moveTo(0, 100)
  → ioMap.axisData[0].targetPos = 0.0
  → ioMap.axisData[0].controlWord = CTRL_START_MOVE
  → 推进到节点5 (等待到位)

Tick#101~300:
  仿真上升运动 simPos: -20→0mm

Tick#300 Phase2:
  节点5 PickWaitArrival: isInPosition()=true
  → 推进到节点6

===================================================================
节点6: VisionMove (MoveAbs BondAxis XY, target=alignPos)
节点7: VisionCapture (Call visionProcessing)
===================================================================
Tick#300~500:
  BondAxis 移动到视觉对位位置
  Tick#500: 到位

Tick#500 Phase2:
  节点7 视觉拍照:
  → Camera::trigger()
  → (视觉处理异步，5ms后返回)
  
Tick#505 Phase2:
  Camera::getResult() → offsetX=0.02mm, offsetY=-0.01mm, angle=0.5°
  → TagEngine::write("VisionOffsetX", 0.02)
  → 补偿到贴装位置: bondTarget += offset
  → 推进到节点8

===================================================================
节点8: BondMove (MoveAbs BondAxis, target=bondPos+offset)
节点9: BondDescend (MoveAbs BondZ, target=substrateHeight)
===================================================================
Tick#505~700:
  BondAxis 移动到补偿后的贴装位
Tick#700~800:
  BondZ 柔性下降 (SoftLand)
  Tick#800: 检测到力突变 (AI[0] > threshold)
  → SoftLand 返回接触位置

===================================================================
节点10: BondPlace (SetDO PickVacuum=OFF)
节点11: BondLift (MoveAbs BondZ, target=safeHeight)
===================================================================
Tick#800 Phase2:
  → dout->off()
  → ioMap.dioData.outputs[0] &= ~(1<<0)
  → 推进

Tick#800~900:
  BondZ 上升到安全高度

===================================================================
节点12: InspectCapture (Camera 拍照检测)
===================================================================
Tick#900 Phase2:
  Camera::trigger() → getResult() → OK/NG判定
  → TagEngine::write("LastInspectResult", "OK")
  → goodCount++ (或 badCount++)

===================================================================
End: 计数与统计
===================================================================
Tick#950:
  FlowExecutor 完成，回到 Start（循环）
  → TagEngine::write("CycleCount", cycleCount+1)
  → TagEngine::write("UPH", 计算值)
  → UI Dashboard 更新

总耗时: ~950ms (仿真，无优化)
优化后(文档第16章): ~90ms (理论40K UPH)
```

### 场景4验证结论

```
✅ 全链路数据流贯通：
   L9 Process(固晶流程定义)
   → L8 Station(PackML=Execute驱动FlowExecutor)
   → L7 Function(Pick/Place/SoftLand/VisionAlign 节点)
   → L6 Device(ServoAxis/Camera/Vacuum 操作)
   → L5 IOMap(targetPos/DO/控制字写入)
   → L4 Driver(exchangeOutput 批量写硬件)
   → 反向: L4 Driver(exchangeInput) → L5 IOMap → L6 查询 → L7 判断 → L8 推进 → L9 统计

✅ 非阻塞执行模型验证：
   每个 MoveAbs 节点发送后立即推进到 Wait 节点 ✅
   不阻塞扫描线程 ✅
   单线程跑完整工艺，无需多线程 ✅

✅ 数据一致性（正反向闭环）:
   写: Flow → ServoAxis → IOMap.targetPos → Driver → 硬件
   读: 硬件 → Driver → IOMap.actualPos → ServoAxis → Flow
   目标值与实际值在同一 IOMap 结构内 ✅

✅ 视觉数据补偿链路:
   Camera → offsetX/Y → TagEngine → Flow 读取 → 补偿到 BondMove 参数 ✅

✅ 计数与统计:
   goodCount/badCount 在工站内累加
   UPH 通过 TagEngine 暴露给 UI
   示波器可采样 CycleCount/UPH 趋势

⚠️ 发现问题7：视觉处理的时间归属不清
   问题: Camera::trigger() 是同步阻塞还是异步？
   文档说"视觉5ms处理"，如果同步则阻塞扫描周期5ms
   建议: 明确为异步（VisionProcessor独立任务，5ms周期，核3）
         Flow 节点用 WaitCondition 等待视觉结果就绪

⚠️ 发现问题8：SoftLand 的力采样与扫描周期不同频
   问题: ForceSenseTask 是100μs周期，ScanEngine 是1ms周期
         SoftLand 节点如何读取100μs级别的力数据？
   建议: ForceSenseTask 写入 IOMap.analogData.ai[0]
         SoftLand 节点读 IOMap（1ms粒度，可能漏检峰值）
         → 高精度场景应让 SoftLand 运行在 MotionPlanner 的250μs周期内
         → 文档需说明 SoftLand 有两种实现模式
```

---

## 场景5：报警触发与传播（异常事件）

### 事件描述
```
T=3000ms : 系统运行中，PickAxis 跟随误差超限（硬件异常）
          假设跟随误差 > 0.1mm (ioMap.axisData[0].followingError = 0.15mm)
```

### 全链路数据流追踪

```
=== T=3000ms：报警检测 ===

[L3 ScanEngine] 周期 #3000
  Phase 1: exchangeInput
    → ioMap.axisData[0].followingError = 0.15 (从硬件读取)
  ↓
  Phase 2: Logic Scan
    [L3 AlarmChecker] onTick():
      检查规则: alarm-config.json 中定义
      "FollowingError_PickAxis": {
        source: "axis(0).followingError",
        condition: "> 0.1",
        level: "Error"
      }
      → 0.15 > 0.1 → 触发！
  ↓

=== T=3000.1ms：报警触发 ===

[L3 AlarmManager]
  raise({
    id: "FE_PickAxis_001",
    level: Error,
    code: "FOLLOWING_ERROR",
    message: "PickAxis跟随误差超限: 0.15mm > 0.1mm",
    axisId: 0
  })
  ↓

  报警分级处理（Error级）:
    1. 工站级 Stop:
       → DieBonderStation::handleAlarm(alarm)
       → station.stop() (工站级停止，非急停)
       → FlowExecutor::pause() (暂停在当前节点)
       → PackML: Execute → Stopping → Stopped
    2. 系统级 Hold:
       → SystemStateManager::hold()
       → PackML: Execute → Hold (系统暂停)
    3. 记录:
       → 活跃报警表添加
       → 历史报警表添加
       → emit alarmRaised(Error)
  ↓

=== T=3000.2ms：UI 更新 ===

  TagEngine:
    "AlarmCount" = 活跃报警数
    "LastAlarm" = "PickAxis跟随误差超限"
  ↓
  AlarmPanel (事件驱动):
    立即收到 alarmRaised 信号
    → 列表添加红色条目
    → 播放警告音
    → 日志: "[ERROR] PickAxis跟随误差超限 @ T=3000ms"
  ↓
  StationDashboard:
    状态变为 "HOLD" (黄色)
    PickAxis 状态显示 "!!跟随误差!!"
  ↓
  示波器（如果绑定了 followingError 通道）:
    波形上出现明显的 0.15mm 峰值
    游标自动定位到报警时刻

=== 后续：操作员处理 ===

操作员看到报警 → 点击"确认报警"按钮
  → CommandRouter::dispatch("AcknowledgeAlarm", {id:"FE_PickAxis_001"})
  → AlarmManager::acknowledge("FE_PickAxis_001")
  → 状态: Active → Acknowledged

操作员排除故障（检查机械卡涩）→ 跟随误差恢复正常
  → 下一个扫描周期 ioMap.followingError = 0.02mm
  → AlarmChecker 检查: 0.02 < 0.1 → 条件不满足
  → AlarmManager::clear("FE_PickAxis_001")
  → 状态: Acknowledged → Cleared

操作员点击"复位":
  → SystemStateManager: Hold → Unhold → Execute
  → FlowExecutor::resume() 从暂停节点继续
```

### 场景5验证结论

```
✅ 报警生命周期完整:
   触发(Triggered) → 活跃(Active) → 确认(Acknowledged) → 清除(Cleared) ✅

✅ 分级传播正确:
   Error级 → 工站Stop + 系统Hold ✅ (符合文档第5.5章定义)
   未越级到 Critical（急停）✅

✅ 检测延迟:
   硬件异常 → IOMap更新(125μs) → AlarmChecker检测(1ms) → 触发报警
   总延迟: ≤1.125ms ✅ 可接受

✅ 恢复流程完整:
   确认 → 排除故障 → 自动清除 → 复位 → 继续 ✅

⚠️ 发现问题9：报警去重机制未定义
   问题: 如果跟随误差持续超标，每1ms触发一次 → 1000条/秒
   建议: AlarmManager 增加"去重"机制:
         同一 alarmCode 在 Active 状态时不重复触发

⚠️ 发现问题10：多报警同时触发的优先级
   问题: 如果同时触发 Error(工站A) + Warning(工站B)，谁先处理？
   建议: 按优先级队列处理，Critical > Error > Warning > Info
         同级按时间戳排序
```

---

## 场景6：配置热切换（运行时变更事件）

### 事件描述
```
T=0 : 系统运行中（SimulationDriver）
T=1000ms : 操作员修改 hardware-config.json，将 driver 从 "simulation" 改为 "leadshine"
          (模拟热切换硬件厂商)
```

### 全链路数据流追踪

```
=== T=1000ms：文件变更检测 ===

[L4 ConfigManager] QFileSystemWatcher
  检测到 hardware-config.json 变更
  → 防抖等待 500ms（避免多次触发）
  ↓

T=1500ms:
  → emit configChanged("hardware-config.json")
  ↓

=== T=1500ms：配置重载决策 ===

[L2 ConfigManager] handleConfigChange
  ⚠️ 关键决策：能否热切换？
  
  检查条件:
    1. 系统状态: PackML == Execute ? 
       → YES（正在运行）→ 拒绝热切换，提示"请先停止"
       → NO（Idle/Hold）→ 允许
    
  假设当前处于 Idle（操作员已停止）:
  → 允许热切换
  ↓

=== T=1500ms：热切换流程 ===

  Step 1: 安全停止
    → ScanEngine::pause() (暂停扫描周期)
    → 所有运动已完成（Idle状态）
    ↓
  
  Step 2: 卸载旧驱动
    → oldDriver = DeviceList::currentDriver()
    → oldDriver->close()
      SimulationDriver: 清理仿真模型
    → QLibrary::unload("simulation")
    → DeviceList::clearDevices()
    ↓
  
  Step 3: 加载新驱动
    → 重新读取 hardware-config.json
    → driver = "leadshine"
    → QLibrary::load("LTDMC.dll")
    → 创建 LeadshinePulseDriver
    → newDriver->open(config)
      → dmc_board_init()  // 硬件初始化
      → 检测轴数/IO数
    ↓
  
  Step 4: 重建设备映射
    → DeviceList::loadDevices("device-config.json", ioMap)
    → 创建新的 ServoAxis/DigitalOutput/Cylinder 对象
    → 逻辑名 "PickAxis" 绑定到新驱动的 axis0
    ↓
  
  Step 5: IOMap 重置
    → ioMap.reset()
    → 首次 exchangeInput() 填充新硬件的实际状态
    ↓
  
  Step 6: 恢复运行
    → ScanEngine::resume()
    → 系统回到 Idle，等待操作员启动

  耗时: ~500ms (主要是 DLL 加载和硬件初始化)
```

### 场景6验证结论

```
✅ 硬件切换零业务代码修改:
   只改 hardware-config.json 的 "driver" 字段 ✅
   device-config.json 不变（逻辑名→IOMap 映射不变）✅
   所有工站/流程/UI 代码不变 ✅
   → 验证了设计哲学#1"硬件无关性"

✅ 热切换安全性:
   必须在非运行状态切换 ✅
   切换前暂停 ScanEngine ✅

⚠️ 发现问题11：热切换期间的服务状态
   问题: ServiceBus 中的服务依赖 MotionBridge，切换时 MotionBridge 需要重启
         依赖 MotionBridge 的其他服务如何处理？
   建议: 定义"热切换影响范围":
         - 必须重启: Driver / DeviceList / MotionBridge
         - 保持运行: FlowExecutor / StateMachine / AlarmManager / UI
         文档需明确哪些服务受影响

⚠️ 发现问题12：DLL 加载失败的 fallback
   问题: 如果 LTDMC.dll 不存在或硬件未连接，open() 失败
   建议: 实现自动降级机制:
         try { 加载 leadshine } 
         catch { 降级到 simulation, 记录警告 }
         → 文档 Phase 6 步骤33 已提及，需细化

⚠️ 发现问题13：切换后的轴位置校准
   问题: 新硬件连接后，实际位置可能与切换前不同（电机被手动移动）
   建议: 切换后强制要求回零（Homing）才能进入 Auto 模式
         在 SystemStateManager 中增加 "NeedHoming" 标志
```

---

## 综合框架合理性评估

### 1. 数据流完整性评分

```
┌──────────────────────┬──────┬─────────────────────────────────────┐
│ 场景                 │ 评分 │ 说明                                │
├──────────────────────┼──────┼─────────────────────────────────────┤
│ 场景1: 启动事件      │ 9/10 │ 全链路贯通，Tag同步时机需明确       │
│ 场景2: 急停事件      │ 9/10 │ 安全路径正确，延迟估算需修正        │
│ 场景3: JOG 手动      │ 9/10 │ 安全联锁完善，持续检查需补充        │
│ 场景4: 固晶工艺      │ 8/10 │ 视觉/力采样归属需明确               │
│ 场景5: 报警传播      │ 9/10 │ 去重和优先级需补充                  │
│ 场景6: 配置热切换    │ 8/10 │ 服务影响范围和fallback需细化        │
├──────────────────────┼──────┼─────────────────────────────────────┤
│ 总体                 │ 8.7  │ 框架基础合理，13个问题需补充定义    │
└──────────────────────┴──────┴─────────────────────────────────────┘
```

### 2. 发现的13个问题汇总

```
┌────┬──────────────────────┬────────┬───────────────────────────────┐
│ #  │ 问题                 │ 严重度 │ 建议补丁                      │
├────┼──────────────────────┼────────┼───────────────────────────────┤
│ 1  │ TagEngine写入时机    │ 中     │ Phase2结束后统一同步IOMap→Tag │
│ 2  │ FlowExecutor启动延迟 │ 低     │ 明确"下一扫描周期"启动        │
│ 3  │ Watchdog读IOMap竞态  │ 低     │ 明确"核内串行保证一致性"      │
│ 4  │ 急停后轴状态恢复     │ 中     │ 增加 AbortRecovery 流程       │
│ 5  │ JOG持续安全检查      │ 低     │ 50ms定时器增加checkSafety     │
│ 6  │ JOG软限位处理        │ 中     │ 明确"软限位在ServoAxis预检"   │
│ 7  │ 视觉处理时间归属     │ 高     │ 明确异步，WaitCondition等待   │
│ 8  │ SoftLand力采样粒度   │ 高     │ 提供两种模式(1ms/250μs)       │
│ 9  │ 报警去重机制         │ 中     │ Active状态不重复触发          │
│ 10 │ 多报警优先级排序     │ 中     │ 按level+timestamp排序         │
│ 11 │ 热切换服务影响范围   │ 中     │ 定义"必须重启/保持运行"清单   │
│ 12 │ DLL加载失败fallback  │ 中     │ 自动降级到simulation          │
│ 13 │ 切换后强制回零       │ 中     │ 增加 NeedHoming 标志          │
└────┴──────────────────────┴────────┴───────────────────────────────┘
```

### 3. 框架强项确认

```
✅ 九层分层清晰，职责单一，无越权访问
✅ IOMap 无锁批量交换模型性能优异，数据一致性可靠
✅ CommandRouter 统一命令路径，手动/自动走相同链路
✅ PackML 状态机标准完整，转换路径无死角
✅ 非阻塞执行模型（FlowExecutor + 扫描式）避免了线程爆炸
✅ 硬件无关性通过 JSON 配置 + 统一驱动接口实现
✅ 调试工具作为横切层只读访问，不污染业务层
✅ 急停路径独立于扫描周期，安全优先级最高
```

### 4. 关键时序验证

```
┌─────────────────────────┬──────────────┬──────────────┬─────────┐
│ 路径                    │ 文档声称     │ 仿真实测     │ 达标    │
├─────────────────────────┼──────────────┼──────────────┼─────────┤
│ 急停DI→驱动停止         │ <10μs        │ ~140μs       │ ⚠️ 需修正│
│ 命令下发→IOMap写入      │ 纳秒级       │ <1μs         │ ✅      │
│ 到位检测延迟            │ ≤1扫描周期   │ ≤1ms         │ ✅      │
│ 报警检测延迟            │ ≤1扫描周期   │ ≤1.125ms     │ ✅      │
│ UI刷新延迟              │ ≤100ms       │ 50~100ms     │ ✅      │
│ 示波器采样→显示         │ ≤16ms        │ ≤16ms        │ ✅      │
│ 配置热切换              │ 未定义       │ ~500ms       │ 需定义  │
└─────────────────────────┴──────────────┴──────────────┴─────────┘
```

---

## 结论

**框架整体设计合理**，九层架构+横切层的分层清晰，IOMap 数据驱动模型是核心创新点，通过6个场景的全链路仿真验证了数据流的完整性和一致性。

**13个发现的问题均为细节层面的定义缺失**，不影响框架基础架构的合理性，但需要在编码实现前补充到设计文档中，特别是：

- **高优先级（2项）**：视觉处理归属、SoftLand力采样粒度
- **中优先级（8项）**：Tag同步、急停恢复、JOG限位、报警去重等
- **低优先级（3项）**：FlowExecutor启动延迟等

建议将这13个问题的解决方案补充到 [v5-full-architecture.md](v5-full-architecture.md) 的对应章节，然后开始编码实现。
