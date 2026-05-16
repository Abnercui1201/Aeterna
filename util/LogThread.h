#ifndef LOGTHREAD_H
#define LOGTHREAD_H

#include <QObject>
#include <QString>
#include <QMutex>
#include <QQueue>
#include <QThread>
#include <QWaitCondition>
#include <QFile>
#include <QDir>
#include <QMap>
#include <QElapsedTimer>
#include <QStringList>

// Define LogLevel enum directly with named scope to avoid conflicts
enum class LogLevel
{
     DEBUG,
     INFO,
     WARNING,
     ERROR_LEVEL,  // Renamed from ERROR to avoid Windows.h macro conflict
     CRITICAL
};

// Register LogLevel enum with Qt meta type system
Q_DECLARE_METATYPE(LogLevel)

// Define LogMessage struct directly
struct LogMessage
{
     LogLevel level;
     QString message;
     QString timestamp;
};

// 日志处理线程类
class LogThread : public QThread {
    Q_OBJECT

public:
    LogThread(QObject *parent = nullptr);
    ~LogThread();

    void addLogMessage(LogLevel level, const QString &message);
    void stop();

    // Override start method
    void start(Priority priority = InheritPriority);

protected:
    void run() override;

signals:
    // 发送日志消息到UI的信号
    void newLogMessage(LogLevel level, const QString &message, const QString &timestamp);

private:
    // 初始化日志文件
    void initializeLogFiles();
    // 获取日志文件路径
    QString getLogFilePath(LogLevel level);
    // 写入日志到文件
    void writeToLogFile(LogLevel level, const QString &message, const QString &timestamp);
    // 关闭所有日志文件
    void closeLogFiles();
    // 批量写入文件（新增）
    void flushBatchToFiles();

    QMutex mutex;
    QWaitCondition condition;
    QQueue<LogMessage> messageQueue;
    bool stopped;

    // 日志文件相关
    QMap<LogLevel, QFile*> logFiles;
    QString logDir;
    QMutex fileMutex;
    
    // 批量写入相关（新增）
    QStringList fileWriteBatch[5];  // 5个级别的批次
    int batchSize;
    static const int BATCH_SIZE = 100;
    static const int FLUSH_INTERVAL_MS = 1000;
    QElapsedTimer flushTimer;
};

#endif // LOGTHREAD_H
