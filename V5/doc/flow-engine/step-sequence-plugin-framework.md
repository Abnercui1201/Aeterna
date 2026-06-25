# Aeterna Step Sequence Plugin Framework

## 概述

本框架将原有的 `StepSequenceManager` 改造为插件化架构，支持动态加载步骤处理器，便于扩展新的步骤类型。

## 架构设计

```
┌─────────────────────────────────────────────────────────────────┐
│                         Aeterna Core                             │
├─────────────────────────────────────────────────────────────────┤
│  StepManager (核心调度器)                                        │
│  ├── 插件加载/卸载                                               │
│  ├── 步骤序列管理                                                 │
│  ├── 执行状态机                                                   │
│  └── 错误处理                                                     │
│                                                                  │
│  ServiceBus (服务总线)                                           │
│  └── 依赖注入容器                                                  │
│                                                                  │
│  SystemStateManager (状态管理)                                   │
│  └── 全局状态同步                                                  │
└─────────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────────┐
│                    Step Plugin Layer                            │
├─────────────────────────────────────────────────────────────────┤
│                                                                  │
│  ┌─────────────────────────────────────────────────────────┐   │
│  │ MotionStepPlugin (内置)                                  │   │
│  │ ├── MoveAbsStepHandler   - 绝对定位                       │   │
│  │ ├── MoveRelStepHandler   - 相对定位                       │   │
│  │ ├── LineInterpHandler    - 直线插补                       │   │
│  │ ├── ArcInterpHandler     - 圆弧插补                       │   │
│  │ ├── WaitStepHandler      - 等待延时                       │   │
│  │ └── IOOutputStepHandler  - IO输出                        │   │
│  └─────────────────────────────────────────────────────────┘   │
│                                                                  │
│  ┌─────────────────────────────────────────────────────────┐   │
│  │ LogicStepPlugin (可扩展)                                 │   │
│  │ ├── ConditionHandler     - 条件判断                       │   │
│  │ ├── LoopHandler          - 循环控制                     │   │
│  │ ├── SubSequenceHandler   - 子程序调用                    │   │
│  │ └── VariableHandler      - 变量操作                     │   │
│  └─────────────────────────────────────────────────────────┘   │
│                                                                  │
│  ┌─────────────────────────────────────────────────────────┐   │
│  │ VisionStepPlugin (可扩展)                                │   │
│  │ ├── TriggerCapture       - 触发拍照                     │   │
│  │ ├── WaitResult           - 等待检测结果                 │   │
│  │ └── GotoPosition         - 运动到检测位置              │   │
│  └─────────────────────────────────────────────────────────┘   │
│                                                                  │
└─────────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────────┐
│                    Hardware Abstraction                          │
├─────────────────────────────────────────────────────────────────┤
│  IMotionEngine (插件)                                            │
│  ├── EtherCAT Engine                                             │
│  ├── Pulse Engine                                                  │
│  └── Googol Engine                                                 │
└─────────────────────────────────────────────────────────────────┘
```

## 接口定义

### IStepHandler (步骤处理器接口)

每个步骤类型必须实现此接口：

```cpp
class IStepHandler {
public:
    virtual QString stepType() const = 0;        // 类型标识
    virtual QString displayName() const = 0;     // 显示名称
    virtual bool validate(const QVariantMap&, QString&) const = 0;  // 参数验证
    virtual StepResult execute(const StepContext&) = 0;             // 执行
    virtual bool isComplete(const StepContext&) = 0;                // 完成检查
    virtual void abort() = 0;                                      // 中止
    virtual int estimatedDuration(const QVariantMap&) const = 0;    // 估计时间
};
```

### IStepSequencePlugin (插件接口)

```cpp
class IStepSequencePlugin {
public:
    virtual bool initialize(const QVariantMap& config) = 0;
    virtual void release() = 0;
    virtual QList<IStepHandler*> handlers() const = 0;
    virtual QString name() const = 0;
    virtual QString version() const = 0;
};
```

## 步骤定义

```cpp
struct StepDefinition {
    QString type;           // 步骤类型，如 "MoveAbs"
    QString name;         // 步骤名称
    QVariantMap parameters; // 参数
    int timeoutMs;        // 超时时间
    bool skipOnError;     // 错误时跳过
};
```

## 示例：定义一个步骤序列

```cpp
StepManager* manager = new StepManager(parent);

// 加载插件
manager->loadPlugin("plugins/MotionStepPlugin.dll");

// 定义步骤
QList<StepDefinition> steps;

StepDefinition step1;
step1.type = "MoveAbs";
step1.name = "移动到起始位置";
step1.parameters["axis"] = 1;
step1.parameters["target"] = 100.0;
step1.parameters["velocity"] = 500.0;
steps.append(step1);

StepDefinition step2;
step2.type = "Wait";
step2.name = "等待稳定";
step2.parameters["duration"] = 500;  // ms
steps.append(step2);

StepDefinition step3;
step3.type = "LineInterp";
step3.name = "直线插补到目标";
step3.parameters["coordSystem"] = 1;
step3.parameters["axes"] = QVariantList{1, 2};
step3.parameters["targets"] = QVariantList{200.0, 150.0};
step3.parameters["velocity"] = 300.0;
steps.append(step3);

// 设置并执行
manager->setSteps(steps);
manager->start();
```

## 创建自定义步骤插件

1. 创建新的 .h 和 .cpp 文件
2. 继承 `QObject` 和 `IStepHandler`
3. 使用 `Q_INTERFACES(IStepHandler)`
4. 实现所有纯虚函数
5. 编译为 Qt 插件

### 示例：自定义日志步骤

```cpp
// LogStepHandler.h
#ifndef LOGSTEPHANDLER_H
#define LOGSTEPHANDLER_H

#include <QObject>
#include "shared/IStepSequence.h"

class LogStepHandler : public QObject, public IStepHandler {
    Q_OBJECT
    Q_INTERFACES(IStepHandler)
public:
    LogStepHandler();
    
    QString stepType() const override { return "Log"; }
    QString displayName() const override { return "日志记录"; }
    bool validate(const QVariantMap& params, QString& error) const override;
    StepResult execute(const StepContext& context) override;
    bool isComplete(const StepContext& context) override { return true; }
    void abort() override {}
    int estimatedDuration(const QVariantMap& params) const override { return 0; }
};

#endif
```

```cpp
// LogStepHandler.cpp
#include "LogStepHandler.h"
#include <QDebug>

bool LogStepHandler::validate(const QVariantMap& params, QString& error) const
{
    if (!params.contains("message")) {
        error = "Missing 'message' parameter";
        return false;
    }
    return true;
}

StepResult LogStepHandler::execute(const StepContext& context)
{
    QString msg = context.parameters["message"].toString();
    QString level = context.parameters.value("level", "info").toString();
    
    qDebug() << "[" << level.toUpper() << "] Step" << context.stepIndex << ":" << msg;
    
    return StepResult::Ok("Logged: " + msg);
}
```

## 后续扩展方向

1. **可视化编辑器** - 拖拽式步骤序列编辑
2. **条件分支** - If/Else、Switch 等控制流
3. **循环结构** - For、While、Repeat
4. **子程序** - 调用其他步骤序列
5. **并行执行** - 同时执行多个步骤
6. **错误恢复** - Try/Catch/Finally
7. **变量系统** - 动态参数、计算表达式
8. **脚本支持** - Lua/JavaScript 脚本步骤

## 文件列表

| 文件 | 说明 |
|------|------|
| `shared/IStepSequence.h` | 步骤插件接口定义 |
| `core/StepManager.h/cpp` | 核心步骤管理器 |
| `plugins/MotionStepPlugin.h/cpp` | 运动步骤插件 |
| `plugins/MotionStepPlugin.json` | 插件元数据 |

## 迁移指南

从旧版 `StepSequenceManager` 迁移：

1. 将 `StepAction` 列表转换为 `StepDefinition` 列表
2. 使用 `StepManager` 替代 `StepSequenceManager`
3. 加载 `MotionStepPlugin` 插件
4. 更新信号槽连接（信号名称略有变化）
