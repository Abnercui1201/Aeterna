# Aeterna Flow 平台抽象层

> 这不是一个项目的翻译，而是一个平台的抽象。
> 目标是：任何工艺流程都能用这套抽象表达，工具自动渲染和执行。

---

## 一、核心抽象：三张表

任何设备 = **工站定义表** + **通道连接表** + **工艺流程图**

### 1.1 工站定义表 — StationSchema

每个工站就是一个「有输入、有输出、有参数、有流程」的盒子。

```json
{
  "stationName": "Weld_N",
  "description": "N极超声波焊接",
  
  // ========== 硬件资源声明 ==========
  "axes": [
    {"name": "weldHead",  "driver": "servo",  "limits": [-10, 50]},
    {"name": "liftCylinder", "driver": "cylinder", "sensors": ["up", "down"]}
  ],
  
  // ========== 物理 IO 映射 ==========
  "io": {
    "di": {"port": "P_I100", "mask": "0x000F"},
    "do": {"port": "P_Q100", "mask": "0x00F0"},
    "ai": {"channel": "K_ADIN_1", "indices": [0, 1]},
    "ao": {"channel": "K_DAOUT",  "indices": [0]}
  },
  
  // ========== 工艺参数表（配方驱动） ==========
  "parameters": {
    "weldPos":     {"type": "double", "default": 5.0,   "unit": "mm"},
    "weldSpeed":   {"type": "double", "default": 20.0,  "unit": "mm/s"},
    "weldEnergy":  {"type": "double", "default": 1000,  "unit": "J"},
    "weldTimeout": {"type": "double", "default": 5.0,   "unit": "s"}
  },

  // ========== 通道接口（与其他工站通信） ==========
  "channels": {
    "outputs": [
      {"name": "weldDone",     "mode": "DoubleHandshake", "description": "焊接完成通知下游"},
      {"name": "weldEnergyOK", "mode": "Passthrough",     "description": "焊接能量是否合格"}
    ],
    "inputs": [
      {"name": "tractionReady", "mode": "DoubleHandshake", "description": "上游牵引已同步"}
    ]
  },

  // ========== 告警定义 ==========
  "alarms": [
    {"code": 1001, "level": "AlarmNoStop", "message": "焊接能量过低"},
    {"code": 1002, "level": "AlarmNoStop", "message": "焊接能量过高"},
    {"code": 1003, "level": "AlarmStop",   "message": "焊机通信超时"}
  ]
}
```

**这段 JSON 驱动什么？**
- `axes` → 自动生成手动控制面板的轴控件
- `io` → 自动绑定 IOController 通道
- `parameters` → 自动渲染配方参数编辑表（`StationConfigDialog`）
- `channels` → 自动在 `AtomicChannelTable` 中分配 slot
- `alarms` → 自动注册到 `AlarmManager`

### 1.2 通道连接表 — ChannelMap

工站之间的交互不需要写代码，只需要声明连接：

```json
{
  "connections": [
    // 数据流：焊接完成 → 牵引感知
    {
      "sourceStation": "Weld_N",
      "sourceChannel": "weldDone",
      "targetStation": "Buffer_N",
      "targetChannel": "weldDone",      
      "mode": "DoubleHandshake"
    },
    // 数据流：牵引同步 → 焊接启动允许
    {
      "sourceStation": "Traction_N",
      "sourceChannel": "tractionDone",
      "targetStation": "Weld_N",
      "targetChannel": "tractionReady",
      "mode": "DoubleHandshake"
    },
    // 广播式：所有工站告警 → 总报警
    {
      "sourceStation": "*",
      "sourceChannel": "alarm",
      "targetStation": "Master",
      "targetChannel": "alarmSummary",
      "mode": "Passthrough"
    }
  ]
}
```

**这段 JSON 驱动什么？**
- 自动建立 `AtomicChannelTable` 的通道实例
- 自动在 FlowGraph 中生成可选的连接节点
- 运行时 `StationGroupExecutor` 自动路由数据

### 1.3 工艺流程图 — FlowGraph

每个工站的逻辑 = 一个有向无环图（DAG）：

```
[Weld_N 流程图]
                              ┌─────────────┐
                              │ StationDef  │──→ 参数表: weldPos, weldSpeed, weldEnergy
                              │ (自动加载)   │──→ 通道: tractionReady(入), weldDone(出)
                              └─────────────┘
                                      │
                                      ▼
                              ┌──────────────┐
                              │ IsCondition  │── tractionReady == true ?
                     ──No──→ │ "上游就绪?"  │
                     │        └──────┬───────┘
                     │               │ Yes
                     │               ▼
                     │        ┌──────────────┐
                     │        │ MoveAbsNode  │── axis=weldHead, pos=$weldPos, vel=$weldSpeed
                     │        │ "焊接下降"    │     ↑  $ 前缀 = 引用 StationDef.parameters
                     │        └──────┬───────┘
                     │               │
                     │               ▼
                     │        ┌──────────────┐
                     │        │ WaitTime     │── $weldTimeout (秒)
                     │        │ "焊接保持"    │
                     │        └──────┬───────┘
                     │               │
                     │               ▼
                     │        ┌──────────────┐
                     │        │ ScriptNode   │── 检查焊接能量是否在范围内
                     │        │ "能量检测"    │     输入: energy
                     │        │              │     输出: energyOK
                     │        └──────┬───────┘
                     │               │
                     │        ┌──────┴────────┐
                     │        │               │
                     │        ▼               ▼
                     │  ┌──────────┐  ┌──────────────┐
                     │  │ MoveAbs  │  │ ChannelWrite │
                     │  │ "抬升"   │  │ weldDone=true│
                     │  └────┬─────┘  └──────┬───────┘
                     │       │               │
                     │       └───────┬───────┘
                     │               │
                     │               ▼
                     │        ┌──────────────┐
                     │        │  EndNode     │
                     │        └──────────────┘
                     │
                     └──────── 循环等待 → 重试 n 次 → 告警
```

**流程图中的变量引用规则：**

| 写法 | 含义 | 解析路径 |
|------|------|---------|
| `$weldPos` | 引用本工站参数 | `StationDef.parameters.weldPos.value` |
| `$Recipe.weldPos` | 引用当前配方值 | `RecipeManager.activeRecipe.weldPos` |
| `$Channel.tractionReady` | 引用工站输入通道 | `AtomicChannelTable.find("tractionReady")` |
| `$Global.cellCount` | 引用全局变量 | `SystemStateManager.globalCounters.cellCount` |
| `"100"` | 字面量 | 直接使用 |

---

## 二、平台的元模型（Meta-Model）

```
┌──────────────────────────────────────────────────────────────┐
│                    Aeterna Flow 平台                           │
│                                                              │
│  ┌───────────────────┐  ┌──────────────┐  ┌──────────────┐  │
│  │   配置层 (JSON)    │  │ 执行层 (C++)  │  │  UI层 (Qt)   │  │
│  │                   │  │              │  │              │  │
│  │ StationSchema     │  │ FlowExecutor │  │ FlowEditor   │  │
│  │ ChannelMap        │  │ StationGroup │  │ StationPanel │  │
│  │ FlowGraph         │  │ ChannelBus   │  │ Dashboard    │  │
│  │ Recipe (配方)      │  │ ScriptEngine │  │ AlarmPanel   │  │
│  │ AlarmDef          │  │ AlarmManager │  │ RecipeEditor │  │
│  └────────┬──────────┘  └──────┬───────┘  └──────┬───────┘  │
│           │                    │                  │          │
│           └────────────────────┼──────────────────┘          │
│                                │                             │
│                        ┌───────┴───────┐                     │
│                        │ 硬件抽象层      │                     │
│                        │ IMotionEngine │                     │
│                        │ IOController  │                     │
│                        │ PLC/驱动器     │                     │
│                        └───────────────┘                     │
└──────────────────────────────────────────────────────────────┘
```

### 配置层（JSON Schema）

这是平台的核心——所有设备配置都是 JSON，无需改 C++：

```
project/
  schema/
    StationSchema.json           ← JSON Schema 定义工站格式
    ChannelMapSchema.json        ← JSON Schema 定义通道连接格式
    FlowGraphSchema.json         ← JSON Schema 定义流程图格式
    RecipeSchema.json            ← JSON Schema 定义配方格式
  config/
    station_group.json           ← 具体设备的工站配置
    channel_map.json             ← 具体设备的通道连接
    recipes/
      default.json               ← 默认配方
      product_A.json             ← 产品 A 配方
      product_B.json             ← 产品 B 配方
  flows/
    Weld_N.flow.json             ← N极焊接流程图
    Weld_P.flow.json             ← P极焊接流程图
    Winding.flow.json            ← 卷绕流程图
```

### 执行层

JSON 配置在运行时被加载，自动实例化 C++ 对象：

```cpp
// 加载配置 → 自动生成运行时
StationGroupExecutor* executor = new StationGroupExecutor();
executor->loadConfig("config/station_group.json");  // 读 JSON → 创建所有 StationStateManager
executor->loadChannels("config/channel_map.json");  // 读 JSON → 创建 AtomicChannelTable 连接
executor->loadFlow("Weld_N", "flows/Weld_N.flow.json"); // 读 JSON → 编译成 CompiledFlow

// 所有工站加载完毕
executor->startAll();  // 一键启动
```

---

## 三、脚本引擎抽象

### 3.1 脚本定位

脚本 = **流程图中的一个节点**，不是独立语言。流程图已有 90% 的逻辑表达能力，脚本只处理：
- 数学计算（PID、卷径计算、能量曲线）
- 复杂条件判断（多条件组合）
- 数据转换（A/D 值转物理量）

### 3.2 脚本节点契约

```javascript
// 每个 ScriptNode 有固定的输入输出契约
ScriptNode("能量检测") {
  // ★ 输入端口（从连线或 Channel 读取）
  input: {
    actualEnergy: double,    // 实际焊接能量
    energyMin: double,       // 能量下限
    energyMax: double        // 能量上限
  },
  
  // ★ 输出端口（写回连线或 Channel）
  output: {
    energyOK: bool,          // 能量是否合格
    deviation: double        // 偏差值
  },
  
  // ★ 内部变量（仅本次执行有效）
  var: {
    ratio: 0.0
  },
  
  // ★ 持久变量（跨执行有效，相当于倍福 PERSISTENT）
  persist: {
    totalWeldCount: 0,       // 总焊接计数
    lastEnergyAvg: 0.0       // 上次平均能量
  }
  
  // ★ 执行体
  body: `
    ratio = actualEnergy / energyMax;
    energyOK = (actualEnergy >= energyMin && actualEnergy <= energyMax);
    deviation = actualEnergy - (energyMin + energyMax) / 2;
    if (energyOK) persist.totalWeldCount++;
  `
}
```

### 3.3 脚本变量生命周期矩阵

| 声明位置 | 关键词 | 读取自 | 写入到 | 生命周期 |
|---------|--------|-------|--------|---------|
| input | — | 连线/Channel | — | 本次节点执行 |
| output | — | — | 连线/Channel | 本次节点执行 |
| 脚本体 | `var` | 脚本内 | 脚本内 | 本次节点执行 |
| 脚本体 | `persist` | `FixedParamTable` | `FixedParamTable` | 断电保持 |
| 节点外 | `$param` | `StationDef.parameters` | — | 配置周期 |
| 节点外 | `$Recipe.xxx` | `RecipeManager` | — | 配方切换 |
| 节点外 | `$Channel.xxx` | `AtomicChannelTable` | `AtomicChannelTable` | 运行时 |

---

## 四、平台未来扩展点

新增设备类型时，只需要：

```
1. 写 station_group.json     ← 声明有哪些工站、每个工站用哪些硬件
2. 写 channel_map.json       ← 声明工站间如何通信
3. 画 FlowGraph              ← 每个工站的逻辑
4. 填 Recipe JSON            ← 工艺参数

→ 零代码改动 ← 
```

**唯一的代码扩展场景**：新增硬件驱动
```
plugins/
  LeadshineEthercat/    ← 已有的
  InovanceEthercat/     ← 已有的
  CustomWeldController/ ← 新的：只需要继承 IMotionEngine
  CustomCCDCamera/      ← 新的：只需要实现 ICameraInterface
```

---

## 五、当前 Aeterna 代码中已经有的抽象

| 抽象 | 已实现状态 | 接下来需要 |
|------|-----------|-----------|
| `StationDef` + `StationGroupDef` | core/StationDef.h ✔️ | JSON 序列化/反序列化 |
| `StationStateManager` | core/StationStateManager.h ✔️ | 完善接口 |
| `FlowExecutor` | core/FlowExecutor.h ✔️ | 完善脚本引擎集成 |
| `StationGroupExecutor` | core/StationGroupExecutor.h ✔️ | loadConfig/loadFlow 方法 |
| `AtomicChannelTable` | core/AtomicChannelTable.h ✔️ | 无 |
| `FixedParamTable` | core/FixedParamTable.h ✔️ | 与 RecipeManager 对接 |
| `FlowEditorWidget`（多工位） | ui/FlowEditorWidget.h ✔️ | 加载 JSON 流程图 |
| `NodeRegistry`（节点类型系统） | ui/models/NodeRegistry.h ✔️ | 可扩展节点注册 |
| `ScriptNodeModel` | ui/models/ScriptNodeModel.h ✔️ | 输入输出端口 + 变量契约 |
| `AlarmManager` | core/AlarmManager.h ✔️ | 完善四等级 |

### 下一步真正需要做的

1. **定义 JSON Schema**（`schema/*.json`）— 让所有配置有标准格式
2. **实现 `StationGroupExecutor::loadConfig(json)`** — 从 JSON 自动创建运行时
3. **实现 `FlowGraph::fromJson()` / `toJson()`** — 流程图持久化
4. **扩展 ScriptNode** — 支持输入输出端口声明 + persist 关键字
5. **构建 RecipeManager** — 配方切换不重启
6. **构建 ChannelMap 路由器** — 自动建立工站间连接
