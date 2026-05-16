#include "TaskContext.h"

TaskContext::TaskContext()
    : m_taskId(QUuid::createUuid().toString())
{
}

TaskContext::TaskContext(const QString& taskId)
    : m_taskId(taskId)
{
}

void TaskContext::setVariable(const QString& key, const QVariant& value)
{
    QMutexLocker locker(&m_varMutex);
    m_variables[key] = value;
}

QVariant TaskContext::getVariable(const QString& key, const QVariant& fallback) const
{
    QMutexLocker locker(&m_varMutex);
    if (m_variables.contains(key)) {
        return m_variables.value(key);
    }
    return fallback;
}

QVariantMap TaskContext::allVariables() const
{
    QMutexLocker locker(&m_varMutex);
    return m_variables;
}

void TaskContext::clearVariables()
{
    QMutexLocker locker(&m_varMutex);
    m_variables.clear();
}

void TaskContext::markStarted()
{
    m_startedAt = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    setState(TaskState::Running);
}

void TaskContext::markCompleted()
{
    m_completedAt = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    setState(TaskState::Completed);
}

void TaskContext::markFailed(const QString& error)
{
    m_errorMessage = error;
    m_completedAt = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    setState(TaskState::Failed);
}
