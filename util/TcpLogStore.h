#pragma once

#include <QObject>
#include <QDateTime>
#include <QDir>
#include <QMap>
#include <QVariant>
#include "sql/sqlite.h"
#include "util/threadpool.h"
#include "util/LogHandler.h"
#include <QCoreApplication>

class TcpLogStore : public QObject {
    Q_OBJECT
public:
    explicit TcpLogStore(QObject *parent = nullptr)
        : QObject(parent), db_(nullptr), pool_(1) {}

    ~TcpLogStore() { if (db_) { db_->close(); delete db_; db_ = nullptr; } }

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
        return ensureTables();
    }
    

public slots:
    void appendLogInfo(const QString &text)  { appendLog("INFO", text); }
    void appendLogError(const QString &text) { appendLog("ERROR", text); }
    void appendLogWarn(const QString &text)  { appendLog("WARN", text); }
    void appendLogDebug(const QString &text) { appendLog("DEBUG", text); }

    // 100: 仅确保业务表与字段存在，不写入任何记录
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
        LogHandler::getInstance()->debug("upsertFieldProps函数开始工作");
        pool_.enqueue([this, table, snName, snValue, field, value]() {
            if (!db_) return;
            LogHandler::getInstance()->debug(QString("upsertFieldProps: 开始处理 table=%1, snName=%2, snValue=%3, field=%4, value=%5")
                                             .arg(table, snName, snValue, field, value));
            LogHandler::getInstance()->debug(QString("upsertFieldProps: 将创建/更新表[%1]，SN列名[%2]，SN值[%3]，字段[%4]=[%5]")
                                             .arg(table, snName, snValue, field, value));

            // 1) 确保业务表存在；若无则创建（含Sn列、目标列）
            ensureBusinessTableAndColumn(table, snName.isEmpty()?QStringLiteral("Sn"):snName, field);
            LogHandler::getInstance()->debug("upsertFieldProps: 表和列已确保");

            // 2) 如无该Sn记录则插入空记录
            ensureRowBySn(table, snName.isEmpty()?QStringLiteral("Sn"):snName, snValue);
            LogHandler::getInstance()->debug("upsertFieldProps: 行已确保");

            // 3) 更新该字段
            QMap<QString, QVariant> data; data[field] = value;
            const QString where = QString("%1 = '%2'").arg(snName.isEmpty()?QStringLiteral("Sn"):snName, snValue);
            if (!db_->update(table, data, where)) {
                LogHandler::getInstance()->error(QString("upsertFieldProps: 更新业务表失败: %1").arg(db_->getLastError()));
            } else {
                LogHandler::getInstance()->debug("upsertFieldProps: 更新业务表成功");
            }

            // 4) 在 field_values 中记录历史
            QMap<QString, QVariant> row;
            row["table_name"] = table;
            row["field_name"] = field;
            row["value"] = value;
            row["sn"] = snValue;
            row["ts"] = QDateTime::currentDateTime().toString(Qt::ISODate);
            if (!db_->insert("field_values", row)) {
                LogHandler::getInstance()->error(QString("upsertFieldProps: 写入field_values失败: %1").arg(db_->getLastError()));
            } else {
                LogHandler::getInstance()->debug("upsertFieldProps: 写入field_values成功");
            }
        });
    }

    void insertTableRow(const QString &table, const QString &val) {
        pool_.enqueue([this, table, val]() {
            if (!db_) return;
            // 1) 确保业务表存在（至少含timestamp列）
            ensureBusinessTableTimestampAndData(table);
            // 2) 插入一行
            QMap<QString, QVariant> data;
            data["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
            data["data"] = val;
            if (!db_->insert(table, data)) {
                LogHandler::getInstance()->error(QString("插入业务表失败: %1").arg(db_->getLastError()));
            }
            // 3) 记录历史
            QMap<QString, QVariant> row;
            row["table_name"] = table;
            row["field_name"] = QStringLiteral("__row__");
            row["value"] = val;
            row["sn"] = QString();
            row["ts"] = QDateTime::currentDateTime().toString(Qt::ISODate);
            if (!db_->insert("field_values", row)) {
                LogHandler::getInstance()->error(QString("写入field_values失败: %1").arg(db_->getLastError()));
            }
        });
    }

    void insertAlarm(const QString &type, const QString &location, const QString &value, const QString &level) {
        pool_.enqueue([this, type, location, value, level]() {
            if (!db_) return;
            QMap<QString, QVariant> row;
            row["type"] = type;
            row["location"] = location;
            row["value"] = value;
            row["level"] = level;
            row["ts"] = QDateTime::currentDateTime().toString(Qt::ISODate);
            if (!db_->insert("alarms", row)) {
                LogHandler::getInstance()->error(QString("写入alarms失败: %1").arg(db_->getLastError()));
            }
        });
    }

private:
    void ensureBusinessTableAndColumn(const QString &table, const QString &snName, const QString &col) {
        if (!db_->tableExists(table)) {
            QMap<QString, QString> columns; columns[snName] = "TEXT PRIMARY KEY"; columns[col] = "TEXT";
            db_->createTable(table, columns);
            return;
        }
        // 确认列是否存在，否则尝试加列
        QStringList cols = db_->getColumnNames(table);
        if (!cols.contains(col)) {
            const QString alterSql = QString("ALTER TABLE %1 ADD COLUMN %2 TEXT").arg(table, col);
            db_->exec(alterSql);
        }
    }

    void ensureRowBySn(const QString &table, const QString &snName, const QString &snValue) {
        QStringList selCols = {"*"};
        QString where = QString("%1 = '%2'").arg(snName, snValue);
        auto result = db_->select(table, selCols, where);
        bool exists = !result.isEmpty() && !result[0].isEmpty();
        if (!exists) {
            QMap<QString, QVariant> rec; rec[snName] = snValue;
            db_->insert(table, rec);
        }
    }

    void ensureBusinessTableTimestampAndData(const QString &table) {
        if (!db_->tableExists(table)) {
            QMap<QString, QString> columns; columns["Sn"] = "TEXT"; columns["timestamp"] = "TEXT"; columns["data"] = "TEXT";
            db_->createTable(table, columns);
            return;
        }
        QStringList cols = db_->getColumnNames(table);
        if (!cols.contains("timestamp")) {
            db_->exec(QString("ALTER TABLE %1 ADD COLUMN %2 TEXT").arg(table, "timestamp"));
        }
        if (!cols.contains("data")) {
            db_->exec(QString("ALTER TABLE %1 ADD COLUMN %2 TEXT").arg(table, "data"));
        }
    }

    bool ensureTables() {
        bool ok = true;
        // logs
        QMap<QString, QString> logsCols; logsCols["id"] = "INTEGER PRIMARY KEY AUTOINCREMENT";
        logsCols["type"] = "TEXT"; logsCols["message"] = "TEXT"; logsCols["ts"] = "TEXT";
        ok = db_->createTable("logs", logsCols) && ok;
        // field_values
        QMap<QString, QString> fvCols; fvCols["id"] = "INTEGER PRIMARY KEY AUTOINCREMENT";
        fvCols["table_name"] = "TEXT"; fvCols["field_name"] = "TEXT";
        fvCols["value"] = "TEXT"; fvCols["sn"] = "TEXT"; fvCols["ts"] = "TEXT";
        ok = db_->createTable("field_values", fvCols) && ok;
        // alarms
        QMap<QString, QString> aCols; aCols["id"] = "INTEGER PRIMARY KEY AUTOINCREMENT";
        aCols["type"] = "TEXT"; aCols["location"] = "TEXT"; aCols["value"] = "TEXT"; aCols["level"] = "TEXT"; aCols["ts"] = "TEXT";
        ok = db_->createTable("alarms", aCols) && ok;
        return ok;
    }

    void appendLog(const QString &type, const QString &text) {
        pool_.enqueue([this, type, text]() {
            if (!db_) return;
            QMap<QString, QVariant> row;
            row["type"] = type;
            row["message"] = text;
            row["ts"] = QDateTime::currentDateTime().toString(Qt::ISODate);
            if (!db_->insert("logs", row)) {
                LogHandler::getInstance()->error(QString("写入logs失败: %1").arg(db_->getLastError()));
            }
        });
    }

private:
    Sqlite *db_;
    ThreadPool pool_;
};


