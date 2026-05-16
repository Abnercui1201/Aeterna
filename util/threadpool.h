#ifndef THREADPOOL_H
#define THREADPOOL_H

#include <vector>
#include <queue>
#include <memory>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <future>
#include <functional>
#include <stdexcept>
#include <atomic>

class ThreadPool {
public:
    // 构造函数，创建指定数量的工作线程
    ThreadPool(size_t numThreads);
    
    // 提交任务到线程池，返回future对象用于获取结果
    // 可接受任意可调用对象和任意参数
    template<class F, class... Args>
    auto enqueue(F&& f, Args&&... args) 
        -> std::future<typename std::result_of<F(Args...)>::type>;
    
    // 调整线程池大小
    void resize(size_t numThreads);
    
    // 获取当前线程池大小
    size_t size() const;
    
    // 获取当前队列中等待的任务数
    size_t queueSize() const;
    
    // 析构函数，关闭所有线程
    ~ThreadPool();
    
private:
    // 工作线程函数
    void workerThread();
    
    // 添加指定数量的工作线程
    void addWorkers(size_t numThreads);
    
    // 需要跟踪的工作线程向量
    std::vector<std::thread> workers;
    
    // 任务队列
    std::queue<std::function<void()>> tasks;
    
    // 同步相关
    mutable std::mutex queueMutex;
    std::condition_variable condition;
    std::atomic<bool> stop;
    std::atomic<size_t> idleThreads;
};

// 线程池构造函数
inline ThreadPool::ThreadPool(size_t numThreads)
    : stop(false), idleThreads(0)
{
    addWorkers(numThreads);
}

// 添加工作线程
inline void ThreadPool::addWorkers(size_t numThreads) {
    for(size_t i = 0; i < numThreads; ++i) {
        workers.emplace_back([this] { 
            this->workerThread(); 
        });
    }
}

// 工作线程函数
inline void ThreadPool::workerThread() {
    while(true) {
        std::function<void()> task;
        
        {
            std::unique_lock<std::mutex> lock(this->queueMutex);
            this->idleThreads++;
            
            // 等待条件：要么有新任务，要么线程池已停止
            this->condition.wait(lock, [this] { 
                return this->stop || !this->tasks.empty(); 
            });
            
            // 如果线程池已停止且没有任务，则退出
            if(this->stop && this->tasks.empty()) {
                this->idleThreads--;
                return;
            }
            
            // 获取队首任务
            task = std::move(this->tasks.front());
            this->tasks.pop();
            this->idleThreads--;
        }
        
        // 执行任务
        task();
    }
}

// 提交任务到线程池
template<class F, class... Args>
auto ThreadPool::enqueue(F&& f, Args&&... args) 
    -> std::future<typename std::result_of<F(Args...)>::type> {
    
    // 获取函数返回类型
    using return_type = typename std::result_of<F(Args...)>::type;
    
    // 创建任务包
    auto task = std::make_shared<std::packaged_task<return_type()>>(
        std::bind(std::forward<F>(f), std::forward<Args>(args)...)
    );
    
    // 获取future对象用于返回结果
    std::future<return_type> res = task->get_future();
    
    {
        std::unique_lock<std::mutex> lock(queueMutex);
        
        // 禁止向已停止的线程池提交任务
        if(stop) {
            throw std::runtime_error("线程池已停止，无法提交任务");
        }
        
        // 将任务添加到队列
        tasks.emplace([task](){ (*task)(); });
    }
    
    // 通知一个等待中的线程
    condition.notify_one();
    
    return res;
}

// 调整线程池大小
inline void ThreadPool::resize(size_t numThreads) {
    if(stop) {
        throw std::runtime_error("线程池已停止，无法调整大小");
    }
    
    size_t oldSize = workers.size();
    
    if(numThreads > oldSize) {
        // 增加线程
        addWorkers(numThreads - oldSize);
    } else if(numThreads < oldSize) {
        // 减少线程（通过设置stop标志位让部分线程退出）
        auto terminatedWorkers = std::make_shared<std::vector<std::thread>>();
        
        {
            std::unique_lock<std::mutex> lock(queueMutex);
            
            for(size_t i = 0; i < oldSize - numThreads; ++i) {
                // 添加特殊的终止任务
                tasks.emplace([this, terminatedWorkers](){
                    std::unique_lock<std::mutex> lock(this->queueMutex);
                    // 只对当前线程设置停止标志
                    for(size_t j = 0; j < this->workers.size(); ++j) {
                        if(this->workers[j].get_id() == std::this_thread::get_id()) {
                            // 将该线程从workers中移除，但实际上线程还在运行直到完成当前任务
                            terminatedWorkers->push_back(std::move(this->workers[j]));
                            this->workers.erase(this->workers.begin() + j);
                            return;
                        }
                    }
                });
            }
        }
        
        // 通知所有线程检查队列
        condition.notify_all();
        
        // 等待被终止的线程完成
        for(auto& thread : *terminatedWorkers) {
            if(thread.joinable()) {
                thread.join();
            }
        }
    }
}

// 获取当前线程池大小
inline size_t ThreadPool::size() const {
    std::unique_lock<std::mutex> lock(queueMutex);
    return workers.size();
}

// 获取当前队列中等待的任务数
inline size_t ThreadPool::queueSize() const {
    std::unique_lock<std::mutex> lock(queueMutex);
    return tasks.size();
}

// 析构函数，关闭所有线程
inline ThreadPool::~ThreadPool() {
    {
        std::unique_lock<std::mutex> lock(queueMutex);
        stop = true;
    }
    
    // 唤醒所有等待中的线程
    condition.notify_all();
    
    // 等待所有线程完成
    for(auto& worker : workers) {
        if(worker.joinable()) {
            worker.join();
        }
    }
}

#endif // THREADPOOL_H 