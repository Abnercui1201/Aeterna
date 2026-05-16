#ifndef TRIGGERMANAGER_H
#define TRIGGERMANAGER_H

#include <QObject>
#include <QMap>
#include <QTimer>
#include <QMutex>
#include <functional>
#include "core/TaskContext.h"

struct TriggerRule {
    QString ruleId;
    QString taskId;
    TriggerType type;
    QString source;
    QVariantMap conditions;
    bool enabled = true;
    int priority = 0;
};

using TriggerCallback = std::function<void(const QString& taskId, const TriggerInfo& info)>;

class TriggerManager : public QObject {
    Q_OBJECT
public:
    explicit TriggerManager(QObject* parent = nullptr);

    void setTriggerCallback(TriggerCallback callback) { m_triggerCallback = callback; }

    void addTriggerRule(const TriggerRule& rule);
    void removeTriggerRule(const QString& ruleId);
    void enableTriggerRule(const QString& ruleId, bool enabled);

    void triggerManual(const QString& taskId);
    void triggerIO(const QString& taskId, const QString& ioSource, const QVariantMap& params = QVariantMap());
    void triggerTimer(const QString& taskId, int intervalMs, const QVariantMap& params = QVariantMap());
    void triggerExternal(const QString& taskId, const QString& source, const QVariantMap& params = QVariantMap());
    void triggerVision(const QString& taskId, const QString& visionResult, const QVariantMap& params = QVariantMap());
    void triggerStation(const QString& taskId, const QString& stationName, const QVariantMap& params = QVariantMap());

    void startTimerTrigger(const QString& taskId);
    void stopTimerTrigger(const QString& taskId);

signals:
    void triggerFired(const QString& taskId, const TriggerInfo& info);
    void triggerRuleAdded(const QString& ruleId);
    void triggerRuleRemoved(const QString& ruleId);

private slots:
    void onTimerTrigger();

private:
    void fireTrigger(const QString& taskId, const TriggerInfo& info);

    QMap<QString, TriggerRule> m_rules;
    QMap<QString, QTimer*> m_timers;
    TriggerCallback m_triggerCallback;
    mutable QMutex m_mutex;
};

#endif
