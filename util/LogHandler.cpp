#include "loghandler.h"
#include<QDateTime>
#include <QDebug>
#include <QMutex>
#include <QMutexLocker>

// 初始化静态成员变量
LogHandler* LogHandler::instance = nullptr;
QMutex LogHandler::instanceMutex;

// 获取单例实例的静态方法
LogHandler* LogHandler::getInstance(QObject *parent) {
    QMutexLocker locker(&instanceMutex);
    if (instance == nullptr) {
        instance = new LogHandler(parent);
        // 如果parent不为空，当parent被销毁时instance也会被自动销毁
        if (parent) {
            QObject::connect(parent, &QObject::destroyed, [=]() {
                QMutexLocker locker(&instanceMutex);
                if (instance) {
                    instance->stop(); // 确保停止日志线程
                    delete instance;  // 正确释放内存
                    instance = nullptr;
                }
            });
        }
    }
    return instance;
}

// 私有构造函数
LogHandler::LogHandler(QObject *parent) : QObject(parent) {
    logThread = new LogThread(this);

    // 使用Qt::QueuedConnection显式指定线程间的连接方式
    // 这确保信号在接收者所在线程的事件循环中处理
    connect(logThread, &LogThread::newLogMessage, 
            this, &LogHandler::logMessage, 
            Qt::QueuedConnection);
    
    qDebug() << "LogHandler singleton instance created, signals connected with Qt::QueuedConnection";
}

LogHandler::~LogHandler() {
    stop();
    qDebug() << "LogHandler singleton instance destroyed";
}

void LogHandler::processLogMessage(LogLevel level, const QString &message, const QString &timestamp) {
    qDebug() << "LogHandler::processLogMessage called directly: " << message;
    emit logMessage(level, message, timestamp);
}

void LogHandler::debug(const QString &message) {
    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
    if (logThread) {
        logThread->addLogMessage(LogLevel::DEBUG, message);
    } else {
        // 日志线程不存在时直接输出到控制台
        qDebug() << timestamp << "[DEBUG]" << message;
    }
}

void LogHandler::info(const QString &message) {
    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
    qDebug() << "LogHandler::info called with message:" << message;
    if (logThread) {
        qDebug() << "LogThread exists, adding message to queue";
        logThread->addLogMessage(LogLevel::INFO, message);
    } else {
        qDebug() << "LogThread is null, outputting directly to console";
        qDebug() << timestamp << "[INFO]" << message;
    }
}

void LogHandler::warning(const QString &message) {
    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
    if (logThread) {
        logThread->addLogMessage(LogLevel::WARNING, message);
    } else {
        qWarning() << timestamp << "[WARNING]" << message;
    }
}

void LogHandler::error(const QString &message) {
    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
    if (logThread) {
        logThread->addLogMessage(LogLevel::ERROR_LEVEL, message);
    } else {
        qCritical() << timestamp << "[ERROR]" << message;
    }
}

void LogHandler::critical(const QString &message) {
    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
    if (logThread) {
        logThread->addLogMessage(LogLevel::CRITICAL, message);
    } else {
        qCritical() << timestamp << "[CRITICAL]" << message;
    }
}

void LogHandler::start() {
    logThread->start();
}

void LogHandler::stop() {
    if (logThread && logThread->isRunning()) {
        logThread->stop();
        logThread->wait();
    }
}
