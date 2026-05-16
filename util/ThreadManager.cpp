#include "ThreadManager.h"
#include <thread>
#include <chrono>

ThreadManager::ThreadManager(QObject* parent)
    : QObject(parent)
    , m_running(false)
    , m_idleThreads(0)
    , m_nextTaskId(0)
    , m_threadCount(0)
    , m_initialized(false)
{
}

ThreadManager::~ThreadManager()
{
    shutdown();
}

bool ThreadManager::init(int threadCount)
{
    if (m_initialized) return true;
    
    m_running = true;
    if (threadCount <= 0) {
        threadCount = std::thread::hardware_concurrency();
        if (threadCount <= 0) threadCount = 4;
    }
    
    m_threadCount = threadCount;
    addWorkers(m_threadCount);
    
    m_initialized = true;
    return true;
}

void ThreadManager::shutdown()
{
    m_running = false;
    m_queueCondition.wakeAll();
    
    for (auto& worker : m_workers) {
        if (worker && worker->isRunning()) {
            worker->quit();
            worker->wait(1000);
        }
    }
    m_workers.clear();
    m_initialized = false;
}

int ThreadManager::submitTask(std::function<void()> task)
{
    QMutexLocker locker(&m_queueMutex);
    int taskId = ++m_nextTaskId;
    m_taskQueue.enqueue(Task(taskId, std::move(task)));
    m_queueCondition.wakeOne();
    return taskId;
}

void ThreadManager::addWorkers(int count)
{
    for (int i = 0; i < count; ++i) {
        auto thread = std::make_unique<QThread>(this);
        thread->start();
        m_workers.push_back(std::move(thread));
    }
}

int ThreadManager::getQueueSize() const
{
    QMutexLocker locker(&m_queueMutex);
    return m_taskQueue.size();
}

void ThreadManager::resizeThreadPool(int newSize)
{
    if (newSize > m_threadCount) {
        addWorkers(newSize - m_threadCount);
    }
    m_threadCount = newSize;
}
