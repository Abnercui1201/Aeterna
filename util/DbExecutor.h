#ifndef DBEXECUTOR_H
#define DBEXECUTOR_H

#include "threadpool.h"
#include <future>

class DbExecutor {
public:
    explicit DbExecutor(size_t threads = 1) : pool(threads) {}

    template<class F, class... Args>
    auto submit(F&& f, Args&&... args)
        -> std::future<typename std::result_of<F(Args...)>::type>
    {
        return pool.enqueue(std::forward<F>(f), std::forward<Args>(args)...);
    }

private:
    ThreadPool pool;
};

#endif // DBEXECUTOR_H


