#ifndef SQLITE_H
#define SQLITE_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QMap>
#include <QVector>
#include <QStringList>
#include <QReadWriteLock>
#include <QTableWidget>
#include "sql/sqlite_types.h"

class Sqlite : public QObject
{
    Q_OBJECT

public:
    enum DataType {
        TEXT,
        INTEGER,
        REAL,
        BLOB,
        NULL_TYPE,
        DATE,
        TIME,
        DATETIME
    };

    enum LimitStyle {
        LIKE,
        LIMIT_COUNT,
        MIN,
        MINEQU,
        MAX,
        MAXEQU,
        MINMAX,
        MINEQUMAX,
        MINMAXEQU,
        MINEQUMAXEQU,
        NOEQU,
        EQU,
        ASC,
        DESC,
        COLUMN
    };

    struct LimitStruct {
        int column;
        LimitStyle style;
        QVector<QVariant> values;
    };

    explicit Sqlite(const QString &fileName, QObject *parent = nullptr);
    ~Sqlite();

    bool open(const QString &fileName);
    void close();
    bool isOpen() const;

    bool exec(const QString &cmd);
    QSqlQuery execQuery(const QString &cmd) const;
    bool exec(const QStringList &cmds);

    bool transaction();
    bool commit();
    bool rollback();

    bool createTable(const QString &tableName, const QMap<QString, QString> &columns);
    bool createTable(const QString &tableName, const QMap<QString, QString> &columns,
                    const QString &primaryKey, bool ifNotExists = true);
    bool createTable(const QString &tableName, const QStringList &columnNames,
                    const QVector<DataType> &types, const QVector<int> &primaryKeys,
                    bool ifNotExists = true);
    bool dropTable(const QString &tableName);
    bool tableExists(const QString &tableName) const;
    QStringList getTableNames() const;

    bool insert(const QString &tableName, const QMap<QString, QVariant> &row);
    bool update(const QString &tableName, const QMap<QString, QVariant> &data,
               const QVector<LimitStruct> &limits);
    bool update(const QString &tableName, const QMap<QString, QVariant> &data, const QString &where);
    bool update(const QString &tableName, const QMap<QString, QVariant> &data,
               const QMap<QString, QVariant> &limits);
    bool deleteData(const QString &tableName, const QVector<LimitStruct> &limits);
    bool deleteData(const QString &tableName, const QString &where);
    bool deleteData(const QString &tableName, const QMap<QString, QVariant> &limits);

    QMap<int, QVariantList> select(const QString &tableName, const QStringList &columns,
                                 const QString &where = QString(), const QString &orderBy = QString(),
                                 bool desc = false) const;
    bool select(QMap<int, QVariantList> &dict, const QString &tableName,
               const QStringList &columns, const QVector<LimitStruct> &limits,
               const QString &orderBy = QString(), bool desc = false) const;
    bool select(QTableWidget *table, const QString &tableName,
               const QStringList &columns, const QVector<LimitStruct> &limits,
               const QString &orderBy = QString(), bool desc = false) const;
    QVariant select(const QString &tableName, const QString &column,
                   const QVector<LimitStruct> &limits, const QString &orderBy = QString(),
                   bool desc = false) const;

    bool getExec(QMap<int, QVariantList> &dict, const QString &cmd) const;
    bool getExec(QTableWidget *table, const QString &cmd) const;
    QVariant getExec(const QString &cmd, int column) const;

    QString lastError() const;

    bool renameTable(const QString &oldName, const QString &newName);
    bool addColumn(const QString &tableName, const QString &columnName,
                  const QString &columnType, const QString &defaultValue = QString());
    bool addColumn(const QString &tableName, const QString &columnName, DataType type);
    bool addColumn(const QString &tableName, const QStringList &columnNames,
                  const QVector<DataType> &types);
    bool dropColumn(const QString &tableName, int column);
    bool dropColumn(const QString &tableName, const QVector<int> &columns);
    bool dropColumn(const QString &tableName, const QString &columnName);
    bool dropColumn(const QString &tableName, const QStringList &columnNames);
    bool deleteColumn(const QString &tableName, int column);
    bool deleteColumn(const QString &tableName, const QVector<int> &columns);
    bool deleteColumn(const QString &tableName, const QString &columnName);
    bool deleteColumn(const QString &tableName, const QStringList &columnNames);
    bool renameColumn(const QString &tableName, const QVector<int> &columns,
                     const QStringList &newNames);
    bool renameColumn(const QString &tableName, const QStringList &oldNames,
                     const QStringList &newNames);
    bool resetColumn(const QString &tableName, const QStringList &columnNames);
    bool resetColumn(const QString &tableName, int column1, int column2);
    bool modifyColumn(const QString &tableName, const QString &columnName,
                     const QString &newType, const QString &defaultValue = QString());

    QStringList getColumnNames(const QString &tableName) const;
    QString getColumnType(const QString &tableName, const QString &columnName) const;

    bool addPrimaryKey(const QString &tableName, const QString &columnName);
    bool dropPrimaryKey(const QString &tableName);

    bool copyTable(const QString &newTableName, const QString &oldTableName);
    bool copyTableHead(const QString &newTableName, const QString &oldTableName);
    bool copyTableData(const QString &newTableName, const QString &oldTableName);
    QMap<int, QVariantList> getTableHead(const QString &tableName) const;

    QString dataTypeToString(DataType type) const;
    QString limitStyleToString(LimitStyle style) const;
    QString buildWhereClause(const QVector<LimitStruct> &limits) const;

    void writeLog(const QString &error, const QString &sqlText) const;
    void setLogFile(const QString &fileName);
    QString version() const;
    bool isNumber(const QString &type) const;

    bool createView(const QString &viewName, const QString &selectStatement, bool ifNotExists = true);
    bool createView(const QString &viewName, const QString &tableName,
                   const QStringList &columns, const QString &whereClause = QString(),
                   const QString &groupBy = QString(), const QString &having = QString(),
                   const QString &orderBy = QString(), bool desc = false, bool ifNotExists = true);
    bool dropView(const QString &viewName, bool ifExists = true);
    bool renameView(const QString &oldName, const QString &newName);
    bool viewExists(const QString &viewName) const;
    QStringList getViewNames() const;
    QString getViewDefinition(const QString &viewName) const;
    bool alterView(const QString &viewName, const QString &selectStatement);
    bool copyView(const QString &newViewName, const QString &oldViewName);
    bool refreshView(const QString &viewName);
    QStringList getViewColumns(const QString &viewName) const;
    QMap<QString, QString> getViewColumnTypes(const QString &viewName) const;
    bool isView(const QString &name) const;

    bool insert(const QString &tableName, const QVector<QMap<QString, QVariant>> &data);

    bool createIndex(const QString &tableName, const QString &indexName,
                    const QStringList &columns, bool unique = false, bool ifNotExists = true);
    bool createIndex(const QString &tableName, const QString &indexName,
                    const QString &column, bool unique = false, bool ifNotExists = true);
    bool createIndex(const QString &tableName, const QString &indexName,
                    const QVector<int> &columns, bool unique = false, bool ifNotExists = true);
    bool dropIndex(const QString &indexName, bool ifExists = true);
    bool renameIndex(const QString &oldName, const QString &newName);
    bool indexExists(const QString &indexName) const;
    QStringList getIndexNames(const QString &tableName) const;
    QMap<QString, QStringList> getIndexInfo(const QString &indexName) const;
    bool isIndexUnique(const QString &indexName) const;
    bool reindex(const QString &indexName);
    bool reindexTable(const QString &tableName);
    bool reindexAll();
    bool analyzeIndex(const QString &indexName);
    bool analyzeTable(const QString &tableName);
    bool analyzeAll();
    bool optimizeIndex(const QString &indexName);
    bool optimizeTable(const QString &tableName);
    bool optimizeAll();

    // 获取最后一次错误信息
    QString getLastError() const;

signals:
    void error(const QString &message);
    void errorWithSql(const QString &message, const QString &sql);

private:
    QSqlDatabase m_db;
    QString m_fileName;
    QString m_logFileName;
    QString m_connectionName;
    QString m_lastError;
    mutable QReadWriteLock m_lock;

    static void emitError(Sqlite *self, const QString &message) { emit self->error(message); }
};

#endif // SQLITE_H 
