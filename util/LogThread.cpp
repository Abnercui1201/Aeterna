#include "logthread.h"
#include <QDateTime>
#include <QDebug>
#include <QDir>

// Implement the constructor
LogThread::LogThread(QObject *parent) : QThread(parent), stopped(false), batchSize(0) {
    qDebug() << "LogThread created";
    
    // Register LogLevel enum with Qt meta type system
    qRegisterMetaType<LogLevel>("LogLevel");
    qDebug() << "LogLevel enum registered with Qt meta type system";
    
    // 设置日志目录
    logDir = QDir::currentPath() + "/logs";
    QDir dir(logDir);
    if (!dir.exists()) {
        dir.mkpath(".");
    }
    
    // 初始化批量写入缓冲区
    for (int i = 0; i < 5; ++i) {
        fileWriteBatch[i].clear();
    }
    
    initializeLogFiles();
}

// Implement the destructor
LogThread::~LogThread() {
    stop();
    wait();
    closeLogFiles();
}

void LogThread::initializeLogFiles() {
    QMutexLocker locker(&fileMutex);

    // 为每个日志级别创建文件
    for (int i = static_cast<int>(LogLevel::DEBUG); i <= static_cast<int>(LogLevel::CRITICAL); ++i) {
        LogLevel level = static_cast<LogLevel>(i);
        QString filePath = getLogFilePath(level);
        QFile* file = new QFile(filePath);

        if (file->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
            logFiles[level] = file;
            qDebug() << "Log file opened:" << filePath;
        } else {
            qWarning() << "Failed to open log file:" << filePath;
            delete file;
        }
    }
}

QString LogThread::getLogFilePath(LogLevel level) {
    QString fileName;
    switch (level) {
        case LogLevel::DEBUG:
            fileName = "debug.log";
            break;
        case LogLevel::INFO:
            fileName = "info.log";
            break;
        case LogLevel::WARNING:
            fileName = "warning.log";
            break;
        case LogLevel::ERROR_LEVEL:
            fileName = "error.log";
            break;
        case LogLevel::CRITICAL:
            fileName = "critical.log";
            break;
    }
    return logDir + "/" + fileName;
}

void LogThread::writeToLogFile(LogLevel level, const QString &message, const QString &timestamp) {
    QMutexLocker locker(&fileMutex);

    if (logFiles.contains(level)) {
        QFile* file = logFiles[level];
        if (file && file->isOpen()) {
            QString logEntry = QString("[%1] %2\n").arg(timestamp).arg(message);
            file->write(logEntry.toUtf8());
            file->flush();
        }
    }
}

void LogThread::closeLogFiles() {
    QMutexLocker locker(&fileMutex);

    for (auto it = logFiles.begin(); it != logFiles.end(); ++it) {
        if (it.value()) {
            it.value()->close();
            delete it.value();
        }
    }
    logFiles.clear();
}

// Override start to add debugging
void LogThread::start(Priority priority) {
    qDebug() << "LogThread::start called with priority:" << priority;
    QThread::start(priority);
    qDebug() << "QThread::start called, thread should be running now";
}

void LogThread::addLogMessage(LogLevel level, const QString &message) {
    // 获取当前时间
    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
    qDebug() << "LogThread::addLogMessage called with level:" << static_cast<int>(level) << "message:" << message;

    // 创建日志消息结构体
    LogMessage logMessage;
    logMessage.level = level;
    logMessage.message = message;
    logMessage.timestamp = timestamp;

    // 添加到队列，但限制队列大小防止内存泄漏
    QMutexLocker locker(&mutex);
    
    // 如果队列过大，丢弃最旧的消息（保持最近的消息）
    const int MAX_QUEUE_SIZE = 5000; // 降低到5000，减少内存占用
    if (messageQueue.size() >= MAX_QUEUE_SIZE) {
        messageQueue.dequeue(); // 移除最旧的消息
    }
    
    messageQueue.enqueue(logMessage);
    qDebug() << "Message added to queue, queue size:" << messageQueue.size();

    // 唤醒等待的线程
    condition.wakeOne();
    qDebug() << "Thread woken up";
}

void LogThread::stop() {
    QMutexLocker locker(&mutex);
    stopped = true;
    condition.wakeOne();
}

void LogThread::run() {
    qDebug() << "LogThread started running";
    flushTimer.start();
    
    forever {
        QMutexLocker locker(&mutex);

        // 等待队列有数据
        while (!stopped && messageQueue.isEmpty()) {
            condition.wait(&mutex, 100);
        }

        // 批量取出日志
        while (!messageQueue.isEmpty() && batchSize < BATCH_SIZE) {
            LogMessage msg = messageQueue.dequeue();
            locker.unlock();
            
            // 添加到对应级别的批次
            int levelIndex = static_cast<int>(msg.level);
            if (levelIndex >= 0 && levelIndex < 5) {
                fileWriteBatch[levelIndex].append(
                    QString("[%1] %2\n").arg(msg.timestamp).arg(msg.message)
                );
            }
            batchSize++;
            
            // 发送信号到UI线程
            emit newLogMessage(msg.level, msg.message, msg.timestamp);
            
            locker.relock();
        }
        
        locker.unlock();
        
        // 批量写入文件（达到批次大小或定时flush）
        if (batchSize >= BATCH_SIZE || 
            (batchSize > 0 && flushTimer.elapsed() >= FLUSH_INTERVAL_MS)) {
            flushBatchToFiles();
            batchSize = 0;
            flushTimer.restart();
        }

        if (stopped && messageQueue.isEmpty()) {
            break;
        }
    }
    
    // 最后flush剩余数据
    flushBatchToFiles();
    qDebug() << "LogThread finished running";
}

void LogThread::flushBatchToFiles() {
    QMutexLocker fileLocker(&fileMutex);
    
    // 批量写入各个级别的日志
    for (int i = 0; i < 5; ++i) {
        if (!fileWriteBatch[i].isEmpty()) {
            LogLevel level = static_cast<LogLevel>(i);
            if (logFiles.contains(level)) {
                QFile* file = logFiles[level];
                if (file && file->isOpen()) {
                    // 批量写入（合并所有行）
                    QString batchContent = fileWriteBatch[i].join("");
                    file->write(batchContent.toUtf8());
                    fileWriteBatch[i].clear();
                }
            }
        }
    }
    
    // 所有文件写入完成后，统一flush一次
    for (auto it = logFiles.begin(); it != logFiles.end(); ++it) {
        if (it.value() && it.value()->isOpen()) {
            it.value()->flush();
        }
    }
}
