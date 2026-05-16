#include "MotionStepPlugin.h"
#include "core/ServiceBus.h"
#include <QDebug>
#include <QDateTime>
#include<cmath>
// ==================== MoveAbsStepHandler ====================

MoveAbsStepHandler::MoveAbsStepHandler(IMotionEngine* engine) : m_engine(engine) {}

bool MoveAbsStepHandler::validate(const QVariantMap& params, QString& error) const
{
    if (!params.contains("axis")) { error = "Missing 'axis' parameter"; return false; }
    if (!params.contains("target")) { error = "Missing 'target' parameter"; return false; }
    if (!params.contains("velocity")) { error = "Missing 'velocity' parameter"; return false; }
    return true;
}

StepResult MoveAbsStepHandler::execute(const StepContext& context)
{
    if (!m_engine) {
        return StepResult::Error("Motion engine not available");
    }
    
    m_axis = context.parameters["axis"].toInt();
    double target = context.parameters["target"].toDouble();
    double velocity = context.parameters["velocity"].toDouble();
    
    short ret = m_engine->moveAbs(m_axis, target, velocity);
    if (ret != 0) {
        return StepResult::Error(QString("MoveAbs failed, code: %1").arg(ret));
    }
    
    return StepResult::Ok("MoveAbs command sent");
}

bool MoveAbsStepHandler::isComplete(const StepContext& context)
{
    if (!m_engine) return false;
    
    int axis = context.parameters["axis"].toInt();
    AxisState state = m_engine->getAxisState(axis);
    return !state.isMoving;
}

void MoveAbsStepHandler::abort()
{
    if (m_engine) {
        m_engine->stop(m_axis);
    }
}

int MoveAbsStepHandler::estimatedDuration(const QVariantMap& params) const
{
    // 简单估计：距离 / 速度 * 1000ms
    double target = params["target"].toDouble();
    double velocity = params["velocity"].toDouble();
    if (velocity <= 0) return 0;
    return static_cast<int>(qAbs(target) / velocity * 1000);
}

// ==================== MoveRelStepHandler ====================

MoveRelStepHandler::MoveRelStepHandler(IMotionEngine* engine) : m_engine(engine) {}

bool MoveRelStepHandler::validate(const QVariantMap& params, QString& error) const
{
    if (!params.contains("axis")) { error = "Missing 'axis' parameter"; return false; }
    if (!params.contains("distance")) { error = "Missing 'distance' parameter"; return false; }
    if (!params.contains("velocity")) { error = "Missing 'velocity' parameter"; return false; }
    return true;
}

StepResult MoveRelStepHandler::execute(const StepContext& context)
{
    if (!m_engine) {
        return StepResult::Error("Motion engine not available");
    }
    
    m_axis = context.parameters["axis"].toInt();
    double distance = context.parameters["distance"].toDouble();
    double velocity = context.parameters["velocity"].toDouble();
    
    short ret = m_engine->moveRel(m_axis, distance, velocity);
    if (ret != 0) {
        return StepResult::Error(QString("MoveRel failed, code: %1").arg(ret));
    }
    
    return StepResult::Ok("MoveRel command sent");
}

bool MoveRelStepHandler::isComplete(const StepContext& context)
{
    if (!m_engine) return false;
    
    int axis = context.parameters["axis"].toInt();
    AxisState state = m_engine->getAxisState(axis);
    return !state.isMoving;
}

void MoveRelStepHandler::abort()
{
    if (m_engine) {
        m_engine->stop(m_axis);
    }
}

int MoveRelStepHandler::estimatedDuration(const QVariantMap& params) const
{
    double distance = params["distance"].toDouble();
    double velocity = params["velocity"].toDouble();
    if (velocity <= 0) return 0;
    return static_cast<int>(qAbs(distance) / velocity * 1000);
}

// ==================== LineInterpStepHandler ====================

LineInterpStepHandler::LineInterpStepHandler(IMotionEngine* engine) : m_engine(engine) {}

bool LineInterpStepHandler::validate(const QVariantMap& params, QString& error) const
{
    if (!params.contains("coordSystem")) { error = "Missing 'coordSystem' parameter"; return false; }
    if (!params.contains("axes")) { error = "Missing 'axes' parameter"; return false; }
    if (!params.contains("targets")) { error = "Missing 'targets' parameter"; return false; }
    if (!params.contains("velocity")) { error = "Missing 'velocity' parameter"; return false; }
    
    QList<QVariant> axes = params["axes"].toList();
    QList<QVariant> targets = params["targets"].toList();
    if (axes.size() != targets.size()) {
        error = "axes and targets must have same size";
        return false;
    }
    return true;
}

StepResult LineInterpStepHandler::execute(const StepContext& context)
{
    if (!m_engine) {
        return StepResult::Error("Motion engine not available");
    }
    
    m_coordSystem = context.parameters["coordSystem"].toInt();
    
    QList<QVariant> axesVar = context.parameters["axes"].toList();
    QList<QVariant> targetsVar = context.parameters["targets"].toList();
    double velocity = context.parameters["velocity"].toDouble();
    
    QList<int> axes;
    QList<double> targets;
    
    for (const QVariant& v : axesVar) axes.append(v.toInt());
    for (const QVariant& v : targetsVar) targets.append(v.toDouble());
    
    short ret = m_engine->lineInterpolation(m_coordSystem, axes, targets, velocity);
    if (ret != 0) {
        return StepResult::Error(QString("Line interpolation failed, code: %1").arg(ret));
    }
    
    return StepResult::Ok("Line interpolation command sent");
}

bool LineInterpStepHandler::isComplete(const StepContext& context)
{
    if (!m_engine) return false;
    int coord = context.parameters["coordSystem"].toInt();
    return m_engine->isInterpolationDone(coord);
}

void LineInterpStepHandler::abort()
{
    if (m_engine) {
        m_engine->stopInterpolation(m_coordSystem);
    }
}

int LineInterpStepHandler::estimatedDuration(const QVariantMap& params) const
{
    // 计算总距离 / 速度
    QList<QVariant> targets = params["targets"].toList();
    double velocity = params["velocity"].toDouble();
    if (velocity <= 0) return 0;
    
    double totalDist = 0;
    for (const QVariant& v : targets) {
        totalDist += qAbs(v.toDouble());
    }
    return static_cast<int>(totalDist / velocity * 1000);
}

// ==================== ArcInterpStepHandler ====================

ArcInterpStepHandler::ArcInterpStepHandler(IMotionEngine* engine) : m_engine(engine) {}

bool ArcInterpStepHandler::validate(const QVariantMap& params, QString& error) const
{
    if (!params.contains("coordSystem")) { error = "Missing 'coordSystem' parameter"; return false; }
    if (!params.contains("axes")) { error = "Missing 'axes' parameter"; return false; }
    if (!params.contains("targets")) { error = "Missing 'targets' parameter"; return false; }
    if (!params.contains("radius")) { error = "Missing 'radius' parameter"; return false; }
    if (!params.contains("direction")) { error = "Missing 'direction' parameter"; return false; }
    if (!params.contains("velocity")) { error = "Missing 'velocity' parameter"; return false; }
    return true;
}

StepResult ArcInterpStepHandler::execute(const StepContext& context)
{
    if (!m_engine) {
        return StepResult::Error("Motion engine not available");
    }
    
    m_coordSystem = context.parameters["coordSystem"].toInt();
    
    QList<QVariant> axesVar = context.parameters["axes"].toList();
    QList<QVariant> targetsVar = context.parameters["targets"].toList();
    double radius = context.parameters["radius"].toDouble();
    int direction = context.parameters["direction"].toInt();
    double velocity = context.parameters["velocity"].toDouble();
    
    QList<int> axes;
    QList<double> targets;
    
    for (const QVariant& v : axesVar) axes.append(v.toInt());
    for (const QVariant& v : targetsVar) targets.append(v.toDouble());
    
    short ret = m_engine->arcInterpolation(m_coordSystem, axes, targets, radius, direction, velocity);
    if (ret != 0) {
        return StepResult::Error(QString("Arc interpolation failed, code: %1").arg(ret));
    }
    
    return StepResult::Ok("Arc interpolation command sent");
}

bool ArcInterpStepHandler::isComplete(const StepContext& context)
{
    if (!m_engine) return false;
    int coord = context.parameters["coordSystem"].toInt();
    return m_engine->isInterpolationDone(coord);
}

void ArcInterpStepHandler::abort()
{
    if (m_engine) {
        m_engine->stopInterpolation(m_coordSystem);
    }
}

int ArcInterpStepHandler::estimatedDuration(const QVariantMap& params) const
{
    // 圆弧长度 = 2πr * (角度/360)，这里简化估计
    double radius = params["radius"].toDouble();
    double velocity = params["velocity"].toDouble();
    if (velocity <= 0) return 0;
    
    // 估计半圆弧
    double arcLen = M_PI * radius;
    return static_cast<int>(arcLen / velocity * 1000);
}

// ==================== WaitStepHandler ====================

WaitStepHandler::WaitStepHandler() {}

bool WaitStepHandler::validate(const QVariantMap& params, QString& error) const
{
    if (!params.contains("duration")) {
        error = "Missing 'duration' parameter";
        return false;
    }
    return true;
}

StepResult WaitStepHandler::execute(const StepContext& context)
{
    m_duration = context.parameters["duration"].toInt();
    m_startTime = QDateTime::currentMSecsSinceEpoch();
    m_started = true;
    return StepResult::Ok(QString("Waiting for %1ms").arg(m_duration));
}

bool WaitStepHandler::isComplete(const StepContext& context)
{
    if (!m_started) return false;
    qint64 elapsed = QDateTime::currentMSecsSinceEpoch() - m_startTime;
    return elapsed >= m_duration;
}

void WaitStepHandler::abort()
{
    m_started = false;
}

int WaitStepHandler::estimatedDuration(const QVariantMap& params) const
{
    return params["duration"].toInt();
}

// ==================== IOOutputStepHandler ====================

IOOutputStepHandler::IOOutputStepHandler(IMotionEngine* engine) : m_engine(engine) {}

bool IOOutputStepHandler::validate(const QVariantMap& params, QString& error) const
{
    if (!params.contains("port")) { error = "Missing 'port' parameter"; return false; }
    if (!params.contains("value")) { error = "Missing 'value' parameter"; return false; }
    return true;
}

StepResult IOOutputStepHandler::execute(const StepContext& context)
{
    // IO输出通常是同步操作
    // 实际实现需要根据具体的IO接口
    int port = context.parameters["port"].toInt();
    bool value = context.parameters["value"].toBool();
    
    // 假设有 IO 接口在 motion engine 中
    // m_engine->setIO(port, value);
    
    return StepResult::Ok(QString("IO %1 set to %2").arg(port).arg(value));
}

// ==================== MotionStepPlugin ====================

MotionStepPlugin::MotionStepPlugin(QObject* parent) : QObject(parent) {}

bool MotionStepPlugin::initialize(const QVariantMap& config)
{
    // 从 ServiceBus 获取 MotionEngine
    m_engine = ServiceBus::instance().getService<IMotionEngine>("MotionEngine");
    
    if (!m_engine) {
        qWarning() << "MotionStepPlugin: MotionEngine not available, will be disabled";
        // 不返回 false，允许在模拟模式下运行
    }
    
    // 创建所有处理器
    m_handlers.append(new MoveAbsStepHandler(m_engine));
    m_handlers.append(new MoveRelStepHandler(m_engine));
    m_handlers.append(new LineInterpStepHandler(m_engine));
    m_handlers.append(new ArcInterpStepHandler(m_engine));
    m_handlers.append(new WaitStepHandler());
    m_handlers.append(new IOOutputStepHandler(m_engine));
    
    // 设置父子关系以便自动销毁
    for (IStepHandler* h : m_handlers) {
        QObject* obj = dynamic_cast<QObject*>(h);
        if (obj) obj->setParent(this);
    }
    
    return true;
}

void MotionStepPlugin::release()
{
    // 清理在 initialize 中创建的对象
    for (IStepHandler* h : m_handlers) {
        delete h;
    }
    m_handlers.clear();
}

QList<IStepHandler*> MotionStepPlugin::handlers() const
{
    return m_handlers;
}

IStepHandler* MotionStepPlugin::handler(const QString& stepType) const
{
    for (IStepHandler* h : m_handlers) {
        if (h->stepType() == stepType) {
            return h;
        }
    }
    return nullptr;
}
