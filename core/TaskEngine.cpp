#include "TaskEngine.h"
#include <QThread>
#include <QTimer>

TaskEngine::TaskEngine(QObject* parent)
    : QObject(parent)
    , m_triggerMgr(new TriggerManager(this))
{
    connect(m_triggerMgr, &TriggerManager::triggerFired,
            this, [this](const QString& taskId, const TriggerInfo& info) {
        QMutexLocker locker(&m_mutex);
        if (m_tasks.contains(taskId)) {
            TaskContext* ctx = m_tasks[taskId];
            if (ctx->state() == TaskState::WaitingTrigger || ctx->state() == TaskState::Idle) {
                ctx->setTriggerInfo(info);
                ctx->setState(TaskState::Triggered);
                startTask(taskId, info);
            }
        }
    });
}

TaskEngine::~TaskEngine()
{
    abortAllTasks();
}

bool TaskEngine::registerTask(const QString& taskId, const QString& taskName, const CompiledFlow& flow)
{
    QMutexLocker locker(&m_mutex);
    if (m_tasks.contains(taskId)) {
        return false;
    }

    TaskContext* ctx = new TaskContext(taskId);
    ctx->setTaskName(taskName);
    ctx->setState(TaskState::Idle);
    ctx->setTotalSteps(flow.steps.size());

    m_tasks[taskId] = ctx;
    m_flows[taskId] = flow;

    emit taskRegistered(taskId, taskName);
    return true;
}

bool TaskEngine::unregisterTask(const QString& taskId)
{
    QMutexLocker locker(&m_mutex);
    if (!m_tasks.contains(taskId)) {
        return false;
    }

    if (m_tasks[taskId]->state() == TaskState::Running) {
        stopTask(taskId);
    }

    delete m_tasks[taskId];
    m_tasks.remove(taskId);
    m_flows.remove(taskId);

    emit taskUnregistered(taskId);
    return true;
}

bool TaskEngine::startTask(const QString& taskId, const TriggerInfo& triggerInfo)
{
    QMutexLocker locker(&m_mutex);
    if (!m_tasks.contains(taskId)) {
        return false;
    }

    TaskContext* ctx = m_tasks[taskId];
    if (ctx->state() == TaskState::Running) {
        return false;
    }

    if (!m_flows.contains(taskId)) {
        return false;
    }

    const CompiledFlow& flow = m_flows[taskId];
    if (flow.steps.isEmpty()) {
        return false;
    }

    ctx->setTriggerInfo(triggerInfo);
    ctx->setCurrentStepIndex(-1);
    ctx->markStarted();

    QThread* thread = QThread::create([this, ctx, flow]() {
        executeTaskLoop(ctx, flow);
    });

    connect(thread, &QThread::finished, thread, &QThread::deleteLater);
    m_threads[taskId] = thread;
    thread->start();

    emit taskStarted(taskId);
    return true;
}

bool TaskEngine::pauseTask(const QString& taskId)
{
    QMutexLocker locker(&m_mutex);
    if (!m_tasks.contains(taskId)) {
        return false;
    }

    TaskContext* ctx = m_tasks[taskId];
    if (ctx->state() != TaskState::Running) {
        return false;
    }

    ctx->setState(TaskState::Paused);
    emit taskPaused(taskId);
    return true;
}

bool TaskEngine::resumeTask(const QString& taskId)
{
    QMutexLocker locker(&m_mutex);
    if (!m_tasks.contains(taskId)) {
        return false;
    }

    TaskContext* ctx = m_tasks[taskId];
    if (ctx->state() != TaskState::Paused) {
        return false;
    }

    ctx->setState(TaskState::Running);
    emit taskResumed(taskId);
    return true;
}

bool TaskEngine::stopTask(const QString& taskId)
{
    QMutexLocker locker(&m_mutex);
    if (!m_tasks.contains(taskId)) {
        return false;
    }

    TaskContext* ctx = m_tasks[taskId];
    ctx->setState(TaskState::Idle);

    if (m_threads.contains(taskId)) {
        m_threads[taskId]->quit();
        m_threads[taskId]->wait(3000);
        m_threads.remove(taskId);
    }

    emit taskStopped(taskId);
    return true;
}

bool TaskEngine::abortTask(const QString& taskId)
{
    QMutexLocker locker(&m_mutex);
    if (!m_tasks.contains(taskId)) {
        return false;
    }

    TaskContext* ctx = m_tasks[taskId];
    ctx->setState(TaskState::Aborted);

    if (m_threads.contains(taskId)) {
        m_threads[taskId]->quit();
        m_threads[taskId]->wait(3000);
        m_threads.remove(taskId);
    }

    emit taskStopped(taskId);
    return true;
}

void TaskEngine::startAllTasks()
{
    QMutexLocker locker(&m_mutex);
    for (auto it = m_tasks.begin(); it != m_tasks.end(); ++it) {
        const QString& taskId = it.key();
        if (it.value()->state() == TaskState::Idle || it.value()->state() == TaskState::WaitingTrigger) {
            locker.unlock();
            startTask(taskId);
            locker.relock();
        }
    }
}

void TaskEngine::stopAllTasks()
{
    QMutexLocker locker(&m_mutex);
    QList<QString> taskIds = m_tasks.keys();
    for (const QString& taskId : taskIds) {
        locker.unlock();
        stopTask(taskId);
        locker.relock();
    }
}

void TaskEngine::abortAllTasks()
{
    QMutexLocker locker(&m_mutex);
    QList<QString> taskIds = m_tasks.keys();
    for (const QString& taskId : taskIds) {
        locker.unlock();
        abortTask(taskId);
        locker.relock();
    }
}

TaskContext* TaskEngine::getTaskContext(const QString& taskId) const
{
    QMutexLocker locker(&m_mutex);
    return m_tasks.value(taskId, nullptr);
}

TaskExecutionStatus TaskEngine::getTaskStatus(const QString& taskId) const
{
    QMutexLocker locker(&m_mutex);
    TaskExecutionStatus status;
    if (m_tasks.contains(taskId)) {
        TaskContext* ctx = m_tasks[taskId];
        status.taskId = taskId;
        status.state = ctx->state();
        status.currentStepIndex = ctx->currentStepIndex();
        status.totalSteps = ctx->totalSteps();
        status.errorMessage = ctx->errorMessage();
        status.startedAt = ctx->startedAt();
        status.elapsedMs = 0;
        if (ctx->startedAt() > 0) {
            int64_t now = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count();
            status.elapsedMs = now - ctx->startedAt();
        }
    }
    return status;
}

QList<QString> TaskEngine::registeredTaskIds() const
{
    QMutexLocker locker(&m_mutex);
    return m_tasks.keys();
}

QList<TaskExecutionStatus> TaskEngine::allTaskStatuses() const
{
    QMutexLocker locker(&m_mutex);
    QList<TaskExecutionStatus> statuses;
    for (auto it = m_tasks.begin(); it != m_tasks.end(); ++it) {
        TaskContext* ctx = it.value();
        TaskExecutionStatus status;
        status.taskId = it.key();
        status.state = ctx->state();
        status.currentStepIndex = ctx->currentStepIndex();
        status.totalSteps = ctx->totalSteps();
        status.errorMessage = ctx->errorMessage();
        status.startedAt = ctx->startedAt();
        statuses.append(status);
    }
    return statuses;
}

int TaskEngine::activeTaskCount() const
{
    QMutexLocker locker(&m_mutex);
    int count = 0;
    for (auto it = m_tasks.begin(); it != m_tasks.end(); ++it) {
        if (it.value()->state() == TaskState::Running) {
            count++;
        }
    }
    return count;
}

int TaskEngine::totalTaskCount() const
{
    QMutexLocker locker(&m_mutex);
    return m_tasks.size();
}

void TaskEngine::executeTaskLoop(TaskContext* context, const CompiledFlow& flow)
{
    bool success = true;
    QString errorMsg;

    int totalSteps = flow.steps.size();

    for (int i = 0; i < totalSteps; i++) {
        context->setCurrentStepIndex(i);
        const CompiledFlowStep& step = flow.steps[i];

        emit taskStepStarted(context->taskId(), i, step.caption);

        bool stepOk = executeStep(context, step);

        if (!stepOk) {
            success = false;
            errorMsg = QString("Step [%1] failed: %2").arg(step.caption, step.nodeType);
            
            if (!handleException(context, errorMsg)) {
                break;
            }
        }

        emit taskStepCompleted(context->taskId(), i, step.caption);

        while (context->state() == TaskState::Paused) {
            QThread::msleep(10);
        }

        if (context->state() == TaskState::Aborted || context->state() == TaskState::Idle) {
            success = false;
            errorMsg = "Task aborted";
            break;
        }
    }

    if (success) {
        context->markCompleted();
        emit taskCompleted(context->taskId(), true, QString());
    } else {
        context->markFailed(errorMsg);
        emit taskCompleted(context->taskId(), false, errorMsg);
    }
}

bool TaskEngine::executeStep(TaskContext* context, const CompiledFlowStep& step)
{
    if (step.nodeType == "WaitCondition" || step.nodeType == "WaitInput") {
        if (m_waitHandler) {
            bool conditionMet = false;
            int elapsedMs = 0;
            const int pollInterval = 10;

            while (!conditionMet && context->state() == TaskState::Running) {
                conditionMet = m_waitHandler(step);
                if (!conditionMet) {
                    QThread::msleep(pollInterval);
                    elapsedMs += pollInterval;
                    if (step.timeoutMs > 0 && elapsedMs >= step.timeoutMs) {
                        return false;
                    }
                }
            }
            return conditionMet;
        }
        return false;
    }

    if (step.nodeType == "IOOutput" || step.nodeType == "SetOutput") {
        if (m_ioHandler) {
            m_ioHandler(step);
            return true;
        }
        return false;
    }

    if (m_motionHandler) {
        m_motionHandler(step);
        return true;
    }

    return false;
}

bool TaskEngine::handleException(TaskContext* context, const QString& error)
{
    TaskExceptionPolicy policy = context->exceptionPolicy();

    emit taskExceptionOccurred(context->taskId(), error, policy.strategy);

    switch (policy.strategy) {
    case ExceptionStrategy::Retry:
        if (policy.currentRetries < policy.maxRetries) {
            policy.currentRetries++;
            context->setExceptionPolicy(policy);
            QThread::msleep(policy.retryDelayMs);
            return true;
        }
        return false;

    case ExceptionStrategy::Skip:
        return true;

    case ExceptionStrategy::EmergencyStop:
        context->setState(TaskState::Aborted);
        return false;

    case ExceptionStrategy::Rework:
        context->setCurrentStepIndex(-1);
        policy.currentRetries++;
        context->setExceptionPolicy(policy);
        return true;

    default:
        return false;
    }
}
