#include "TriggerManager.h"

TriggerManager::TriggerManager(QObject* parent)
    : QObject(parent)
{
}

void TriggerManager::addTriggerRule(const TriggerRule& rule)
{
    QMutexLocker locker(&m_mutex);
    m_rules[rule.ruleId] = rule;
    emit triggerRuleAdded(rule.ruleId);
}

void TriggerManager::removeTriggerRule(const QString& ruleId)
{
    QMutexLocker locker(&m_mutex);
    m_rules.remove(ruleId);
    if (m_timers.contains(ruleId)) {
        m_timers[ruleId]->stop();
        delete m_timers[ruleId];
        m_timers.remove(ruleId);
    }
    emit triggerRuleRemoved(ruleId);
}

void TriggerManager::enableTriggerRule(const QString& ruleId, bool enabled)
{
    QMutexLocker locker(&m_mutex);
    if (m_rules.contains(ruleId)) {
        m_rules[ruleId].enabled = enabled;
    }
}

void TriggerManager::triggerManual(const QString& taskId)
{
    TriggerInfo info;
    info.type = TriggerType::Manual;
    info.source = "Manual";
    info.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    fireTrigger(taskId, info);
}

void TriggerManager::triggerIO(const QString& taskId, const QString& ioSource, const QVariantMap& params)
{
    TriggerInfo info;
    info.type = TriggerType::IO;
    info.source = ioSource;
    info.parameters = params;
    info.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    fireTrigger(taskId, info);
}

void TriggerManager::triggerTimer(const QString& taskId, int intervalMs, const QVariantMap& params)
{
    TriggerInfo info;
    info.type = TriggerType::Timer;
    info.source = "Timer";
    info.parameters = params;
    info.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    fireTrigger(taskId, info);
}

void TriggerManager::triggerExternal(const QString& taskId, const QString& source, const QVariantMap& params)
{
    TriggerInfo info;
    info.type = TriggerType::ExternalCommand;
    info.source = source;
    info.parameters = params;
    info.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    fireTrigger(taskId, info);
}

void TriggerManager::triggerVision(const QString& taskId, const QString& visionResult, const QVariantMap& params)
{
    TriggerInfo info;
    info.type = TriggerType::VisionResult;
    info.source = visionResult;
    info.parameters = params;
    info.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    fireTrigger(taskId, info);
}

void TriggerManager::triggerStation(const QString& taskId, const QString& stationName, const QVariantMap& params)
{
    TriggerInfo info;
    info.type = TriggerType::StationSignal;
    info.source = stationName;
    info.parameters = params;
    info.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    fireTrigger(taskId, info);
}

void TriggerManager::startTimerTrigger(const QString& taskId)
{
    QMutexLocker locker(&m_mutex);
    if (m_timers.contains(taskId)) {
        return;
    }

    QTimer* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &TriggerManager::onTimerTrigger);
    timer->setProperty("taskId", taskId);

    int intervalMs = 1000;
    for (const auto& rule : m_rules) {
        if (rule.taskId == taskId && rule.type == TriggerType::Timer) {
            if (rule.conditions.contains("intervalMs")) {
                intervalMs = rule.conditions["intervalMs"].toInt();
            }
            break;
        }
    }

    timer->start(intervalMs);
    m_timers[taskId] = timer;
}

void TriggerManager::stopTimerTrigger(const QString& taskId)
{
    QMutexLocker locker(&m_mutex);
    if (m_timers.contains(taskId)) {
        m_timers[taskId]->stop();
        delete m_timers[taskId];
        m_timers.remove(taskId);
    }
}

void TriggerManager::onTimerTrigger()
{
    QTimer* timer = qobject_cast<QTimer*>(sender());
    if (timer) {
        QString taskId = timer->property("taskId").toString();
        triggerTimer(taskId, 0);
    }
}

void TriggerManager::fireTrigger(const QString& taskId, const TriggerInfo& info)
{
    emit triggerFired(taskId, info);
    if (m_triggerCallback) {
        m_triggerCallback(taskId, info);
    }
}
