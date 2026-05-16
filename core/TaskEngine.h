#ifndef TASKENGINE_H
#define TASKENGINE_H

#include <QObject>
#include <QMap>
#include <QThread>
#include <QMutex>
#include <QWaitCondition>
#include <memory>
#include <atomic>
#include "core/TaskContext.h"
#include "core/FlowCompiler.h"
#include "core/FlowExecutor.h"
#include "core/TriggerManager.h"

struct TaskExecutionStatus {
    QString taskId;
    TaskState state;
    int currentStepIndex;
    int totalSteps;
    QString errorMessage;
    int64_t startedAt;
    int64_t elapsedMs;
};

class TaskEngine : public QObject {
    Q_OBJECT
public:
    explicit TaskEngine(QObject* parent = nullptr);
    ~TaskEngine();

    void setMotionHandler(MotionStepHandler handler) { m_motionHandler = handler; }
    void setWaitHandler(WaitConditionHandler handler) { m_waitHandler = handler; }
    void setIOHandler(IOHandler handler) { m_ioHandler = handler; }

    TriggerManager* triggerManager() { return m_triggerMgr; }

    bool registerTask(const QString& taskId, const QString& taskName, const CompiledFlow& flow);
    bool unregisterTask(const QString& taskId);

    bool startTask(const QString& taskId, const TriggerInfo& triggerInfo = TriggerInfo());
    bool pauseTask(const QString& taskId);
    bool resumeTask(const QString& taskId);
    bool stopTask(const QString& taskId);
    bool abortTask(const QString& taskId);

    void startAllTasks();
    void stopAllTasks();
    void abortAllTasks();

    TaskContext* getTaskContext(const QString& taskId) const;
    TaskExecutionStatus getTaskStatus(const QString& taskId) const;
    QList<QString> registeredTaskIds() const;
    QList<TaskExecutionStatus> allTaskStatuses() const;

    int activeTaskCount() const;
    int totalTaskCount() const;

signals:
    void taskRegistered(const QString& taskId, const QString& taskName);
    void taskUnregistered(const QString& taskId);
    void taskStarted(const QString& taskId);
    void taskPaused(const QString& taskId);
    void taskResumed(const QString& taskId);
    void taskStopped(const QString& taskId);
    void taskCompleted(const QString& taskId, bool success, const QString& error);
    void taskStepStarted(const QString& taskId, int stepIndex, const QString& stepName);
    void taskStepCompleted(const QString& taskId, int stepIndex, const QString& stepName);
    void taskExceptionOccurred(const QString& taskId, const QString& error, ExceptionStrategy strategy);

private:
    void executeTaskLoop(TaskContext* context, const CompiledFlow& flow);
    bool executeStep(TaskContext* context, const CompiledFlowStep& step);
    bool handleException(TaskContext* context, const QString& error);

    QMap<QString, TaskContext*> m_tasks;
    QMap<QString, CompiledFlow> m_flows;
    QMap<QString, QThread*> m_threads;

    TriggerManager* m_triggerMgr;

    MotionStepHandler m_motionHandler;
    WaitConditionHandler m_waitHandler;
    IOHandler m_ioHandler;

    mutable QMutex m_mutex;
};

#endif
