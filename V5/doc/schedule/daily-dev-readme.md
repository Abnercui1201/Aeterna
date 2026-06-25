# Aeterna v2 重写计划 V2 - 开发文档

> 基于 rewrite-schedule-v2.md 文档创建的每日开发文件夹

## 📁 文件夹结构

```
docs/rewrite-schedule-v2/
├── Day01-Phase13-技术债务清理-HAL运行时插件化/
│   ├── 01-类图.mmd
│   ├── 02-时序图.mmd
│   └── 03-用户场景数据模拟仿真图.mmd
│
├── Day02-Phase14-集成测试-性能基准/
│   ├── 01-类图.mmd
│   ├── 02-时序图.mmd
│   └── 03-用户场景数据模拟仿真图.mmd
│
├── Day03-Phase15-诊断监控面板/
│   ├── 01-类图.mmd
│   ├── 02-时序图.mmd
│   └── 03-用户场景数据模拟仿真图.mmd
│
├── Day04-Phase16-流程编辑器/
│   ├── 01-类图.mmd
│   ├── 02-时序图.mmd
│   └── 03-用户场景数据模拟仿真图.mmd
│
└── Day05-Phase17-生产化打磨/
    ├── 01-类图.mmd
    ├── 02-时序图.mmd
    └── 03-用户场景数据模拟仿真图.mmd
```

## 📋 每日开发内容概览

### Day01 - Phase 13: 技术债务清理 + HAL运行时插件化

**核心任务:**
- 修复 ImcDigitalIO 的 getDi/getDo/setDo 方法
- 同步 examples/ 目录使用新 API
- 实现 HAL 运行时插件加载（HalPluginLoader/HalPluginFactory）
- ScanConfig JSON 加载
- Modbus 外设骨架

**关键类:**
- HalPluginFactory
- HalPluginLoader
- ModbusDevice
- ImcDigitalIO

---

### Day02 - Phase 14: 集成测试 + 性能基准

**核心任务:**
- 建立 Qt Test 测试框架
- 性能基准测试
- 内存检查（Valgrind/Dr.Memory/cppcheck）

**测试类:**
- TestTagEngine - TagEngine 原子读写性能测试
- TestServiceBus - 拓扑排序 + 环检测 + 生命周期
- TestScanEngine - 50μs 周期精度 + 绑核 + 统计
- TestComputeEngine - 触发延迟 + 超时检测
- TestMicroStateMachine - 单周期多步闪击 + 物理等待挂起
- TestPackMLStateMachine - 18 状态 11 命令转换验证
- TestChannelRouter - 通道分配 + 路由 + RingBuffer
- TestHalInterface - IAxis/ICrdChannel 接口一致性
- TestSimulationHardware - SimulationAxis 物理仿真

**性能目标:**
- ScanEngine 50μs 周期精度: 抖动 < 10μs ✅
- TagEngine 读写延迟: < 100ns ✅
- ComputeEngine 触发延迟: < 500μs ✅
- ChannelSlot 原子读写: < 50ns ✅
- ScanStatistics CAS 更新: < 100ns ✅

---

### Day03 - Phase 15: 诊断监控面板

**核心任务:**
- 示波器 Widget (OscilloscopeWidget)
- 生产统计 Service (ProductionStatsService)
- 报警历史 Widget (AlarmHistoryWidget)
- ScanEngine 统计仪表板 (ScanStatsWidget)

**关键 Widget:**
- OscilloscopeWidget - 实时波形显示，最多 8 通道
- OscilloscopeChannel - 波形通道：tagKey + 颜色 + 缩放
- OscilloscopeDataBuffer - 环形数据缓冲区
- ProductionStatsService - 单例 IService：UPH/OEE/良率统计
- ProductionStatsWidget - 生产统计面板：UPH 趋势图/良率饼图/OEE 仪表盘
- AlarmHistoryWidget - 报警历史列表：时间/码/级别/确认/清除
- ScanStatsWidget - 扫描统计：Min/Max/Avg/Overrun/Cycles 实时曲线

---

### Day04 - Phase 16: 流程编辑器

**核心任务:**
- 节点注册表 (NodeRegistry)
- 流程编辑器 Widget (FlowEditorWidget)
- 编译器 (FlowCompiler)

**关键类:**
- NodeRegistry - 单例：注册可用节点类型，提供元信息
- NodeMetaInfo - struct：类型/名称/输入端口/输出端口/参数定义
- FlowEditorWidget - 流程图编辑画布
- FlowNodeWidget - 单个节点 UI：图标 + 端口 + 参数
- FlowConnectionWidget - 节点间连线
- FlowEditorScene - QGraphicsScene 管理节点和连线
- FlowPaletteWidget - 节点面板：拖拽创建节点
- FlowCompiler - FlowGraphData → CompiledFlow 编译器
- FlowCompileError - struct：错误类型 + 节点 ID + 描述

**设计要点:**
- 基于 QGraphicsView/QGraphicsScene
- 节点拖拽创建（从 FlowPaletteWidget 拖入）
- 端口连线（输出 → 输入）
- 参数编辑（双击节点弹出属性对话框）
- 编译：FlowGraphData → CompiledFlow
- 保存/加载：JSON 序列化

---

### Day05 - Phase 17: 生产化打磨

**核心任务:**
- 统一日志框架
- 错误处理统一
- 代码规范

**关键类:**
- LogManager - 单例：分级日志 (DEBUG/INFO/WARN/ERROR)
- LogEntry - struct：时间/级别/模块/消息
- ILogSink - 纯虚接口：日志输出目标
- ConsoleLogSink - 控制台输出
- FileLogSink - 文件输出
- RollingFileLogSink - 滚动日志
- AeternaError - enum：统一错误码
- ErrorCategory - enum：HAL/Motion/Scan/Flow/Config 分类
- Result<T> - 模板：返回值 + 错误码，替代 bool 返回
- ErrorHandler - 错误处理器注册和执行
- ErrorCollector - 错误收集和统计

**代码规范目标:**
- 静态分析: cppcheck + clang-tidy → 0 warning
- 内存检查: Dr.Memory → 0 leak
- 编译优化: -O2 -Wall -Wextra → 0 warning
- 命名规范: 类 PascalCase / 方法 camelCase / 变量 m_prefix

---

## 📊 图表类型说明

每个文件夹包含 3 种图表文件（使用 Mermaid 格式）：

### 1. 类图 (01-类图.mmd)
- 展示所有相关的类结构、继承关系、接口实现
- 包含类的属性和方法
- 展示类之间的依赖关系

### 2. 时序图 (02-时序图.mmd)
- 展示系统各组件之间的交互顺序
- 包含正常的业务流程时序
- 展示异常处理和错误恢复流程

### 3. 用户场景数据模拟仿真图 (03-用户场景数据模拟仿真图.mmd)
- 使用 Mermaid flowchart 和 sequenceDiagram
- 展示实际使用场景
- 包含模拟数据配置示例（JSON 格式）
- 展示数据流和处理流程

---

## 🔧 使用方法

### 查看图表

这些 `.mmd` 文件使用 **Mermaid** 语法编写，可以通过以下方式查看：

1. **IDE 插件:**
   - VS Code: 安装 "Mermaid Markdown Syntax Highlighting" 或 "Mermaid Preview"
   - JetBrains: 安装 "Mermaid" 插件

2. **在线查看:**
   - 访问 [Mermaid Live Editor](https://mermaid.live)
   - 粘贴文件内容即可渲染

3. **文档集成:**
   - 支持 Markdown 嵌入: ` ```mermaid ... ``` `
   - GitHub/GitLab 原生支持 Mermaid 渲染

### 编辑图表

1. 使用支持 Mermaid 的 Markdown 编辑器
2. 参考 Mermaid 官方文档: https://mermaid.js.org/
3. 在 Live Editor 中编辑并预览

---

## 📝 文档生成时间

- 创建时间: 2026-05-26
- 基于文档: rewrite-schedule-v2.md
- 生成工具: AI Assistant

---

## 🎯 开发优先级与依赖关系

```
Phase 13 (技术债务+HAL插件化)
    │
    ├──→ Phase 14 (集成测试+性能基准)
    │         │
    │         └──→ Phase 17 (生产化打磨)
    │
    └──→ Phase 15 (诊断监控面板) ──→ 可与 Phase 16 并行
    │
    └──→ Phase 16 (流程编辑器) ──→ 可与 Phase 15 并行
```

**关键路径**: Phase 13 → Phase 14 → Phase 17

**可并行**: Phase 15 和 Phase 16 互不依赖，可同时开发

---

## 📚 相关资源

- 主计划文档: [rewrite-schedule-v2.md](../rewrite-schedule-v2.md)
- 架构文档: [architecture.mmd](../architecture.mmd)
- MVC 微内核重设计: [mvc-microkernel-redesign.md](../mvc-microkernel-redesign.md)
