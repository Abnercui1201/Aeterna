# Aeterna Flow 平台 · 卷绕机开发操作说明书

> 适用对象：应用工程师（无需掌握 C++）
> 前置条件：Aeterna 开发环境已安装（Qt 5.14 + MinGW）

---

## 第一章：平台概览

### 1.1 一句话说清平台是什么

> **Aeterna Flow = 写 JSON + 拖流程图 = 一台新设备**

平台把设备拆成三张表：

| 表 | 文件名 | 做什么 |
|----|--------|--------|
| **工站定义表** | `station_group.json` | 告诉平台：有哪些工站、各用什么硬件、有什么参数 |
| **通道连接表** | `channel_map.json` | 告诉平台：工站之间的信号怎么传 |
| **工艺流程图** | `*.flow.json` | 告诉平台：每个工站按什么顺序做什么动作 |

> ⚠️ **核心思想**：这三张表就是你的"代码"。改设备 = 改这三张表。不需要写一行 C++。

### 1.2 一个工站长什么样

每个工站就是一个 **有输入、有输出、有参数、有流程** 的盒子：

```
  ┌─ 上游信号 ──► │                 │ ──► 下游信号 ─┐
                   │  某个工站        │
  ┌─ 配方参数 ──► │  名称: Weld_N   │ ──► 完成通知 ─┐
                   │  轴: 焊接压头   │
                   │  IO: 焊机控制   │
  ┌─ 告警输出 ──► │  参数: 能量阈值 │ ──► 状态显示 ─┐
                   └────────────────┘
```

---

## 第二章：快速上手——搭建一个最小系统

### 2.1 项目目录结构

用卷绕机（制片机）举例，一个完整项目的文件布局如下：

```
C:\Aeterna_Projects\WindingMachine\
│
├── config/                         ← 配置文件目录
│   ├── station_group.json           ← ★ 工站定义（重点）
│   ├── channel_map.json             ← ★ 通道连接（重点）
│   └── machine.json                 ← 机器全局参数
│
├── flows/                           ← 流程图目录
│   ├── Unwinding_N.flow.json        ← N极放卷流程图
│   ├── Unwinding_P.flow.json        ← P极放卷流程图
│   ├── Weld_N.flow.json             ← N极焊接流程图
│   ├── Weld_P.flow.json             ← P极焊接流程图
│   ├── Winding.flow.json            ← 卷绕流程图
│   └── Unload.flow.json             ← 下料流程图
│
├── recipes/                         ← 配方目录
│   ├── Product_A.json               ← 产品A配方
│   └── Product_B.json               ← 产品B配方
│
└── start.bat                        ← 一键启动
```

### 2.2 第一步：创建工站定义（station_group.json）

这是最重要的文件——声明有哪些工站。

打开 FlowEditor → 点击左侧"工站管理" → 手动添加，或者直接写 JSON：

```json
{
  "name": "WindingMachine",
  "stations": [
    {
      "stationName": "Unwinding_N",
      "description": "N极片放卷",
      "axes": [
        {"name": "unwindAxis", "driver": "servo", "limits": [-10, 50]}
      ],
      "parameters": {
        "unwindSpeed":    {"type": "double", "default": 30.0, "unit": "m/min"},
        "unwindAccel":    {"type": "double", "default": 5.0,  "unit": "m/s²"},
        "diameterMax":    {"type": "double", "default": 500,  "unit": "mm"},
        "tensionSet":     {"type": "double", "default": 50,   "unit": "N"}
      },
      "channels": {
        "outputs": [{"name": "unwindReady", "mode": "DoubleHandshake"}],
        "inputs":  [{"name": "startSignal", "mode": "DoubleHandshake"}]
      },
      "alarms": [
        {"code": 3001, "level": "AlarmStop",   "message": "放卷轴断纸"},
        {"code": 3002, "level": "AlarmNoStop", "message": "放卷直径过小"}
      ]
    },
    {
      "stationName": "Weld_N",
      "description": "N极超声波焊接",
      "axes": [
        {"name": "weldHead",  "driver": "servo",   "limits": [-10, 50]},
        {"name": "weldCylinder", "driver": "cylinder", "sensors": ["up", "down"]}
      ],
      "parameters": {
        "weldPos":      {"type": "double", "default": 5.0,   "unit": "mm"},
        "weldSpeed":    {"type": "double", "default": 20.0,  "unit": "mm/s"},
        "weldEnergyMin":{"type": "double", "default": 800,   "unit": "J"},
        "weldEnergyMax":{"type": "double", "default": 1200,  "unit": "J"},
        "weldTime":     {"type": "double", "default": 0.3,   "unit": "s"}
      },
      "channels": {
        "outputs": [
          {"name": "weldDone",     "mode": "DoubleHandshake"},
          {"name": "weldEnergyOK", "mode": "Passthrough"}
        ],
        "inputs": [
          {"name": "partReady",    "mode": "DoubleHandshake"}
        ]
      },
      "alarms": [
        {"code": 1001, "level": "AlarmNoStop", "message": "焊接能量过低"},
        {"code": 1002, "level": "AlarmStop",   "message": "焊机通信超时"}
      ]
    },
    {
      "stationName": "Winding",
      "description": "电芯卷绕",
      "axes": [
        {"name": "windAxis", "driver": "servo", "limits": [0, 200]},
        {"name": "pinchRoller", "driver": "cylinder", "sensors": ["clamp", "release"]}
      ],
      "parameters": {
        "windSpeed":      {"type": "double", "default": 20.0, "unit": "m/min"},
        "windLength":     {"type": "double", "default": 5000, "unit": "mm"},
        "windTension":    {"type": "double", "default": 30,   "unit": "N"},
        "bufferWaitTime": {"type": "double", "default": 2.0,  "unit": "s"}
      },
      "channels": {
        "outputs": [
          {"name": "windDone",    "mode": "DoubleHandshake"},
          {"name": "windReady",   "mode": "Passthrough"}
        ],
        "inputs": [
          {"name": "weldDone",    "mode": "Passthrough"},
          {"name": "tapeDone",    "mode": "Passthrough"},
          {"name": "etsDone",     "mode": "Passthrough"}
        ]
      }
    },
    {
      "stationName": "Unload",
      "description": "电芯下料",
      "axes": [
        {"name": "transferAxis", "driver": "servo", "limits": [0, 500]},
        {"name": "gripper", "driver": "cylinder", "sensors": ["open", "close"]}
      ],
      "parameters": {
        "transferSpeed": {"type": "double", "default": 50.0, "unit": "mm/s"},
        "waitTime":      {"type": "double", "default": 1.0,  "unit": "s"}
      },
      "channels": {
        "outputs": [{"name": "unloadDone", "mode": "DoubleHandshake"}],
        "inputs":  [{"name": "windDone",   "mode": "DoubleHandshake"}]
      }
    }
  ]
}
```

### 2.3 第二步：创建通道连接（channel_map.json）

声明工站之间的信号怎么传：

```json
{
  "connections": [
    // ── N极侧工艺流 ──
    {"sourceStation": "Unwinding_N", "sourceChannel": "unwindReady",
     "targetStation": "Weld_N",      "targetChannel": "partReady",
     "mode": "DoubleHandshake",
     "description": "放卷就绪→允许焊接启动"},

    // ── 卷绕接收各工站完成信号 ──
    {"sourceStation": "Weld_N",  "sourceChannel": "weldDone",
     "targetStation": "Winding", "targetChannel": "weldDone",
     "mode": "Passthrough",
     "description": "N极焊接完成→卷绕知道"},

    // ── 卷绕→下料 ──
    {"sourceStation": "Winding", "sourceChannel": "windDone",
     "targetStation": "Unload",  "targetChannel": "windDone",
     "mode": "DoubleHandshake",
     "description": "卷绕完成→下料启动"}
  ]
}
```

### 2.4 第三步：拖拽流程图

Aeterna 启动后，FlowEditor 会自动加载 `station_group.json` 的工站，每个工站显示为一个标签页。

#### 例：N极焊接流程图（在 Weld_N 标签页里拖）

```
StartNode
    │
    ▼
ConditionNode ── $Channel.partReady == true ? ──No──→ EndNode(等待)
    │ Yes
    ▼
MoveAbsNode  ── 焊接压头下降: pos=$weldPos, speed=$weldSpeed
    │
    ▼
WaitTime     ── 焊接保持: $weldTime (秒)
    │
    ▼
ScriptNode   ── 能量检测
    │   input:  energy (从焊机模拟量读)
    │   output: energyOK
    │   body:  energyOK = (energy >= $weldEnergyMin && energy <= $weldEnergyMax)
    │
    ├── energyOK=true ──► MoveAbsNode(压头上升) ──► ChannelWrite(weldDone=true) ──► EndNode
    │
    └── energyOK=false──► ChannelWrite(alarm) ──► EndNode
```

#### 例：卷绕流程图（在 Winding 标签页里拖）

```
StartNode
    │
    ▼
WaitCondition ── 等待各工位完成:
    │   $Channel.weldDone == true &&
    │   $Channel.tapeDone == true &&
    │   $Channel.etsDone == true
    │
    ▼
MoveAbsNode  ── 压辊夹紧
    │
    ▼
ScriptNode   ── 卷径计算
    │   persist: totalLength
    │   body:  targetPos = totalLength + $windLength
    │
    ▼
MoveAbsNode  ── 卷绕主轴旋转: pos=targetPos, speed=$windSpeed
    │
    ▼
WaitCondition ── 到达目标长度
    │
    ▼
MoveAbsNode  ── 压辊释放
    │
    ▼
ChannelWrite ── windDone=true
    │
    ▼
EndNode
```

---

## 第三章：变量的灵魂——$ 引用系统

### 3.1 四类变量速查

| 写法 | 来源 | 例子 | 说明 |
|------|------|------|------|
| `$param.xxx` | 本工站参数表 | `$weldPos` = 5.0mm | 节点调用时自动从 `StationDef.parameters` 读 |
| `$Recipe.xxx` | 当前激活配方 | `$Recipe.weldEnergyTarget` | 配方切换后自动取新值 |
| `$Channel.xxx` | AtomicChannelTable | `$Channel.weldDone` = true | 读取上游工站的输出通道 |
| `$Global.xxx` | 系统全局变量 | `$Global.cellCount` = 128 | 跨工站共享计数器 |

**规则**：节点参数面板里直接填 `$param.weldPos` 或 `$Channel.weldDone`，运行时 `VariableResolver` 自动解析。

### 3.2 参数引用的作用范围

```
节点参数里写：          运行时解析为：
─────────────────────────────────────────────
$weldPos              → 本工站 StationDef.parameters.weldPos 的当前值
$Recipe.weldPos       → RecipeManager.activeRecipe.weldPos
$Channel.weldDone     → AtomicChannelTable["Weld_N.weldDone"].readDouble()
$Global.cellCount     → SystemStateManager.globalCounters["cellCount"]
100                   → 100（字面量）
"hello"               → "hello"（字面量）
```

### 3.3 配方切换的效果

操作员在 HMI 上点"切换配方"：

```
1. RecipeManager.activateRecipe("Product_B")
2. FixedParamTable 更新所有参数值
3. 当前正在执行的节点 → 不受影响（已发送到硬件）
4. 下一个要执行的节点 → 使用新参数 ✅（零停机切换）
```

---

## 第四章：脚本节点的正确用法

### 4.1 什么时候该用脚本

| 场景 | 用流程图就够了？ | 需要用脚本 |
|------|----------------|-----------|
| 顺序动作（先A后B） | ✅ ConditionNode + MoveAbsNode | ❌ |
| 条件判断（if xxx） | ✅ ConditionNode | ❌ |
| 数学计算（PID/能量换算） | ❌ 流程图无法表达 | ✅ ScriptNode |
| 复杂逻辑组合 | ❌ 流程图会很大 | ✅ ScriptNode |
| 数据换算（A/D值→物理量） | ❌ 没有运算符 | ✅ ScriptNode |

### 4.2 脚本节点的端口声明

在 ScriptNode 的属性面板里声明输入输出端口：

```
脚本节点名称: 能量检测
─────────────────────────────────────────
输入端口:                                     ← 从连线接收数据
  energy      : double    焊接能量值
  energyMin   : double    能量下限
  energyMax   : double    能量上限
  ─────────────────────────────────────────
输出端口:                                     ← 写到连线输出
  energyOK    : bool      能量是否合格
  deviation   : double    偏差值
  ─────────────────────────────────────────
持久变量 (断电保持):                           ← 相当于倍福 PERSISTENT
  @goodCount  : int       合格计数
  @badCount   : int       不合格计数
  @avgEnergy  : double    平均能量累积
─────────────────────────────────────────
脚本体:
  energyOK = (energy >= energyMin && energy <= energyMax);
  deviation = energy - (energyMin + energyMax) / 2;
  if (energyOK) {
    @goodCount = @goodCount + 1;
    @avgEnergy = (@avgEnergy * (@goodCount - 1) + energy) / @goodCount;
  } else {
    @badCount = @badCount + 1;
  }
```

### 4.3 脚本里的变量前缀规则

| 前缀 | 含义 | 示例 |
|------|------|------|
| `$` | 从通道或参数读 | `energy = $Channel.weldEnergyAnalog` |
| `@` | 持久变量（断电保持） | `@goodCount` |
| 无前缀 | 脚本内部临时变量 | `deviation`, `ratio` |
| `output.xxx` | 写回输出端口 | `output.energyOK = true` |

> ⚠️ **重点**：脚本里不能直接改 `$xxx`（只读），不能改 `@xxx` 之外的变量。输出通过 `output.xxx` 写回连线。

---

## 第五章：启动与调试

### 5.1 首次启动流程

```
1. 启动 Aeterna.exe
    │
    ▼
2. ConfigLoader 自动加载:
   ├── config/station_group.json   → 创建所有 StationStateManager + FlowExecutor
   ├── config/channel_map.json     → 建立 AtomicChannelTable 通道
   └── flows/*.flow.json           → 加载流程图到对应工站
    │
    ▼
3. PACKML 状态机:
   所有工站初始状态 = STOPPED
   当 SystemStateManager.evaluate() 检测到全部就绪 → IDLE
    │
    ▼
4. 操作员点击 [全部启动]
   所有 FlowExecutor.start() → 开始执行各自流程图
```

### 5.2 StationDashboardWidget 面板

启动后看到这个界面：

```
┌─────────────────────────────────────────────────────────────────────┐
│  [全部启动]  [全部停止]  [紧急停止]                                   │
├────────┬────────┬──────────┬────────┬──────┬──────┬────────┤
│ 工站    │ 状态    │ 当前流程  │ 当前步骤│轴就绪│使能  │ 告警   │
├────────┼────────┼──────────┼────────┼──────┼──────┼────────┤
│Unwind_N│ RUNNING│ 放卷流程  │ 步骤#3 │ ✓    │ ✓    │ -      │
│Weld_N  │ RUNNING│ 焊接流程  │ 步骤#1 │ ✓    │ ✓    │ -      │
│Wind    │ WAITING│ 卷绕流程  │ 步骤#0 │ ✓    │ ✓    │ -      │
│Unload  │ IDLE   │ 下料流程  │ -      │ ✓    │ ✓    │ -      │
├────────┴────────┴──────────┴────────┴──────┴──────┴────────┤
│ 总产量: 128  良品率: 97.3%  运行时间: 2h 15min              │
└─────────────────────────────────────────────────────────────┘
```

**常见状态说明**：

| 状态 | 含义 | 怎么办 |
|------|------|--------|
| IDLE | 空闲，等待启动 | 点击该行 → 启动单站 |
| RUNNING | 正在执行流程图 | 双击该行 → 暂停 |
| WAITING | 等待条件（如等待通道信号） | 检查上游工站状态 |
| STOPPED | 停止 | 点击启动按钮 |
| SUSPENDED | 暂停（流程编辑后） | 在 FlowEditor 中点击恢复 |
| ALARM | 告警中 | 查看 AlarmPanel 确认故障 |

### 5.3 在线修改流程（不停机）

```
场景：焊接能量阈值从 800J 改为 900J

方式一（参数级，不停机）：
  1. 在 HMI 配方表中修改 "weldEnergyMin: 800 → 900"
  2. 点击 [应用]
  3. ✅ 下一个焊接节点自动用新参数

方式二（结构级，需暂停该工站）：
  1. Dashboard 上双击 Weld_N → 该工站进入 SUSPENDED
  2. FlowEditor 切换到 Weld_N 标签页 → 拖拽修改流程图
  3. 双击 Weld_N → 恢复运行
  4. ✅ 新流程从安全点继续
```

---

## 第六章：告警系统

### 6.1 四等级

| 等级 | 图标 | 行为 | FlowGraph 中如何处理 |
|------|------|------|-------------------|
| 通知 | ℹ️ 白色 | 仅记录 | `ChannelWrite(alarmCode=9001)` |
| 警告 | ⚠️ 黄色 | 记录+弹窗 | `ChannelWrite(alarmCode=2001)` |
| 报警不停机 | 🔶 橙色 | 仅该工站 HOLDING | `ChannelWrite(alarmCode=1002)` → 自动触发 StationStateManager HOLDING |
| 报警停机 | 🔴 红色 | 全部 HOLDING | `ChannelWrite(alarmCode=4001)` → 自动触发 SystemStateManager HOLDING |

### 6.2 在流程图中触发告警

流程图中拖一个 `ChannelWrite` 节点，写入告警码：

```
例: 焊接能量过低报警
────────────────────────────
ScriptNode(能量检测)
  │
  ├── energyOK=true  ──► (继续运行)
  │
  └── energyOK=false
       │
       ▼
  ChannelWrite ── alarmCode = 1001
       │
       ▼
  EndNode
```

当 `alarmCode >= 1001` 且等级为 `AlarmNoStop` 时：
- `AlarmManager` 自动记录
- `StationStateManager` 自动进入 HOLDING
- `StationDashboardWidget` 橙色行闪烁

---

## 第七章：常见操作

### 7.1 新增一个工站

```
例：增加一个 CCD 检测工站

步骤：
1. 在 station_group.json 的 stations 数组中添加：
   {
     "stationName": "CCD_Check",
     "axes": [...],
     "parameters": {
       "exposure": {"type": "double", "default": 10, "unit": "ms"},
       "threshold": {"type": "double", "default": 0.8}
     },
     "channels": {
       "inputs": [{"name": "partArrived", "mode": "DoubleHandshake"}],
       "outputs": [{"name": "ccdOK", "mode": "Passthrough"},
                   {"name": "ccdNG", "mode": "Passthrough"}]
     },
     "alarms": [...]
   }

2. 在 channel_map.json 中添加连接：
   {"source": "Weld_N", "sourceChannel": "weldDone",
    "target": "CCD_Check", "targetChannel": "partArrived", "mode": "DoubleHandshake"}

3. 在 FlowEditor 的 CCD_Check 标签页拖流程图：
   └─ 等待 partArrived → 触发相机 → 判断 OK/NG → 写通道

4. 重启 Aeterna（或热加载配置）
   ✅ 新增工站完成，零代码
```

### 7.2 修改工艺流程

```
场景：焊接前要加一步"检测极片到位"的传感器等待

操作：
1. Dashboard 上双击 Weld_N → 暂停该工站
2. FlowEditor 切换到 Weld_N 标签页
3. 从左侧 Toolbox 拖一个 SensorWaitNode 到 StartNode 后面
4. 配置参数：port=$param.sensorPort, timeout=5s
5. 连线：Start → SensorWait → (原有的焊接下降)
6. 点击 [应用新流程]
7. Dashboard 上双击 Weld_N → 恢复运行
```

### 7.3 创建配方

```json
{
  "station": "Weld_N",
  "recipes": [
    {
      "name": "Product_Standard",
      "values": {
        "weldPos": 5.0,
        "weldSpeed": 20.0,
        "weldEnergyMin": 800,
        "weldEnergyMax": 1200,
        "weldTime": 0.3
      }
    },
    {
      "name": "Product_Thick",
      "values": {
        "weldPos": 6.0,
        "weldSpeed": 15.0,
        "weldEnergyMin": 1000,
        "weldEnergyMax": 1500,
        "weldTime": 0.5
      }
    }
  ]
}
```

操作员在 HMI 上选"Product_Thick" → 下一步焊接自动用新参数。

---

## 第八章：项目迁移 —— 从倍福到 Aeterna

### 8.1 映射表（速查）

| 倍福概念 | Aeterna 中对应的文件/方式 |
|---------|------------------------|
| 一个 POU（程序组织单元） | 一个 Station + 一个 FlowGraph |
| VAR_INPUT / VAR_OUTPUT | ScriptNode 的 input/output 端口 |
| VAR（局部变量） | 脚本内部的 `var`（无前缀） |
| VAR_GLOBAL | `$Global.xxx` 引用 + FixedParamTable |
| VAR_GLOBAL PERSISTENT | ScriptNode 的 persist (`@xxx`) |
| FB_Machine_Manager | 内置的 SystemStateManager（PACKML 状态机） |
| 工站间 CMD 命令 | channel_map.json 定义的 AtomicChannelTable 连接 |
| 告警管理 | AlarmManager（四等级，流程图里用 ChannelWrite 触发） |
| 配方参数 | RecipeManager + recipes/*.json |
| 触摸屏/HMI | DashboardWidget + StationPanel 自动生成 |

### 8.2 迁移步骤

```
以 N极焊接模块(Weld_N)为例：

原倍福代码:
  FUNCTION_BLOCK FB_Weld
  VAR_INPUT
    bEnable: BOOL;
    rWeldPos: REAL;
  END_VAR
  VAR_OUTPUT
    bDone: BOOL;
  END_VAR
  
  IF bEnable THEN
    // 焊接下降
    MC_Power(gAxisWeld, TRUE);
    MC_MoveAbsolute(gAxisWeld, rWeldPos, 100);
    // ...等待到位...
  END_IF

↓ 迁移到 Aeterna:

1. StationSchema:    在 station_group.json 中声明 Weld_N 工站
                     参数: weldPos(double, default=5.0), weldSpeed(double, default=20.0)
                     通道: partReady(入), weldDone(出)

2. ChannelMap:       在 channel_map.json 中连接上下游信号

3. FlowGraph:        在 FlowEditor 中拖拽:
   StartNode → WaitCondition(partReady) → MoveAbsNode(weldHead down)
   → WaitTime → MoveAbsNode(weldHead up) → ChannelWrite(weldDone=true) → End

✅ 迁移完成，无需写一行代码
```

---

## 附录：完整卷绕机工站清单（供直接使用）

| # | 工站名 | 功能 | 轴 | 输出通道 | 输入通道 | 关键参数 |
|---|--------|------|----|---------|---------|---------|
| 1 | Unwinding_N | N极放卷 | unwindAxis | unwindReady | startSignal | unwindSpeed, tensionSet |
| 2 | Unwinding_P | P极放卷 | unwindAxis | unwindReady | startSignal | unwindSpeed, tensionSet |
| 3 | Tension_N | N极张力 | dancerRoller | tensionStable | unwindReady | tensionSet, kp, ki |
| 4 | EPC_N | N极纠偏 | epcAxis | epcInRange | tensionStable | epcTarget |
| 5 | Buffer_N | N极缓存 | bufferRoller | buffReady | tracDone | bufferPos |
| 6 | Traction_N | N极牵引 | tracAxis | tracDone | weldDone | tracSpeed |
| 7 | Weld_N | N极焊接 | weldHead, weldCyl | weldDone, weldEnergyOK | partReady | weldPos, weldEnergyMin |
| 8 | Tape_N_1 | N极1#胶带 | tapeAxis, tapeCutter | tapeDone | weldDone | tapeLen, tapePos |
| 9 | ETS_N | N极冲切 | etsAxis, etsCyl | etsDone | tapeDone | cutLen, cutDepth |
| 10 | Winding | 卷绕 | windAxis, pinchRoller | windDone | weldDone, etsDone | windLength, windSpeed |
| 11 | Unload | 下料 | transferAxis, gripper | unloadDone | windDone | transferSpeed |
