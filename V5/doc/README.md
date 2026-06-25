# V5 文档索引

> 本目录包含 Aeterna V5 的全部规划文档。
> 开发时请先阅读 [design-philosophy-v5.md](design/design-philosophy-v5.md)，然后按 [development-guide.md](development-guide.md) 逐模块手写代码。

---

## 快速入口

| 文档 | 说明 |
|------|------|
| [**requirements-v5.md**](../requirements-v5.md) | V5 全量综合需求规格说明书（12大类50+需求项） |
| [**development-guide.md**](development-guide.md) | 开发指南：48步开发顺序、编码规范、每模块验收标准 |
| [**design/design-philosophy-v5.md**](design/design-philosophy-v5.md) | 综合设计哲学：27条原则 + 审计清单 |
| [**architecture/hardware-registry-design.md**](architecture/hardware-registry-design.md) | **★ 倍福风格硬件注册表**（add任意品牌硬件，JSON配置驱动，切换硬件零代码修改） |
| [**architecture/iomap-device-design.md**](architecture/iomap-device-design.md) | **★ IOMap+抽象设备层**（高性能批量交换，支持200次/秒定位运动，阻塞+扫描双模式） |
| [**architecture/device-lifecycle-design.md**](architecture/device-lifecycle-design.md) | **★ 设备生命周期与所有权**（静态所有权+Qt对象树，原始指针零开销，热加载安全方案） |
| [**architecture/v5-full-architecture.md**](architecture/v5-full-architecture.md) | **★★★ V5 全景架构设计**（九层分层+数据流全链路+固晶/SMT 工艺落地+开发路线图） |
| [**architecture/debug-tools-design.md**](architecture/debug-tools-design.md) | **★★ 调试工具套件**（示波器+变量监控+设备树+IO面板+性能分析器，对标倍福 Scope View） |
| [**architecture/motion-card-architecture.md**](architecture/motion-card-architecture.md) | **★★★ 控制卡架构对标设计**（雷赛/汇川/固高/正运动/ACS/Aerotech对标，三层驱动架构，IOMap批量交换，能力查询，未来扩展EtherCAT/IO/相机） |
| [**architecture/task-scheduler-and-semiconductor-optimization.md**](architecture/task-scheduler-and-semiconductor-optimization.md) | **★★★ 任务调度引擎+半导体极速优化**（可配置周期/优先级/核心亲和，14项半导体优化，时间预算分析，固晶机20K→40K UPH） |

---

## 目录结构

```
V5/doc/
├── design/                              # 设计文档
│   └── design-philosophy-v5.md          # V5 综合设计哲学（27条原则）
│
├── architecture/                        # 架构设计
│   ├── hardware-registry-design.md      # ★ 倍福风格硬件注册表（add任意品牌，JSON配置驱动）
│   ├── iomap-device-design.md           # ★ IOMap+抽象设备层（高性能，200次/秒，阻塞+扫描双模式）
│   ├── device-lifecycle-design.md       # ★ 设备生命周期与所有权（静态所有权+Qt对象树）
│   ├── v5-full-architecture.md          # ★★★ V5 全景架构（九层分层+数据流+工艺落地）
│   ├── architecture-overview.md         # 平台架构总览图（Mermaid）
│   ├── mvc-microkernel-redesign.md      # MVC 与微内核重设计
│   ├── plugin-architecture.md           # 统一插件架构（HAL+Business）
│   └── hot-update-design.md             # 热更新与状态持久化
│
├── schedule/                            # 开发计划（V1→V4 全部历史）
│   ├── rewrite-roadmap.md               # C++ 能力成长路线图
│   ├── rewrite-schedule-v1.md           # V1 精确到小时的重写计划
│   ├── rewrite-schedule-v2.md           # V2 骨架先行重写计划
│   ├── rewrite-schedule-v2-alt.md       # V2 备份版本
│   ├── rewrite-schedule-v3.md           # V3 微内核+MVC 计划
│   ├── rewrite-schedule-v4.md           # V4 七层架构计划
│   ├── rewrite-recommendations.md       # 重写建议书（问题诊断）
│   ├── daily-dev-readme.md              # 每日开发图索引
│   ├── test-mermaid.md                  # Mermaid 测试
│   └── Day01-Phase13-*/                 # Day01-Day05 每日类图/时序图/仿真图
│       ├── 01-类图.md
│       ├── 02-时序图.md
│       └── 03-用户场景数据模拟仿真图.md
│
├── analysis/                            # 分析报告
│   ├── executive-summary.md             # 执行摘要（B+评级）
│   ├── architecture-analysis-report.md  # 180+源文件架构分析
│   ├── optimization-framework.md        # 框架优化方案（B+→A+）
│   ├── optimization-migration-guide.md  # 优化实施指南
│   ├── project-memory.md                # 260510 版本项目记忆
│   └── project-memory-main.md           # 主项目记忆
│
└── flow-engine/                         # 流程引擎文档
    ├── station-flow-architecture-v1.md  # 工位流程引擎架构 v1
    ├── station-flow-architecture-v2.md  # 低延迟架构设计 v2（12条哲学审计）
    ├── flow-platform-abstraction.md     # 流程平台抽象层（三张表）
    └── step-sequence-plugin-framework.md # 步骤序列插件框架
```

---

## 文档来源映射

| V5/doc 位置 | 原始来源 | 版本 |
|-------------|---------|------|
| design/DESIGN_PHILOSOPHY.md | 260510/Aeterna/DESIGN_PHILOSOPHY.md | 原始 |
| architecture/* | docs/*.md | V2 |
| schedule/rewrite-roadmap.md | docs/rewrite-roadmap.md | V1 |
| schedule/rewrite-schedule-v1.md | docs/rewrite-schedule.md | V1 |
| schedule/rewrite-schedule-v2*.md | docs/rewrite-schedule-v2.md + doc/ | V2 |
| schedule/rewrite-schedule-v3.md | V3/rewrite-schedule-v3.md | V3 |
| schedule/rewrite-schedule-v4.md | V4/rewrite-schedule-v4.md | V4 |
| analysis/* | 260510/Aeterna/*.md | 原始分析 |
| flow-engine/* | 260510/Aeterna/docs/*.md | 原始设计 |
| schedule/Day01-05/ | docs/rewrite-schedule-v2/Day01-05/ | V2 |

---

## 推荐阅读顺序

### 首次阅读（理解全局）

1. [design-philosophy-v5.md](design/design-philosophy-v5.md) — 理解 27 条设计原则
2. [requirements-v5.md](../requirements-v5.md) — 理解全部需求
3. [analysis/executive-summary.md](analysis/executive-summary.md) — 理解原始项目现状
4. [architecture-overview.md](architecture/architecture-overview.md) — 理解架构总览

### 开始编码（按模块）

1. [development-guide.md](development-guide.md) — 按步骤开发
2. [mvc-microkernel-redesign.md](architecture/mvc-microkernel-redesign.md) — MVC 设计细节
3. [plugin-architecture.md](architecture/plugin-architecture.md) — 插件设计细节
4. [hot-update-design.md](architecture/hot-update-design.md) — 热更新设计

### 深入理解（流程引擎）

1. [station-flow-architecture-v2.md](flow-engine/station-flow-architecture-v2.md) — 低延迟设计
2. [flow-platform-abstraction.md](flow-engine/flow-platform-abstraction.md) — 平台抽象
3. [step-sequence-plugin-framework.md](flow-engine/step-sequence-plugin-framework.md) — 插件框架

### 历史参考

1. [rewrite-recommendations.md](schedule/rewrite-recommendations.md) — 问题诊断
2. [architecture-analysis-report.md](analysis/architecture-analysis-report.md) — 完整分析
3. [optimization-framework.md](analysis/optimization-framework.md) — 优化方案
