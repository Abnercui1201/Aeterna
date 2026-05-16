#ifndef LOGHANDLER_H
#define LOGHANDLER_H

#include <QObject>
#include <QString>
#include <QMutex>
#include <QQueue>
#include <QThread>
#include <QWaitCondition>
#include "logthread.h"

// LogLevel and LogMessage are now defined in logthread.h
// No need to redefine them here

// 日志处理类 (单例模式)
class LogHandler : public QObject {
    Q_OBJECT

public:
    // 获取单例实例的静态方法
    static LogHandler* getInstance(QObject *parent = nullptr);
    ~LogHandler();

    // 添加不同级别的日志
    void debug(const QString &message);
    void info(const QString &message);
    void warning(const QString &message);
    void error(const QString &message);
    void critical(const QString &message);

    // 启动日志线程
    void start();
    // 停止日志线程
    void stop();
    
    // Get the LogThread instance
    LogThread* getLogThread() { return logThread; }

public slots:
    // Direct method to process log messages
    void processLogMessage(LogLevel level, const QString &message, const QString &timestamp);

signals:
    // 转发日志消息到UI的信号
    void logMessage(LogLevel level, const QString &message, const QString &timestamp);

private:
    // 私有构造函数，防止直接创建实例
    explicit LogHandler(QObject *parent = nullptr);
    
    // 禁用拷贝构造函数和赋值操作符
    LogHandler(const LogHandler&) = delete;
    LogHandler& operator=(const LogHandler&) = delete;
    
    // 单例实例和互斥锁
    static LogHandler* instance;
    static QMutex instanceMutex;
    
    LogThread *logThread;
};

#endif // LOGHANDLER_H
