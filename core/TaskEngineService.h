#ifndef TASKENGINESERVICE_H
#define TASKENGINESERVICE_H

#include <QObject>
#include <QMap>
#include <QMutex>
#include "core/TaskEngine.h"
#include "core/FlowCompiler.h"
#include "core/TaskContext.h"

class TaskEngineService : public QObject {
    Q_OBJECT
public:
    explicit TaskEngineService(QObject* parent = nullptr);

    TaskEngine* taskEngine() { return m_engine; }

    bool createTask(const QString& taskId, const QString& taskName, const CompiledFlow& flow);
    bool deleteTask(const QString& taskId);

    bool startTask(const QString& taskId, const QString& triggerType = "Manual");
    bool pauseTask(const QString& taskId);
    bool resumeTask(const QString& taskId);
    bool stopTask(const QString& taskId);

    bool setTaskExceptionPolicy(const QString& taskId, ExceptionStrategy strategy, int maxRetries = 3);

    bool configureTaskTrigger(const QString& taskId, const QString& ruleId,
                              TriggerType type, const QVariantMap& conditions = QVariantMap());

    TaskExecutionStatus getTaskStatus(const QString& taskId) const;
    QList<TaskExecutionStatus> getAllTaskStatuses() const;

    int activeTaskCount() const;
    int totalTaskCount() const;

signals:
    void taskCreated(const QString& taskId, const QString& taskName);
    void taskDeleted(const QString& taskId);
    void taskStateChanged(const QString& taskId, TaskState oldState, TaskState newState);
    void taskStepChanged(const QString& taskId, int currentStep, int totalSteps);
    void taskCompleted(const QString& taskId, bool success, const QString& error);
    void taskExceptionOccurred(const QString& taskId, const QString& error, ExceptionStrategy strategy);

private:
    void setupHandlers();

    TaskEngine* m_engine;
    mutable QMutex m_mutex;
};

#endif
