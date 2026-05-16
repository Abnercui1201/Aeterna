#ifndef MOTIONSTEPPLUGIN_H
#define MOTIONSTEPPLUGIN_H

#include <QObject>
#include <QtPlugin>
#include "shared/IStepSequence.h"
#include "shared/IMotionEngine.h"

/**
 * @brief 绝对运动步骤处理器
 */
class MoveAbsStepHandler : public QObject, public IStepHandler {
    Q_OBJECT
    Q_INTERFACES(IStepHandler)
public:
    MoveAbsStepHandler(IMotionEngine* engine);
    
    QString stepType() const override { return "MoveAbs"; }
    QString displayName() const override { return "绝对定位"; }
    bool validate(const QVariantMap& params, QString& error) const override;
    StepResult execute(const StepContext& context) override;
    bool isComplete(const StepContext& context) override;
    void abort() override;
    int estimatedDuration(const QVariantMap& params) const override;
    
private:
    IMotionEngine* m_engine;
    int m_axis = 0;
};

/**
 * @brief 相对运动步骤处理器
 */
class MoveRelStepHandler : public QObject, public IStepHandler {
    Q_OBJECT
    Q_INTERFACES(IStepHandler)
public:
    MoveRelStepHandler(IMotionEngine* engine);
    
    QString stepType() const override { return "MoveRel"; }
    QString displayName() const override { return "相对定位"; }
    bool validate(const QVariantMap& params, QString& error) const override;
    StepResult execute(const StepContext& context) override;
    bool isComplete(const StepContext& context) override;
    void abort() override;
    int estimatedDuration(const QVariantMap& params) const override;
    
private:
    IMotionEngine* m_engine;
    int m_axis = 0;
};

/**
 * @brief 直线插补步骤处理器
 */
class LineInterpStepHandler : public QObject, public IStepHandler {
    Q_OBJECT
    Q_INTERFACES(IStepHandler)
public:
    LineInterpStepHandler(IMotionEngine* engine);
    
    QString stepType() const override { return "LineInterp"; }
    QString displayName() const override { return "直线插补"; }
    bool validate(const QVariantMap& params, QString& error) const override;
    StepResult execute(const StepContext& context) override;
    bool isComplete(const StepContext& context) override;
    void abort() override;
    int estimatedDuration(const QVariantMap& params) const override;
    
private:
    IMotionEngine* m_engine;
    int m_coordSystem = 0;
};

/**
 * @brief 圆弧插补步骤处理器
 */
class ArcInterpStepHandler : public QObject, public IStepHandler {
    Q_OBJECT
    Q_INTERFACES(IStepHandler)
public:
    ArcInterpStepHandler(IMotionEngine* engine);
    
    QString stepType() const override { return "ArcInterp"; }
    QString displayName() const override { return "圆弧插补"; }
    bool validate(const QVariantMap& params, QString& error) const override;
    StepResult execute(const StepContext& context) override;
    bool isComplete(const StepContext& context) override;
    void abort() override;
    int estimatedDuration(const QVariantMap& params) const override;
    
private:
    IMotionEngine* m_engine;
    int m_coordSystem = 0;
};

/**
 * @brief 等待步骤处理器
 */
class WaitStepHandler : public QObject, public IStepHandler {
    Q_OBJECT
    Q_INTERFACES(IStepHandler)
public:
    WaitStepHandler();
    
    QString stepType() const override { return "Wait"; }
    QString displayName() const override { return "等待"; }
    bool validate(const QVariantMap& params, QString& error) const override;
    StepResult execute(const StepContext& context) override;
    bool isComplete(const StepContext& context) override;
    void abort() override;
    int estimatedDuration(const QVariantMap& params) const override;
    
private:
    qint64 m_startTime = 0;
    int m_duration = 0;
    bool m_started = false;
};

/**
 * @brief IO输出步骤处理器
 */
class IOOutputStepHandler : public QObject, public IStepHandler {
    Q_OBJECT
    Q_INTERFACES(IStepHandler)
public:
    IOOutputStepHandler(IMotionEngine* engine);
    
    QString stepType() const override { return "IOOutput"; }
    QString displayName() const override { return "IO输出"; }
    bool validate(const QVariantMap& params, QString& error) const override;
    StepResult execute(const StepContext& context) override;
    bool isComplete(const StepContext& context) override { return true; }
    void abort() override {}
    int estimatedDuration(const QVariantMap& params) const override { return 10; }
    
private:
    IMotionEngine* m_engine;
};

/**
 * @brief Motion Step Plugin - 包含所有运动相关的步骤
 */
class MotionStepPlugin : public QObject, public IStepSequencePlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "com.aeterna.IStepSequencePlugin" FILE "MotionStepPlugin.json")
    Q_INTERFACES(IStepSequencePlugin)
public:
    MotionStepPlugin(QObject* parent = nullptr);
    
    bool initialize(const QVariantMap& config) override;
    void release() override;
    QList<IStepHandler*> handlers() const override;
    IStepHandler* handler(const QString& stepType) const override;
    QString name() const override { return "MotionStepPlugin"; }
    QString version() const override { return "1.0.0"; }
    
private:
    QList<IStepHandler*> m_handlers;
    IMotionEngine* m_engine = nullptr;
};

#endif // MOTIONSTEPPLUGIN_H
