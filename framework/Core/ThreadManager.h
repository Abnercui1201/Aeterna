#pragma once

#include <QObject>
#include <QThread>
#include <QMutex>
#include <QWaitCondition>
#include <QQueue>
#include <QSemaphore>
#include <memory>
#include <atomic>
#include <functional>
#include <future>

/**
 * @brief 线程管理器
 * 
 * 提供线程池管理和任务调度功能
 * 支持异步任务执行和结果获取
 */
class ThreadManager : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief 构造函数
     * @param parent 父对象
     */
    explicit ThreadManager(QObject* parent = nullptr);
    
    /**
     * @brief 析构函数
     */
    ~ThreadManager();
    
    /**
     * @brief 初始化线程管理器
     * @param threadCount 线程池大小，默认为CPU核心数
     * @return 是否成功初始化
     */
    bool init(int threadCount = 0);
    
    /**
     * @brief 关闭线程管理器
     */
    void shutdown();
    
    /**
     * @brief 提交任务到线程池
     * @param task 要执行的任务
     * @return 任务ID，用于跟踪任务状态
     */
    int submitTask(std::function<void()> task);
    
    /**
     * @brief 提交带返回值的任务
     * @param task 要执行的任务
     * @return std::future对象，用于获取任务结果
     */
    template<typename F, typename... Args>
    auto submitTaskWithResult(F&& f, Args&&... args) 
        -> std::future<typename std::result_of<F(Args...)>::type>;
    
    /**
     * @brief 获取当前线程池大小
     * @return 线程池大小
     */
    int getThreadCount() const { return m_threadCount; }
    
    /**
     * @brief 获取当前队列中的任务数
     * @return 队列中的任务数
     */
    int getQueueSize() const;
    
    /**
     * @brief 获取空闲线程数
     * @return 空闲线程数
     */
    int getIdleThreadCount() const { return m_idleThreads.load(); }
    
    /**
     * @brief 调整线程池大小
     * @param newSize 新的线程池大小
     */
    void resizeThreadPool(int newSize);

signals:
    /**
     * @brief 任务完成信号
     * @param taskId 任务ID
     */
    void taskCompleted(int taskId);
    
    /**
     * @brief 任务执行错误信号
     * @param taskId 任务ID
     * @param error 错误信息
     */
    void taskError(int taskId, const QString& error);

private:
    /**
     * @brief 工作线程函数
     */
    void workerThread();
    
    /**
     * @brief 添加工作线程
     * @param count 要添加的线程数
     */
    void addWorkers(int count);
    
    /**
     * @brief 移除工作线程
     * @param count 要移除的线程数
     */
    void removeWorkers(int count);

private:
    // 任务结构体
    struct Task {
        int id;
        std::function<void()> function;
        std::chrono::steady_clock::time_point submitTime;
        
        Task(int taskId, std::function<void()> func)
            : id(taskId), function(std::move(func))
            , submitTime(std::chrono::steady_clock::now()) {}
    };
    
    std::vector<std::unique_ptr<QThread>> m_workers;  ///< 工作线程
    QQueue<Task> m_taskQueue;                         ///< 任务队列
    mutable QMutex m_queueMutex;                      ///< 队列互斥锁
    QWaitCondition m_queueCondition;                  ///< 队列条件变量
    QSemaphore m_queueSemaphore;                      ///< 队列信号量
    
    std::atomic<bool> m_running;                      ///< 运行标志
    std::atomic<int> m_idleThreads;                   ///< 空闲线程数
    std::atomic<int> m_nextTaskId;                    ///< 下一个任务ID
    
    int m_threadCount;                                ///< 线程池大小
    bool m_initialized;                               ///< 是否已初始化
};
