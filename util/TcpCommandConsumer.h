#pragma once

#include <QObject>
#include <QMutex>
#include <QSemaphore>
#include <QQueue>
#include <QByteArray>
#include <QThread>
#include <atomic>
#include <future>
#include "util/LogHandler.h"
#include "util/threadpool.h"

// 简单命令消费者：将按行分帧后的帧（以'\n'结尾，内部字段以"_,"分隔）入队，
// 独立线程消费并调用现有的解析/入库流程（后续接到具体Service）。
class TcpCommandConsumer : public QObject {
    Q_OBJECT
public:
    explicit TcpCommandConsumer(QObject *parent = nullptr)
        : QObject(parent), running_(false), threadPool_(1) {}

    void start() {
        if (running_) return;
        running_ = true;
        worker_ = threadPool_.enqueue([this]() { this->loop(); });
    }

    void stop() {
        running_ = false;
        sem_.release(10);
        if (worker_.valid()) worker_.wait_for(std::chrono::seconds(1));
    }

    void enqueue(const QByteArray &frame) {
        QMutexLocker locker(&mtx_);
        queue_.enqueue(frame);
        sem_.release();
    }

signals:
    void parsedLogInfo(const QString &text);
    void parsedLogError(const QString &text);
    void parsedLogWarn(const QString &text);
    void parsedLogDebug(const QString &text);
    void parsedInsertField(const QString &table, const QString &field);
    void parsedUpdateFieldProps(const QString &table, const QString &snName, const QString &snValue, const QString &col, const QString &val);
    void parsedInsertTable(const QString &table, const QString &val);
    void parsedAlarm(const QString &type, const QString &location, const QString &value, const QString &level);

private:
    void loop() {
        while (running_) {
            if (!sem_.tryAcquire(1, 100)) continue;
            QByteArray frame;
            {
                QMutexLocker locker(&mtx_);
                if (queue_.isEmpty()) continue;
                frame = queue_.dequeue();
            }
            parseAndDispatch(QString::fromUtf8(frame));
        }
    }

    void parseAndDispatch(const QString &line) {
        LogHandler::getInstance()->debug(QString("Received TCP message: %1").arg(line.trimmed()));

        // 严格按照用户格式：以 "_," 分隔，无空格
        const QStringList parts = line.split("_,", QString::SkipEmptyParts);
        if (parts.isEmpty()) return;
        const QString typeStr = parts[0].trimmed().toUpper();
        LogHandler::getInstance()->debug(QString("Parsed parts count=%1, type=%2").arg(parts.size()).arg(typeStr));
        for (int i = 0; i < parts.size(); ++i) {
            LogHandler::getInstance()->debug(QString("parts[%1]=%2").arg(i).arg(parts[i].trimmed()));
        }

        // 当段数不足（<3）时，按 LogInfo 全量输出原串
        if (parts.size() < 3) {
            emit parsedLogInfo(line.trimmed());
            return;
        }

        if (typeStr == "0") {
            emit parsedLogInfo(parts.value(1).trimmed());
        } else if (typeStr == "1") {
            emit parsedLogError(parts.value(1).trimmed());
        } else if (typeStr == "2") {
            emit parsedLogWarn(parts.value(1).trimmed());
        } else if (typeStr == "3") {
            emit parsedLogDebug(parts.value(1).trimmed());
        } else if (typeStr == "100") {
            if (parts.size() >= 3) {
                emit parsedInsertField(parts[1].trimmed(), parts[2].trimmed());
            } else if (parts.size() >= 2) {
                emit parsedInsertField(QString(), parts[1].trimmed());
            } else {
                LogHandler::getInstance()->warning(QString("命令100参数不足: %1").arg(line));
            }
        } else if (typeStr == "101") {
            LogHandler::getInstance()->debug("Entering 101 branch, emitting parsedUpdateFieldProps...");
            // 格式: 101_,TableName_,SNValue_,FieldName_,Value
            // SN字段名默认为"Sn"，SN值为parts[2]
            if (parts.size() >= 5) {
                const QString tableName = parts[1].trimmed();
                const QString snValue = parts[2].trimmed();
                const QString fieldName = parts[3].trimmed();
                const QString fieldValue = parts[4].trimmed();
                LogHandler::getInstance()->debug(QString("101 emit args: table=%1 snValue=%2 field=%3 val=%4")
                                                 .arg(tableName, snValue, fieldName, fieldValue));
                emit parsedUpdateFieldProps(tableName, "Sn", snValue, fieldName, fieldValue);
                LogHandler::getInstance()->debug("发送emit parsedUpdateFieldProps成功");
            } else {
                LogHandler::getInstance()->warning(QString("命令101参数不足: %1").arg(line));
            }
        } else if (typeStr == "102") {
            emit parsedInsertTable(parts.value(1).trimmed(), parts.size() > 2 ? parts.value(2).trimmed() : QString());
        } else if (typeStr == "103") {
            // 报警：优先采用四段 103, type, location, value, level
            if (parts.size() >= 5) {
                emit parsedAlarm(parts[1].trimmed(), parts[2].trimmed(), parts[3].trimmed(), parts[4].trimmed());
            } else if (parts.size() >= 2) {
                // 兼容旧格式：parts[1] 为以逗号分隔的 payload
                const QStringList a = parts[1].split(",", QString::SkipEmptyParts);
                const QString at = a.value(0).trimmed();
                const QString al = a.value(1).trimmed();
                const QString av = a.value(2).trimmed();
                const QString lvl = a.value(3).trimmed();
                emit parsedAlarm(at, al, av, lvl);
            } else {
                LogHandler::getInstance()->warning(QString("命令103参数不足: %1").arg(line));
            }
        } else {
            LogHandler::getInstance()->warning(QString("未知命令: %1").arg(line));
        }
    }

private:
    QMutex mtx_;
    QSemaphore sem_;
    QQueue<QByteArray> queue_;
    std::atomic<bool> running_;
    std::future<void> worker_;
    ThreadPool threadPool_;
};


