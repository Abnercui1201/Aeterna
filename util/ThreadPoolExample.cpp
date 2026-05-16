/**
 * @file ThreadPoolExample.cpp
 * @brief ThreadPool直接使用示例
 * 
 * 展示如何在项目中使用ThreadPool进行多线程编程
 */

#include "threadpool.h"
#include <QDebug>
#include <QThread>
#include <QApplication>

// 示例1: 基本使用
void basicThreadPoolExample()
{
    qDebug() << "=== ThreadPool基本使用示例 ===";
    
    // 创建线程池（4个线程）
    ThreadPool pool(4);
    
    // 提交有返回值的任务
    auto future1 = pool.enqueue([](int a, int b) -> int {
        qDebug() << "计算任务在线程中执行:" << QThread::currentThreadId();
        QThread::msleep(1000); // 模拟耗时操作
        return a + b;
    }, 10, 20);
    
    // 提交无返回值的任务
    pool.enqueue([](const QString& message) {
        qDebug() << "无返回值任务:" << message << "线程ID:" << QThread::currentThreadId();
        QThread::msleep(500);
    }, QString("Hello ThreadPool"));
    
    // 获取结果
    try {
        int result = future1.get();
        qDebug() << "计算结果:" << result;
    } catch (const std::exception& e) {
        qWarning() << "任务执行失败:" << e.what();
    }
    
    // 获取线程池状态
    qDebug() << "线程池大小:" << pool.size();
    qDebug() << "队列大小:" << pool.queueSize();
}

// 示例2: 在类中使用ThreadPool
class DataProcessor
{
public:
    DataProcessor() : m_pool(2) // 2个线程
    {
        qDebug() << "DataProcessor创建，线程池大小:" << m_pool.size();
    }
    
    // 处理数据
    void processData(const QList<int>& data)
    {
        qDebug() << "开始处理数据，数量:" << data.size();
        
        // 为每个数据项提交处理任务
        for (int i = 0; i < data.size(); ++i) {
            m_pool.enqueue([this, i, data](int value) {
                qDebug() << "处理数据项" << i << "值:" << value << "线程ID:" << QThread::currentThreadId();
                
                // 模拟数据处理
                QThread::msleep(200);
                
                // 处理结果
                int result = value * 2;
                qDebug() << "数据项" << i << "处理完成，结果:" << result;
            }, data[i]);
        }
        
        qDebug() << "所有任务已提交，当前队列大小:" << m_pool.queueSize();
    }
    
    // 批量处理数据
    std::future<QList<int>> processDataBatch(const QList<int>& data)
    {
        return m_pool.enqueue([data]() -> QList<int> {
            qDebug() << "批量处理开始，数据量:" << data.size();
            QList<int> results;
            
            for (int value : data) {
                QThread::msleep(100); // 模拟处理时间
                results.append(value * 3);
            }
            
            qDebug() << "批量处理完成";
            return results;
        });
    }
    
private:
    ThreadPool m_pool;
};

// 示例3: 在LogHandler中使用ThreadPool
class LogHandlerWithThreadPool
{
public:
    LogHandlerWithThreadPool() : m_pool(2)
    {
        qDebug() << "LogHandlerWithThreadPool创建";
    }
    
    void logMessage(const QString& message)
    {
        // 将日志处理任务提交到线程池
        m_pool.enqueue([message]() {
            // 模拟日志处理（写入文件、格式化等）
            QThread::msleep(50);
            qDebug() << "[LOG]" << QDateTime::currentDateTime().toString("hh:mm:ss.zzz") << message;
        });
    }
    
    void logError(const QString& error)
    {
        m_pool.enqueue([error]() {
            QThread::msleep(30);
            qWarning() << "[ERROR]" << QDateTime::currentDateTime().toString("hh:mm:ss.zzz") << error;
        });
    }
    
private:
    ThreadPool m_pool;
};

// 示例4: 数据库操作使用ThreadPool
class DatabaseManager
{
public:
    DatabaseManager() : m_pool(3) // 3个线程处理数据库操作
    {
        qDebug() << "DatabaseManager创建";
    }
    
    // 异步查询
    std::future<QStringList> queryAsync(const QString& sql)
    {
        return m_pool.enqueue([sql]() -> QStringList {
            qDebug() << "执行查询:" << sql << "线程ID:" << QThread::currentThreadId();
            
            // 模拟数据库查询
            QThread::msleep(500);
            
            QStringList results;
            results << "结果1" << "结果2" << "结果3";
            return results;
        });
    }
    
    // 异步插入
    void insertAsync(const QString& table, const QVariantMap& data)
    {
        m_pool.enqueue([table, data]() {
            qDebug() << "插入数据到表:" << table << "线程ID:" << QThread::currentThreadId();
            
            // 模拟数据库插入
            QThread::msleep(300);
            
            qDebug() << "数据插入完成";
        });
    }
    
private:
    ThreadPool m_pool;
};

// 主函数示例
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    
    qDebug() << "开始ThreadPool直接使用示例";
    
    // 基本使用示例
    basicThreadPoolExample();
    
    // 数据处理示例
    DataProcessor processor;
    QList<int> testData = {1, 2, 3, 4, 5};
    processor.processData(testData);
    
    // 批量处理示例
    auto future = processor.processDataBatch(testData);
    try {
        QList<int> results = future.get();
        qDebug() << "批量处理结果:" << results;
    } catch (const std::exception& e) {
        qWarning() << "批量处理失败:" << e.what();
    }
    
    // 日志处理示例
    LogHandlerWithThreadPool logHandler;
    logHandler.logMessage("这是一条测试日志");
    logHandler.logError("这是一条错误日志");
    logHandler.logMessage("这是另一条日志");
    
    // 数据库操作示例
    DatabaseManager dbManager;
    auto queryFuture = dbManager.queryAsync("SELECT * FROM users");
    dbManager.insertAsync("logs", {{"message", "test"}, {"level", "info"}});
    
    try {
        QStringList queryResults = queryFuture.get();
        qDebug() << "查询结果:" << queryResults;
    } catch (const std::exception& e) {
        qWarning() << "查询失败:" << e.what();
    }
    
    // 等待所有任务完成
    QThread::msleep(2000);
    
    qDebug() << "示例完成";
    return 0;
}

