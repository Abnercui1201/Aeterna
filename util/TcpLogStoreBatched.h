#pragma once

#include <QObject>
#include <QDateTime>
#include <QDir>
#include <QMap>
#include <QVariant>
#include <QTimer>
#include <QMutex>
#include <QVector>
#include "sql/sqlite.h"
#include "util/threadpool.h"
#include "util/LogHandler.h"
#include <QCoreApplication>

/**
 * @brief 批量写入优化的日志存储类
 * 
 * 特性：
 * 1. 定时触发：默认100ms
 * 2. 定量触发：默认100条
 * 3. 批量SQL：一次写入所有缓冲数据
 * 4. 避免拥堵：减少数据库操作频率
 */
class TcpLogStoreBatched : public QObject {
    Q_OBJECT
    
public:
    // 批量写入配置
    struct BatchConfig {
        int flushIntervalMs = 100;  // 定时触发间隔（毫秒）
        int flushCountThreshold = 100;  // 定量触发阈值（条数）
        int maxBufferSize = 10000;  // 最大缓冲区大小（防止内存溢出）
    };
    
    // 日志记录结构
    struct LogRecord {
        QString type;
        QString message;
        QString ts;
    };
    
    // 字段值记录结构
    struct FieldValueRecord {
        QString tableName;
        QString fieldName;
        QString value;
        QString sn;
        QString ts;
    };
    
    // 业务表行记录结构
    struct TableRowRecord {
        QString table;
        QString timestamp;
        QString data;
    };
    
    // 报警记录结构
    struct AlarmRecord {
        QString type;
        QString location;
        QString value;
        QString level;
        QString ts;
    };
    
    explicit TcpLogStoreBatched(QObject *parent = nullptr)
        : QObject(parent), db_(nullptr), pool_(1), flushTimer_(nullptr)
    {
        config_.flushIntervalMs = 100;
        config_.flushCountThreshold = 100;
        config_.maxBufferSize = 10000;
    }

    ~TcpLogStoreBatched() {
        // 停止定时器
        if (flushTimer_) {
            flushTimer_->stop();
            delete flushTimer_;
        }
        
        // 刷新剩余数据
        forceFlushAll();
        
        // 关闭数据库
        if (db_) {
            db_->close();
            delete db_;
            db_ = nullptr;
        }
    }

    bool initialize() {
        const QString dataDir = QCoreApplication::applicationDirPath() + "/data";
        QDir dir(dataDir);
        if (!dir.exists()) {
            if (!dir.mkpath(".")) {
                LogHandler::getInstance()->error(QString("创建数据目录失败: %1").arg(dataDir));
                return false;
            }
        }
        
        const QString dbFile = dataDir + "/log.db";
        db_ = new Sqlite(dbFile, this);
        if (!db_->open(dbFile)) {
            LogHandler::getInstance()->error(QString("打开log.db失败: %1").arg(db_->getLastError()));
            return false;
        }
        
        if (!ensureTables()) {
            return false;
        }
        
        // 启动定时刷新定时器
        startFlushTimer();
        
        return true;
    }
    
    /**
     * @brief 配置批量写入参数
     */
    void setBatchConfig(const BatchConfig &config) {
        QMutexLocker locker(&mutex_);
        config_ = config;
        
        // 重新启动定时器
        if (flushTimer_) {
            flushTimer_->setInterval(config_.flushIntervalMs);
        }
        
        LogHandler::getInstance()->info(QString("批量写入配置: 间隔=%1ms, 阈值=%2条, 最大缓冲=%3条")
            .arg(config_.flushIntervalMs)
            .arg(config_.flushCountThreshold)
            .arg(config_.maxBufferSize));
    }
    
    /**
     * @brief 获取当前缓冲区统计信息
     */
    QString getBufferStats() const {
        QMutexLocker locker(&mutex_);
        return QString("日志=%1, 字段值=%2, 表行=%3, 报警=%4")
            .arg(logBuffer_.size())
            .arg(fieldValueBuffer_.size())
            .arg(tableRowBuffer_.size())
            .arg(alarmBuffer_.size());
    }

public slots:
    void appendLogInfo(const QString &text)  { appendLog("INFO", text); }
    void appendLogError(const QString &text) { appendLog("ERROR", text); }
    void appendLogWarn(const QString &text)  { appendLog("WARN", text); }
    void appendLogDebug(const QString &text) { appendLog("DEBUG", text); }

    void ensureInsertField(const QString &table, const QString &field) {
        pool_.enqueue([this, table, field]() {
            if (!db_) return;
            if (table.trimmed().isEmpty() || field.trimmed().isEmpty()) {
                LogHandler::getInstance()->warning("InsertField: 表名或字段名为空，已忽略");
                return;
            }
            ensureBusinessTableAndColumn(table.trimmed(), QStringLiteral("Sn"), field.trimmed());
        });
    }

    void upsertFieldProps(const QString &table, const QString &snName, const QString &snValue,
                          const QString &field, const QString &value) {
        // 先确保表和列存在（这个操作不频繁，可以立即执行）
        pool_.enqueue([this, table, snName, field]() {
            if (!db_) return;
            ensureBusinessTableAndColumn(table, snName.isEmpty() ? QStringLiteral("Sn") : snName, field);
            ensureRowBySn(table, snName.isEmpty() ? QStringLiteral("Sn") : snName, "");
        });
        
        // 缓冲字段值更新
        FieldValueRecord record;
        record.tableName = table;
        record.fieldName = field;
        record.value = value;
        record.sn = snValue;
        record.ts = QDateTime::currentDateTime().toString(Qt::ISODate);
        
        {
            QMutexLocker locker(&mutex_);
            fieldValueBuffer_.append(record);
            
            // 检查是否需要触发刷新
            checkAndFlush();
        }
    }

    void insertTableRow(const QString &table, const QString &val) {
        // 先确保表存在
        pool_.enqueue([this, table]() {
            if (!db_) return;
            ensureBusinessTableTimestampAndData(table);
        });
        
        // 缓冲行数据
        TableRowRecord record;
        record.table = table;
        record.timestamp = QDateTime::currentDateTime().toString(Qt::ISODate);
        record.data = val;
        
        {
            QMutexLocker locker(&mutex_);
            tableRowBuffer_.append(record);
            
            checkAndFlush();
        }
    }

    void insertAlarm(const QString &type, const QString &location,
                     const QString &value, const QString &level) {
        AlarmRecord record;
        record.type = type;
        record.location = location;
        record.value = value;
        record.level = level;
        record.ts = QDateTime::currentDateTime().toString(Qt::ISODate);
        
        {
            QMutexLocker locker(&mutex_);
            alarmBuffer_.append(record);
            
            checkAndFlush();
        }
    }
    
    /**
     * @brief 强制刷新所有缓冲数据
     */
    void forceFlushAll() {
        flushAllBuffers();
    }

private slots:
    /**
     * @brief 定时器触发的刷新
     */
    void onFlushTimer() {
        flushAllBuffers();
    }

private:
    void startFlushTimer() {
        if (!flushTimer_) {
            flushTimer_ = new QTimer(this);
            connect(flushTimer_, &QTimer::timeout, this, &TcpLogStoreBatched::onFlushTimer);
        }
        flushTimer_->setInterval(config_.flushIntervalMs);
        flushTimer_->start();
        
        LogHandler::getInstance()->info(QString("批量写入定时器已启动: %1ms").arg(config_.flushIntervalMs));
    }
    
    /**
     * @brief 检查是否需要触发刷新（定量检查）
     * 注意：调用前必须已加锁
     */
    void checkAndFlush() {
        int totalCount = logBuffer_.size() + fieldValueBuffer_.size() + 
                        tableRowBuffer_.size() + alarmBuffer_.size();
        
        if (totalCount >= config_.flushCountThreshold) {
            // 定量触发：达到阈值
            LogHandler::getInstance()->debug(QString("定量触发批量写入: 缓冲数=%1").arg(totalCount));
            
            // 解锁后异步刷新（避免死锁）
            QMetaObject::invokeMethod(this, "flushAllBuffers", Qt::QueuedConnection);
        }
        
        // 防止缓冲区溢出
        if (totalCount >= config_.maxBufferSize) {
            LogHandler::getInstance()->warning(QString("缓冲区接近上限: %1/%2，强制刷新")
                .arg(totalCount).arg(config_.maxBufferSize));
            QMetaObject::invokeMethod(this, "forceFlushAll", Qt::QueuedConnection);
        }
    }
    
    /**
     * @brief 批量刷新所有缓冲区
     */
    void flushAllBuffers() {
        QVector<LogRecord> logs;
        QVector<FieldValueRecord> fieldValues;
        QVector<TableRowRecord> tableRows;
        QVector<AlarmRecord> alarms;
        
        // 交换缓冲区（快速释放锁）
        {
            QMutexLocker locker(&mutex_);
            logs.swap(logBuffer_);
            fieldValues.swap(fieldValueBuffer_);
            tableRows.swap(tableRowBuffer_);
            alarms.swap(alarmBuffer_);
        }
        
        // 异步批量写入
        if (!logs.isEmpty()) {
            pool_.enqueue([this, logs]() { batchInsertLogs(logs); });
        }
        
        if (!fieldValues.isEmpty()) {
            pool_.enqueue([this, fieldValues]() { batchInsertFieldValues(fieldValues); });
        }
        
        if (!tableRows.isEmpty()) {
            pool_.enqueue([this, tableRows]() { batchInsertTableRows(tableRows); });
        }
        
        if (!alarms.isEmpty()) {
            pool_.enqueue([this, alarms]() { batchInsertAlarms(alarms); });
        }
        
        int total = logs.size() + fieldValues.size() + tableRows.size() + alarms.size();
        if (total > 0) {
            LogHandler::getInstance()->debug(QString("批量刷新: 日志=%1, 字段值=%2, 表行=%3, 报警=%4")
                .arg(logs.size()).arg(fieldValues.size()).arg(tableRows.size()).arg(alarms.size()));
        }
    }
    
    /**
     * @brief 批量插入日志
     */
    void batchInsertLogs(const QVector<LogRecord> &records) {
        if (!db_ || records.isEmpty()) return;
        
        // 开启事务
        if (!db_->transaction()) {
            LogHandler::getInstance()->error("开启事务失败");
            return;
        }
        
        // 批量插入
        int successCount = 0;
        for (const auto &record : records) {
            QMap<QString, QVariant> row;
            row["type"] = record.type;
            row["message"] = record.message;
            row["ts"] = record.ts;
            
            if (db_->insert("logs", row)) {
                successCount++;
            }
        }
        
        // 提交事务
        if (db_->commit()) {
            LogHandler::getInstance()->debug(QString("批量插入logs成功: %1/%2条")
                .arg(successCount).arg(records.size()));
        } else {
            db_->rollback();
            LogHandler::getInstance()->error(QString("批量插入logs失败: %1").arg(db_->getLastError()));
        }
    }
    
    /**
     * @brief 批量插入字段值
     */
    void batchInsertFieldValues(const QVector<FieldValueRecord> &records) {
        if (!db_ || records.isEmpty()) return;
        
        if (!db_->transaction()) return;
        
        int successCount = 0;
        for (const auto &record : records) {
            QMap<QString, QVariant> row;
            row["table_name"] = record.tableName;
            row["field_name"] = record.fieldName;
            row["value"] = record.value;
            row["sn"] = record.sn;
            row["ts"] = record.ts;
            
            if (db_->insert("field_values", row)) {
                successCount++;
            }
        }
        
        if (db_->commit()) {
            LogHandler::getInstance()->debug(QString("批量插入field_values成功: %1/%2条")
                .arg(successCount).arg(records.size()));
        } else {
            db_->rollback();
            LogHandler::getInstance()->error(QString("批量插入field_values失败: %1").arg(db_->getLastError()));
        }
    }
    
    /**
     * @brief 批量插入表行
     */
    void batchInsertTableRows(const QVector<TableRowRecord> &records) {
        if (!db_ || records.isEmpty()) return;
        
        // 按表名分组
        QMap<QString, QVector<TableRowRecord>> grouped;
        for (const auto &record : records) {
            grouped[record.table].append(record);
        }
        
        // 逐表批量插入
        for (auto it = grouped.begin(); it != grouped.end(); ++it) {
            const QString &table = it.key();
            const QVector<TableRowRecord> &rows = it.value();
            
            if (!db_->transaction()) continue;
            
            int successCount = 0;
            for (const auto &record : rows) {
                QMap<QString, QVariant> data;
                data["timestamp"] = record.timestamp;
                data["data"] = record.data;
                
                if (db_->insert(table, data)) {
                    successCount++;
                }
            }
            
            if (db_->commit()) {
                LogHandler::getInstance()->debug(QString("批量插入%1成功: %2/%3条")
                    .arg(table).arg(successCount).arg(rows.size()));
            } else {
                db_->rollback();
                LogHandler::getInstance()->error(QString("批量插入%1失败: %2")
                    .arg(table).arg(db_->getLastError()));
            }
        }
    }
    
    /**
     * @brief 批量插入报警
     */
    void batchInsertAlarms(const QVector<AlarmRecord> &records) {
        if (!db_ || records.isEmpty()) return;
        
        if (!db_->transaction()) return;
        
        int successCount = 0;
        for (const auto &record : records) {
            QMap<QString, QVariant> row;
            row["type"] = record.type;
            row["location"] = record.location;
            row["value"] = record.value;
            row["level"] = record.level;
            row["ts"] = record.ts;
            
            if (db_->insert("alarms", row)) {
                successCount++;
            }
        }
        
        if (db_->commit()) {
            LogHandler::getInstance()->debug(QString("批量插入alarms成功: %1/%2条")
                .arg(successCount).arg(records.size()));
        } else {
            db_->rollback();
            LogHandler::getInstance()->error(QString("批量插入alarms失败: %1").arg(db_->getLastError()));
        }
    }
    
    void appendLog(const QString &type, const QString &text) {
        LogRecord record;
        record.type = type;
        record.message = text;
        record.ts = QDateTime::currentDateTime().toString(Qt::ISODate);
        
        {
            QMutexLocker locker(&mutex_);
            logBuffer_.append(record);
            
            checkAndFlush();
        }
    }

    // ========== 表和列管理（与原版相同）==========
    
    void ensureBusinessTableAndColumn(const QString &table, const QString &snName, const QString &col) {
        if (!db_->tableExists(table)) {
            QMap<QString, QString> columns;
            columns[snName] = "TEXT PRIMARY KEY";
            columns[col] = "TEXT";
            db_->createTable(table, columns);
            return;
        }
        QStringList cols = db_->getColumnNames(table);
        if (!cols.contains(col)) {
            const QString alterSql = QString("ALTER TABLE %1 ADD COLUMN %2 TEXT").arg(table, col);
            db_->exec(alterSql);
        }
    }

    void ensureRowBySn(const QString &table, const QString &snName, const QString &snValue) {
        if (snValue.isEmpty()) return;
        QStringList selCols = {"*"};
        QString where = QString("%1 = '%2'").arg(snName, snValue);
        auto result = db_->select(table, selCols, where);
        bool exists = !result.isEmpty() && !result[0].isEmpty();
        if (!exists) {
            QMap<QString, QVariant> rec;
            rec[snName] = snValue;
            db_->insert(table, rec);
        }
    }

    void ensureBusinessTableTimestampAndData(const QString &table) {
        if (db_->tableExists(table)) return;
        QMap<QString, QString> columns;
        columns["timestamp"] = "TEXT";
        columns["data"] = "TEXT";
        db_->createTable(table, columns);
    }

    bool ensureTables() {
        bool ok = true;
        
        // logs 表
        ok &= db_->exec("CREATE TABLE IF NOT EXISTS logs(id INTEGER PRIMARY KEY AUTOINCREMENT, type TEXT, message TEXT, ts TEXT)");
        
        // field_values 表
        ok &= db_->exec("CREATE TABLE IF NOT EXISTS field_values(id INTEGER PRIMARY KEY AUTOINCREMENT, table_name TEXT, field_name TEXT, value TEXT, sn TEXT, ts TEXT)");
        
        // alarms 表
        ok &= db_->exec("CREATE TABLE IF NOT EXISTS alarms(id INTEGER PRIMARY KEY AUTOINCREMENT, type TEXT, location TEXT, value TEXT, level TEXT, ts TEXT)");
        
        if (!ok) {
            LogHandler::getInstance()->error(QString("创建表失败: %1").arg(db_->getLastError()));
        }
        
        return ok;
    }

private:
    Sqlite *db_;
    ThreadPool pool_;
    QTimer *flushTimer_;
    
    // 批量写入配置
    BatchConfig config_;
    
    // 数据缓冲区
    mutable QMutex mutex_;
    QVector<LogRecord> logBuffer_;
    QVector<FieldValueRecord> fieldValueBuffer_;
    QVector<TableRowRecord> tableRowBuffer_;
    QVector<AlarmRecord> alarmBuffer_;
};

