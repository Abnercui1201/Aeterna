#ifndef TASKCONTEXT_H
#define TASKCONTEXT_H

#include <QString>
#include <QVariantMap>
#include <QMutex>
#include <QUuid>
#include <atomic>
#include <chrono>

enum class TaskState {
    Idle,
    WaitingTrigger,
    Triggered,
    Running,
    Paused,
    Completed,
    Failed,
    Aborted
};

enum class TriggerType {
    Manual,
    IO,
    Timer,
    ExternalCommand,
    VisionResult,
    StationSignal
};

struct TriggerInfo {
    TriggerType type;
    QString source;
    QVariantMap parameters;
    int64_t timestamp = 0;
};

enum class ExceptionStrategy {
    Retry,
    Skip,
    EmergencyStop,
    Rework
};

struct TaskExceptionPolicy {
    ExceptionStrategy strategy = ExceptionStrategy::Retry;
    int maxRetries = 3;
    int currentRetries = 0;
    int retryDelayMs = 100;
};

class TaskContext {
public:
    TaskContext();
    explicit TaskContext(const QString& taskId);

    QString taskId() const { return m_taskId; }
    QString taskName() const { return m_taskName; }
    void setTaskName(const QString& name) { m_taskName = name; }

    TaskState state() const { return m_state.load(); }
    void setState(TaskState state) { m_state.store(state); }

    TriggerInfo triggerInfo() const { return m_triggerInfo; }
    void setTriggerInfo(const TriggerInfo& info) { m_triggerInfo = info; }

    TaskExceptionPolicy exceptionPolicy() const { return m_exceptionPolicy; }
    void setExceptionPolicy(const TaskExceptionPolicy& policy) { m_exceptionPolicy = policy; }

    void setVariable(const QString& key, const QVariant& value);
    QVariant getVariable(const QString& key, const QVariant& fallback = QVariant()) const;
    QVariantMap allVariables() const;
    void clearVariables();

    int currentStepIndex() const { return m_currentStepIdx.load(); }
    void setCurrentStepIndex(int idx) { m_currentStepIdx.store(idx); }

    int totalSteps() const { return m_totalSteps; }
    void setTotalSteps(int count) { m_totalSteps = count; }

    int64_t startedAt() const { return m_startedAt; }
    int64_t completedAt() const { return m_completedAt; }
    QString errorMessage() const { return m_errorMessage; }
    void setErrorMessage(const QString& msg) { m_errorMessage = msg; }

    void markStarted();
    void markCompleted();
    void markFailed(const QString& error);

private:
    QString m_taskId;
    QString m_taskName;
    std::atomic<TaskState> m_state{TaskState::Idle};
    
    TriggerInfo m_triggerInfo;
    TaskExceptionPolicy m_exceptionPolicy;

    mutable QMutex m_varMutex;
    QVariantMap m_variables;

    std::atomic<int> m_currentStepIdx{-1};
    int m_totalSteps = 0;

    int64_t m_startedAt = 0;
    int64_t m_completedAt = 0;
    QString m_errorMessage;
};

#endif
