#include "TaskEngineService.h"

TaskEngineService::TaskEngineService(QObject* parent)
    : QObject(parent)
    , m_engine(new TaskEngine(this))
{
    setupHandlers();
}

bool TaskEngineService::createTask(const QString& taskId, const QString& taskName, const CompiledFlow& flow)
{
    QMutexLocker locker(&m_mutex);
    bool result = m_engine->registerTask(taskId, taskName, flow);
    if (result) {
        emit taskCreated(taskId, taskName);
    }
    return result;
}

bool TaskEngineService::deleteTask(const QString& taskId)
{
    QMutexLocker locker(&m_mutex);
    bool result = m_engine->unregisterTask(taskId);
    if (result) {
        emit taskDeleted(taskId);
    }
    return result;
}

bool TaskEngineService::startTask(const QString& taskId, const QString& triggerType)
{
    QMutexLocker locker(&m_mutex);
    TriggerInfo info;
    if (triggerType == "Manual") {
        info.type = TriggerType::Manual;
        info.source = "Manual";
    } else if (triggerType == "Timer") {
        info.type = TriggerType::Timer;
        info.source = "Timer";
    } else if (triggerType == "IO") {
        info.type = TriggerType::IO;
        info.source = "IO";
    }
    info.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    return m_engine->startTask(taskId, info);
}

bool TaskEngineService::pauseTask(const QString& taskId)
{
    return m_engine->pauseTask(taskId);
}

bool TaskEngineService::resumeTask(const QString& taskId)
{
    return m_engine->resumeTask(taskId);
}

bool TaskEngineService::stopTask(const QString& taskId)
{
    return m_engine->stopTask(taskId);
}

bool TaskEngineService::setTaskExceptionPolicy(const QString& taskId, ExceptionStrategy strategy, int maxRetries)
{
    QMutexLocker locker(&m_mutex);
    TaskContext* ctx = m_engine->getTaskContext(taskId);
    if (!ctx) return false;

    TaskExceptionPolicy policy;
    policy.strategy = strategy;
    policy.maxRetries = maxRetries;
    policy.currentRetries = 0;
    policy.retryDelayMs = 100;

    ctx->setExceptionPolicy(policy);
    return true;
}

bool TaskEngineService::configureTaskTrigger(const QString& taskId, const QString& ruleId,
                                              TriggerType type, const QVariantMap& conditions)
{
    TriggerRule rule;
    rule.ruleId = ruleId;
    rule.taskId = taskId;
    rule.type = type;
    rule.conditions = conditions;
    rule.enabled = true;

    m_engine->triggerManager()->addTriggerRule(rule);
    return true;
}

TaskExecutionStatus TaskEngineService::getTaskStatus(const QString& taskId) const
{
    return m_engine->getTaskStatus(taskId);
}

QList<TaskExecutionStatus> TaskEngineService::getAllTaskStatuses() const
{
    return m_engine->allTaskStatuses();
}

int TaskEngineService::activeTaskCount() const
{
    return m_engine->activeTaskCount();
}

int TaskEngineService::totalTaskCount() const
{
    return m_engine->totalTaskCount();
}

void TaskEngineService::setupHandlers()
{
    connect(m_engine, &TaskEngine::taskStarted, this, [this](const QString& taskId) {
        emit taskStateChanged(taskId, TaskState::Idle, TaskState::Running);
    });

    connect(m_engine, &TaskEngine::taskPaused, this, [this](const QString& taskId) {
        emit taskStateChanged(taskId, TaskState::Running, TaskState::Paused);
    });

    connect(m_engine, &TaskEngine::taskResumed, this, [this](const QString& taskId) {
        emit taskStateChanged(taskId, TaskState::Paused, TaskState::Running);
    });

    connect(m_engine, &TaskEngine::taskStopped, this, [this](const QString& taskId) {
        emit taskStateChanged(taskId, TaskState::Running, TaskState::Idle);
    });

    connect(m_engine, &TaskEngine::taskCompleted, this, [this](const QString& taskId, bool success, const QString& error) {
        emit taskCompleted(taskId, success, error);
        emit taskStateChanged(taskId, TaskState::Running, success ? TaskState::Completed : TaskState::Failed);
    });

    connect(m_engine, &TaskEngine::taskStepStarted, this, [this](const QString& taskId, int stepIndex, const QString&) {
        TaskContext* ctx = m_engine->getTaskContext(taskId);
        if (ctx) {
            emit taskStepChanged(taskId, stepIndex, ctx->totalSteps());
        }
    });

    connect(m_engine, &TaskEngine::taskExceptionOccurred, this, [this](const QString& taskId, const QString& error, ExceptionStrategy strategy) {
        emit taskExceptionOccurred(taskId, error, strategy);
    });
}
