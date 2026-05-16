#ifndef ISTEPSEQUENCE_H
#define ISTEPSEQUENCE_H

#include <QtCore/qglobal.h>
#include <QtCore/QVariantMap>
#include <QtCore/QString>
#include <QtCore/QObject>
#include <QtCore/QtPlugin>

/**
 * @brief 步骤执行结果
 */
struct StepResult {
    bool success;
    QString message;
    QVariantMap output;
    
    StepResult(bool ok = true, const QString& msg = "") 
        : success(ok), message(msg) {}
    
    static StepResult Ok(const QString& msg = "") { return StepResult(true, msg); }
    static StepResult Error(const QString& msg) { return StepResult(false, msg); }
};

/**
 * @brief 步骤上下文 - 包含执行所需的所有信息
 */
struct StepContext {
    int stepIndex;              // 步骤索引
    QString stepType;           // 步骤类型标识
    QVariantMap parameters;     // 步骤参数
    QVariantMap globals;        // 全局变量/状态
    
    StepContext() : stepIndex(0) {}
};

/**
 * @brief 步骤处理器接口
 * 每个具体步骤类型实现此接口
 */
class IStepHandler {
public:
    virtual ~IStepHandler() {}
    
    // 步骤类型标识
    virtual QString stepType() const = 0;
    
    // 步骤显示名称
    virtual QString displayName() const = 0;
    
    // 验证参数是否有效
    virtual bool validate(const QVariantMap& params, QString& error) const = 0;
    
    // 执行步骤
    virtual StepResult execute(const StepContext& context) = 0;
    
    // 检查是否完成（用于异步步骤）
    virtual bool isComplete(const StepContext& context) = 0;
    
    // 取消/停止步骤
    virtual void abort() = 0;
    
    // 估计执行时间（毫秒，0表示未知）
    virtual int estimatedDuration(const QVariantMap& params) const = 0;
};

/**
 * @brief 步骤序列插件接口
 * 插件可以注册一个或多个步骤处理器
 */
class IStepSequencePlugin {
public:
    virtual ~IStepSequencePlugin() {}
    
    // 初始化插件
    virtual bool initialize(const QVariantMap& config) = 0;
    
    // 释放资源
    virtual void release() = 0;
    
    // 获取插件提供的步骤处理器列表
    virtual QList<IStepHandler*> handlers() const = 0;
    
    // 获取特定类型的处理器
    virtual IStepHandler* handler(const QString& stepType) const = 0;
    
    // 插件名称和版本
    virtual QString name() const = 0;
    virtual QString version() const = 0;
};

// 定义接口标识符
#define IStepHandler_IID "com.aeterna.IStepHandler/1.0"
#define IStepSequencePlugin_IID "com.aeterna.IStepSequencePlugin/1.0"

Q_DECLARE_INTERFACE(IStepHandler, IStepHandler_IID)
Q_DECLARE_INTERFACE(IStepSequencePlugin, IStepSequencePlugin_IID)

#endif // ISTEPSEQUENCE_H
