#include "sql/sqlite.h"
#include <QDebug>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QSqlRecord>
#include <QSqlField>
#include <QSqlError>
#include <QReadLocker>
#include <QWriteLocker>
#include <QTableWidget>
#include <QElapsedTimer>

Sqlite::Sqlite(const QString &fileName, QObject *parent)
    : QObject(parent)
    , m_fileName(fileName)
{
    // 为每个连接使用唯一ID
    static int connectionCounter = 0;
    m_connectionName = QString("SqliteConnection_%1").arg(++connectionCounter);
    
    open(fileName);
}



Sqlite::~Sqlite()
{
    close();
}

bool Sqlite::open(const QString &fileName)
{
    QWriteLocker locker(&m_lock);
    m_fileName = fileName;
    
    // 先关闭已有的连接
    if (m_db.isOpen()) {
        m_db.close();
    }

    // 如果已存在同名连接，先移除它
    if (QSqlDatabase::contains(m_connectionName)) {
        QSqlDatabase::removeDatabase(m_connectionName);
    }

    // 使用命名的连接替代默认连接
    m_db = QSqlDatabase::addDatabase("QSQLITE", m_connectionName);
    m_db.setDatabaseName(m_fileName);

    if (!m_db.open()) {
        QString errorMsg = m_db.lastError().text();
        m_lastError = errorMsg;
        qDebug() << "SQLite连接错误:" << errorMsg << "文件名:" << m_fileName;
        emit error(errorMsg);
        return false;
    }

    return true;
}

void Sqlite::close()
{
    QWriteLocker locker(&m_lock);
    if (m_db.isOpen()) {
        m_db.close();
    }
    
    // 在移除数据库连接时，使用连接名而不是文件名
    // 确保所有QSqlQuery对象都已析构后再移除连接
    if (QSqlDatabase::contains(m_connectionName)) {
        // 先获取数据库引用，确保在局部作用域内析构
        {
            QSqlDatabase db = QSqlDatabase::database(m_connectionName);
            if (db.isOpen()) {
                db.close();
            }
        }
        // 所有引用析构后再移除连接
        QSqlDatabase::removeDatabase(m_connectionName);
    }
}

bool Sqlite::isOpen() const
{
    QReadLocker locker(&m_lock);
    return m_db.isOpen();
}

QString Sqlite::lastError() const
{
    QReadLocker locker(&m_lock);
    return m_lastError;
}

bool Sqlite::exec(const QString &cmd)
{
    QWriteLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        m_lastError = "Database is not open";
        emit error(m_lastError);
        return false;
    }

    QSqlQuery query(m_db);
    if (!query.exec(cmd)) {
        m_lastError = query.lastError().text();
        emit error(m_lastError);
        writeLog(m_lastError, cmd);
        return false;
    }

    return true;
}

QSqlQuery Sqlite::execQuery(const QString &cmd) const
{
    QReadLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        const_cast<Sqlite*>(this)->m_lastError = "Database is not open";
        const_cast<Sqlite*>(this)->error(m_lastError);
        return QSqlQuery();
    }

    QSqlQuery query(m_db);
    if (!query.exec(cmd)) {
        const_cast<Sqlite*>(this)->m_lastError = query.lastError().text();
        const_cast<Sqlite*>(this)->error(m_lastError);
    }

    return query;
}

bool Sqlite::transaction()
{
    QWriteLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        emit error("Database is not open");
        return false;
    }
    return m_db.transaction();
}

bool Sqlite::commit()
{
    QWriteLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        emit error("Database is not open");
        return false;
    }
    return m_db.commit();
}

bool Sqlite::rollback()
{
    QWriteLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        emit error("Database is not open");
        return false;
    }
    return m_db.rollback();
}

bool Sqlite::createTable(const QString &tableName, const QMap<QString, QString> &columns)
{
    if (columns.isEmpty()) {
        emit error("No columns specified");
        return false;
    }

    QStringList columnDefs;
    for (auto it = columns.begin(); it != columns.end(); ++it) {
        columnDefs << QString("%1 %2").arg(it.key(), it.value());
    }

    QString cmd = QString("CREATE TABLE IF NOT EXISTS %1 (%2)")
                     .arg(tableName, columnDefs.join(", "));

    return exec(cmd);
}

bool Sqlite::dropTable(const QString &tableName)
{
    QString cmd = QString("DROP TABLE IF EXISTS %1").arg(tableName);
    return exec(cmd);
}

bool Sqlite::tableExists(const QString &tableName) const
{
    QReadLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        const_cast<Sqlite*>(this)->error("Database is not open");
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare("SELECT name FROM sqlite_master WHERE type='table' AND name=?");
    query.addBindValue(tableName);
    
    if (!query.exec()) {
        const_cast<Sqlite*>(this)->error(query.lastError().text());
        return false;
    }

    return query.next();
}

QStringList Sqlite::getTableNames() const
{
    QReadLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        const_cast<Sqlite*>(this)->error("Database is not open");
        return QStringList();
    }

    QSqlQuery query(m_db);
    query.prepare("SELECT name FROM sqlite_master WHERE type='table'");
    
    if (!query.exec()) {
        const_cast<Sqlite*>(this)->error(query.lastError().text());
        return QStringList();
    }

    QStringList tables;
    while (query.next()) {
        tables << query.value(0).toString();
    }

    return tables;
}

bool Sqlite::insert(const QString &tableName, const QMap<QString, QVariant> &row)
{
    QWriteLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        emit error("Database is not open");
        return false;
    }

    if (row.isEmpty()) {
        emit error("No data to insert");
        return false;
    }

    QStringList columns = row.keys();
    QStringList placeholders;
    for (int i = 0; i < columns.size(); ++i) {
        placeholders << "?";
    }

    QString cmd = QString("INSERT INTO %1 (%2) VALUES (%3)")
        .arg(tableName)
        .arg(columns.join(", "))
        .arg(placeholders.join(", "));

    QSqlQuery query(m_db);
    query.prepare(cmd);

    for (const QString &column : columns) {
        query.addBindValue(row[column]);
    }

    if (!query.exec()) {
        emit error(query.lastError().text());
        writeLog(query.lastError().text(), cmd);
        return false;
    }

    return true;
}

bool Sqlite::update(const QString &tableName, const QMap<QString, QVariant> &data,
                   const QVector<LimitStruct> &limits)
{
    QWriteLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        emit error("Database is not open");
        return false;
    }

    if (data.isEmpty()) {
        emit error("No data to update");
        return false;
    }

    QStringList setClauses;
    QVariantList values;

    for (auto it = data.begin(); it != data.end(); ++it) {
        setClauses << QString("%1 = ?").arg(it.key());
        values << it.value();
    }

    QString whereClause = buildWhereClause(limits);
    QString cmd = QString("UPDATE %1 SET %2").arg(tableName).arg(setClauses.join(", "));

    if (!whereClause.isEmpty()) {
        cmd += " WHERE " + whereClause;
    }

    QSqlQuery query(m_db);
    query.prepare(cmd);

    for (const QVariant &value : values) {
        query.addBindValue(value);
    }

    for (const LimitStruct &limit : limits) {
        for (const QVariant &value : limit.values) {
            query.addBindValue(value);
        }
    }

    if (!query.exec()) {
        emit error(query.lastError().text());
        writeLog(query.lastError().text(), cmd);
        return false;
    }

    return true;
}

bool Sqlite::update(const QString &tableName, const QMap<QString, QVariant> &data, const QString &where)
{
    QWriteLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        m_lastError = "Database is not open";
        emit error(m_lastError);
        qDebug() << "[Sqlite::update] 错误: 数据库未打开";
        return false;
    }

    if (data.isEmpty()) {
        m_lastError = "No data to update";
        emit error(m_lastError);
        qDebug() << "[Sqlite::update] 错误: 没有要更新的数据";
        return false;
    }

    // 调试信息：打印表名和条件
    qDebug() << "[Sqlite::update] 表名:" << tableName << "条件:" << where;
    
    // 调试信息：打印要更新的数据
    qDebug() << "[Sqlite::update] 更新数据:";
    for (auto it = data.begin(); it != data.end(); ++it) {
        qDebug() << "  " << it.key() << "=" << it.value().toString();
    }

    QStringList setClauses;
    QVariantList values;

    for (auto it = data.begin(); it != data.end(); ++it) {
        setClauses << QString("%1 = ?").arg(it.key());
        values << it.value();
    }

    QString cmd = QString("UPDATE %1 SET %2").arg(tableName).arg(setClauses.join(", "));

    if (!where.isEmpty()) {
        cmd += " WHERE " + where;
    }

    // 调试信息：打印SQL命令
    qDebug() << "[Sqlite::update] SQL命令:" << cmd;
    
    // 调试信息：打印参数值
    qDebug() << "[Sqlite::update] 参数值:";
    for (int i = 0; i < values.size(); ++i) {
        qDebug() << "  参数" << i+1 << "=" << values[i].toString();
    }

    QSqlQuery query(m_db);
    query.prepare(cmd);

    for (const QVariant &value : values) {
        query.addBindValue(value);
    }

    // 执行前记录时间，用于性能分析
    QElapsedTimer timer;
    timer.start();
    
    bool success = query.exec();
    
    // 执行后记录执行时间
    qint64 elapsed = timer.elapsed();
    
    if (!success) {
        m_lastError = query.lastError().text();
        emit error(m_lastError);
        writeLog(m_lastError, cmd);
        
        // 调试信息：打印错误详情
        qDebug() << "[Sqlite::update] 执行失败!";
        qDebug() << "  错误:" << m_lastError;
        qDebug() << "  影响行数:" << query.numRowsAffected();
        qDebug() << "  执行时间:" << elapsed << "毫秒";
        
        return false;
    }
    
    // 获取影响的行数
    int rowsAffected = query.numRowsAffected();
    
    // 调试信息：打印成功信息
    qDebug() << "[Sqlite::update] 执行成功!";
    qDebug() << "  影响行数:" << rowsAffected;
    qDebug() << "  执行时间:" << elapsed << "毫秒";
    
    // 如果没有行受影响，可能是WHERE条件没有匹配的记录
    if (rowsAffected == 0) {
        qDebug() << "[Sqlite::update] 警告: 没有记录被更新，可能是条件未匹配到任何记录";
    }

    return true;
}

bool Sqlite::deleteData(const QString &tableName, const QString &where)
{
    QString cmd = QString("DELETE FROM %1").arg(tableName);
    if (!where.isEmpty()) {
        cmd += " WHERE " + where;
    }

    return exec(cmd);
}

QMap<int, QVariantList> Sqlite::select(const QString &tableName, const QStringList &columns,
                                     const QString &where, const QString &orderBy, bool desc) const
{
    QReadLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        emitError(const_cast<Sqlite*>(this), "Database is not open");
        return QMap<int, QVariantList>();
    }

    QString columnList = columns.isEmpty() ? "*" : columns.join(", ");
    QString cmd = QString("SELECT %1 FROM %2").arg(columnList).arg(tableName);

    if (!where.isEmpty()) {
        cmd += " WHERE " + where;
    }

    if (!orderBy.isEmpty()) {
        cmd += QString(" ORDER BY %1 %2").arg(orderBy).arg(desc ? "DESC" : "ASC");
    }

    QSqlQuery query(m_db);
    if (!query.exec(cmd)) {
        emitError(const_cast<Sqlite*>(this), query.lastError().text());
        writeLog(query.lastError().text(), cmd);
        return QMap<int, QVariantList>();
    }

    QMap<int, QVariantList> dict;
    while (query.next()) {
        for (int i = 0; i < query.record().count(); ++i) {
            dict[i].append(query.value(i));
        }
    }

    return dict;
}

QString Sqlite::getLastError() const
{
    QReadLocker locker(&m_lock);
    return m_db.lastError().text();
}

bool Sqlite::exec(const QStringList &cmds)
{
    QWriteLocker locker(&m_lock);
    
    if (!m_db.isOpen()) {
        emit error("Database is not open");
        return false;
    }
    
    bool success = true;
    m_db.transaction();
    
    for (const QString &cmd : cmds) {
        QSqlQuery query(m_db);
        if (!query.exec(cmd)) {
            emit errorWithSql(query.lastError().text(), cmd);
            writeLog(query.lastError().text(), cmd);
            success = false;
            break;
        }
    }
    
    if (success) {
        m_db.commit();
    } else {
        m_db.rollback();
    }
    
    return success;
}

bool Sqlite::getExec(QMap<int, QVariantList> &dict, const QString &cmd) const
{
    QReadLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        const_cast<Sqlite*>(this)->error("Database is not open");
        return false;
    }

    QSqlQuery query(m_db);
    if (!query.exec(cmd)) {
        const_cast<Sqlite*>(this)->error(query.lastError().text());
        return false;
    }

    dict.clear();
    while (query.next()) {
        for (int i = 0; i < query.record().count(); ++i) {
            dict[i].append(query.value(i));
        }
    }

    return true;
}

bool Sqlite::getExec(QTableWidget *table, const QString &cmd) const
{
    QReadLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        const_cast<Sqlite*>(this)->error("Database is not open");
        return false;
    }

    QSqlQuery query(m_db);
    if (!query.exec(cmd)) {
        const_cast<Sqlite*>(this)->error(query.lastError().text());
        return false;
    }

    table->clear();
    table->setRowCount(0);
    table->setColumnCount(query.record().count());

    QStringList headers;
    for (int i = 0; i < query.record().count(); ++i) {
        headers << query.record().fieldName(i);
    }
    table->setHorizontalHeaderLabels(headers);

    int row = 0;
    while (query.next()) {
        table->insertRow(row);
        for (int col = 0; col < query.record().count(); ++col) {
            QTableWidgetItem *item = new QTableWidgetItem(query.value(col).toString());
            table->setItem(row, col, item);
        }
        ++row;
    }

    return true;
}

QVariant Sqlite::getExec(const QString &cmd, int column) const
{
    QReadLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        const_cast<Sqlite*>(this)->error("Database is not open");
        return QVariant();
    }

    QSqlQuery query(m_db);
    if (!query.exec(cmd)) {
        const_cast<Sqlite*>(this)->error(query.lastError().text());
        return QVariant();
    }

    if (query.next()) {
        return query.value(column);
    }

    return QVariant();
}

bool Sqlite::createTable(const QString &tableName, const QMap<QString, QString> &columns,
                        const QString &primaryKey, bool ifNotExists)
{
    if (columns.isEmpty()) {
        emit error("No columns specified for table");
        return false;
    }

    QStringList columnDefs;
    for (auto it = columns.begin(); it != columns.end(); ++it) {
        QString def = QString("%1 %2").arg(it.key()).arg(it.value());
        if (it.key() == primaryKey) {
            def += " PRIMARY KEY";
        }
        columnDefs << def;
    }

    QString cmd = QString("CREATE TABLE %1%2 (%3)")
        .arg(ifNotExists ? "IF NOT EXISTS " : "")
        .arg(tableName)
        .arg(columnDefs.join(", "));

    return exec(cmd);
}

bool Sqlite::createTable(const QString &tableName, const QStringList &columnNames,
                        const QVector<DataType> &types, const QVector<int> &primaryKeys,
                        bool ifNotExists)
{
    if (columnNames.size() != types.size()) {
        emit error("Column names and types size mismatch");
        return false;
    }

    QStringList columnDefs;
    for (int i = 0; i < columnNames.size(); ++i) {
        QString def = QString("%1 %2").arg(columnNames[i]).arg(dataTypeToString(types[i]));
        if (primaryKeys.contains(i)) {
            def += " PRIMARY KEY";
        }
        columnDefs << def;
    }

    QString cmd = QString("CREATE TABLE %1%2 (%3)")
        .arg(ifNotExists ? "IF NOT EXISTS " : "")
        .arg(tableName)
        .arg(columnDefs.join(", "));

    return exec(cmd);
}

bool Sqlite::renameTable(const QString &oldName, const QString &newName)
{
    QString cmd = QString("ALTER TABLE %1 RENAME TO %2")
        .arg(oldName)
        .arg(newName);

    return exec(cmd);
}

bool Sqlite::addColumn(const QString &tableName, const QString &columnName,
                      const QString &columnType, const QString &defaultValue)
{
    QString cmd = QString("ALTER TABLE %1 ADD COLUMN %2 %3")
        .arg(tableName)
        .arg(columnName)
        .arg(columnType);

    if (!defaultValue.isEmpty()) {
        cmd += QString(" DEFAULT %1").arg(defaultValue);
    }

    return exec(cmd);
}

bool Sqlite::dropColumn(const QString &tableName, const QString &columnName)
{
    // SQLite doesn't support DROP COLUMN directly
    // We need to create a new table without the column and copy the data
    QStringList columns = getColumnNames(tableName);
    if (columns.isEmpty()) {
        return false;
    }

    columns.removeOne(columnName);
    if (columns.isEmpty()) {
        return false;
    }

    QString tempTable = tableName + "_temp";
    QString columnList = columns.join(", ");

    // Create new table
    QString createCmd = QString("CREATE TABLE %1 AS SELECT %2 FROM %3")
        .arg(tempTable)
        .arg(columnList)
        .arg(tableName);

    // Drop old table
    QString dropCmd = QString("DROP TABLE %1").arg(tableName);

    // Rename new table
    QString renameCmd = QString("ALTER TABLE %1 RENAME TO %2")
        .arg(tempTable)
        .arg(tableName);

    return exec(QStringList() << createCmd << dropCmd << renameCmd);
}

bool Sqlite::renameColumn(const QString &tableName, const QVector<int> &columns,
                         const QStringList &newNames)
{
    QWriteLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        emit error("Database is not open");
        return false;
    }

    if (columns.size() != newNames.size()) {
        emit error("Number of columns and new names must match");
        return false;
    }

    QStringList oldNames = getColumnNames(tableName);
    if (oldNames.isEmpty()) {
        return false;
    }

    for (int i = 0; i < columns.size(); ++i) {
        if (columns[i] < 0 || columns[i] >= oldNames.size()) {
            emit error("Invalid column index");
            return false;
        }
    }

    QStringList columnDefs;
    for (int i = 0; i < oldNames.size(); ++i) {
        QString newName = oldNames[i];
        int idx = columns.indexOf(i);
        if (idx != -1) {
            newName = newNames[idx];
        }
        columnDefs << QString("%1 %2").arg(newName).arg(getColumnType(tableName, oldNames[i]));
    }

    QString tempTable = tableName + "_temp";
    QString createCmd = QString("CREATE TABLE %1 (%2)")
        .arg(tempTable)
        .arg(columnDefs.join(", "));

    QString copyCmd = QString("INSERT INTO %1 SELECT * FROM %2")
        .arg(tempTable)
        .arg(tableName);

    QString dropCmd = QString("DROP TABLE %1").arg(tableName);
    QString renameCmd = QString("ALTER TABLE %1 RENAME TO %2")
        .arg(tempTable)
        .arg(tableName);

    return exec(QStringList() << createCmd << copyCmd << dropCmd << renameCmd);
}

bool Sqlite::renameColumn(const QString &tableName, const QStringList &oldNames,
                         const QStringList &newNames)
{
    QWriteLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        emit error("Database is not open");
        return false;
    }

    if (oldNames.size() != newNames.size()) {
        emit error("Number of old names and new names must match");
        return false;
    }

    QStringList allColumns = getColumnNames(tableName);
    if (allColumns.isEmpty()) {
        return false;
    }

    for (const QString &oldName : oldNames) {
        if (!allColumns.contains(oldName)) {
            emit error(QString("Column %1 not found").arg(oldName));
            return false;
        }
    }

    QStringList columnDefs;
    for (const QString &column : allColumns) {
        QString newName = column;
        int idx = oldNames.indexOf(column);
        if (idx != -1) {
            newName = newNames[idx];
        }
        columnDefs << QString("%1 %2").arg(newName).arg(getColumnType(tableName, column));
    }

    QString tempTable = tableName + "_temp";
    QString createCmd = QString("CREATE TABLE %1 (%2)")
        .arg(tempTable)
        .arg(columnDefs.join(", "));

    QString copyCmd = QString("INSERT INTO %1 SELECT * FROM %2")
        .arg(tempTable)
        .arg(tableName);

    QString dropCmd = QString("DROP TABLE %1").arg(tableName);
    QString renameCmd = QString("ALTER TABLE %1 RENAME TO %2")
        .arg(tempTable)
        .arg(tableName);

    return exec(QStringList() << createCmd << copyCmd << dropCmd << renameCmd);
}

bool Sqlite::modifyColumn(const QString &tableName, const QString &columnName,
                         const QString &newType, const QString &defaultValue)
{
    QWriteLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        emit error("Database is not open");
        return false;
    }

    // SQLite doesn't support MODIFY COLUMN directly
    // We need to create a new table with modified column and copy the data
    QStringList columns = getColumnNames(tableName);
    if (columns.isEmpty()) {
        return false;
    }

    QStringList columnTypes;
    for (const QString &column : columns) {
        if (column == columnName) {
            columnTypes << newType;
        } else {
            columnTypes << getColumnType(tableName, column);
        }
    }

    QString tempTable = tableName + "_temp";
    QString columnList = columns.join(", ");

    // Create new table with modified column
    QStringList columnDefs;
    for (int i = 0; i < columns.size(); ++i) {
        QString def = QString("%1 %2").arg(columns[i]).arg(columnTypes[i]);
        if (columns[i] == columnName && !defaultValue.isEmpty()) {
            def += QString(" DEFAULT %1").arg(defaultValue);
        }
        columnDefs << def;
    }

    QString createCmd = QString("CREATE TABLE %1 (%2)")
        .arg(tempTable)
        .arg(columnDefs.join(", "));

    // Copy data
    QString copyCmd = QString("INSERT INTO %1 SELECT * FROM %2")
        .arg(tempTable)
        .arg(tableName);

    // Drop old table
    QString dropCmd = QString("DROP TABLE %1").arg(tableName);

    // Rename new table
    QString renameCmd = QString("ALTER TABLE %1 RENAME TO %2")
        .arg(tempTable)
        .arg(tableName);

    return exec(QStringList() << createCmd << copyCmd << dropCmd << renameCmd);
}

QStringList Sqlite::getColumnNames(const QString &tableName) const
{
    QReadLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        const_cast<Sqlite*>(this)->error("Database is not open");
        return QStringList();
    }

    QStringList columns;
    QSqlQuery query(m_db);
    query.prepare("PRAGMA table_info(" + tableName + ")");
    
    if (!query.exec()) {
        const_cast<Sqlite*>(this)->error(query.lastError().text());
        return QStringList();
    }

    while (query.next()) {
        columns << query.value(1).toString();
    }
    return columns;
}

QString Sqlite::getColumnType(const QString &tableName, const QString &columnName) const
{
    QReadLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        const_cast<Sqlite*>(this)->error("Database is not open");
        return QString();
    }

    QSqlQuery query(m_db);
    query.prepare("PRAGMA table_info(" + tableName + ")");
    
    if (!query.exec()) {
        const_cast<Sqlite*>(this)->error(query.lastError().text());
        return QString();
    }

    while (query.next()) {
        if (query.value(1).toString() == columnName) {
            return query.value(2).toString();
        }
    }
    return QString();
}

bool Sqlite::addPrimaryKey(const QString &tableName, const QString &columnName)
{
    QWriteLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        emit error("Database is not open");
        return false;
    }

    QStringList columns = getColumnNames(tableName);
    if (!columns.contains(columnName)) {
        emit error(QString("Column %1 not found").arg(columnName));
        return false;
    }

    QStringList columnDefs;
    for (const QString &column : columns) {
        QString def = QString("%1 %2").arg(column).arg(getColumnType(tableName, column));
        if (column == columnName) {
            def += " PRIMARY KEY";
        }
        columnDefs << def;
    }

    QString tempTable = tableName + "_temp";
    QString createCmd = QString("CREATE TABLE %1 (%2)")
        .arg(tempTable)
        .arg(columnDefs.join(", "));

    QString copyCmd = QString("INSERT INTO %1 SELECT * FROM %2")
        .arg(tempTable)
        .arg(tableName);

    QString dropCmd = QString("DROP TABLE %1").arg(tableName);
    QString renameCmd = QString("ALTER TABLE %1 RENAME TO %2")
        .arg(tempTable)
        .arg(tableName);

    return exec(QStringList() << createCmd << copyCmd << dropCmd << renameCmd);
}

bool Sqlite::dropPrimaryKey(const QString &tableName)
{
    QWriteLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        emit error("Database is not open");
        return false;
    }

    QStringList columns = getColumnNames(tableName);
    if (columns.isEmpty()) {
        return false;
    }

    QStringList columnDefs;
    for (const QString &column : columns) {
        columnDefs << QString("%1 %2").arg(column).arg(getColumnType(tableName, column));
    }

    QString tempTable = tableName + "_temp";
    QString createCmd = QString("CREATE TABLE %1 (%2)")
        .arg(tempTable)
        .arg(columnDefs.join(", "));

    QString copyCmd = QString("INSERT INTO %1 SELECT * FROM %2")
        .arg(tempTable)
        .arg(tableName);

    QString dropCmd = QString("DROP TABLE %1").arg(tableName);
    QString renameCmd = QString("ALTER TABLE %1 RENAME TO %2")
        .arg(tempTable)
        .arg(tableName);

    return exec(QStringList() << createCmd << copyCmd << dropCmd << renameCmd);
}

bool Sqlite::copyTable(const QString &newTableName, const QString &oldTableName)
{
    if (!copyTableHead(newTableName, oldTableName)) {
        return false;
    }
    return copyTableData(newTableName, oldTableName);
}

bool Sqlite::copyTableHead(const QString &newTableName, const QString &oldTableName)
{
    QMap<int, QVariantList> head = getTableHead(oldTableName);
    if (head.isEmpty()) {
        return false;
    }
    
    QStringList columns;
    QVector<DataType> types;
    QVector<int> primaryKeys;
    
    for (int i = 0; i < head.size(); ++i) {
        columns << head[i][0].toString();
        types << static_cast<DataType>(head[i][1].toInt());
        if (head[i][2].toBool()) {
            primaryKeys << i;
        }
    }
    
    return createTable(newTableName, columns, types, primaryKeys);
}

bool Sqlite::copyTableData(const QString &newTableName, const QString &oldTableName)
{
    return exec(QString("INSERT INTO %1 SELECT * FROM %2")
               .arg(newTableName)
               .arg(oldTableName));
}

QMap<int, QVariantList> Sqlite::getTableHead(const QString &tableName) const
{
    QReadLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        const_cast<Sqlite*>(this)->error("Database is not open");
        return QMap<int, QVariantList>();
    }

    QMap<int, QVariantList> head;
    QSqlQuery query(m_db);
    query.prepare("PRAGMA table_info(" + tableName + ")");
    
    if (!query.exec()) {
        const_cast<Sqlite*>(this)->error(query.lastError().text());
        return QMap<int, QVariantList>();
    }

    int i = 0;
    while (query.next()) {
        QVariantList info;
        info << query.value(1)  // name
             << query.value(2)  // type
             << query.value(3)  // notnull
             << query.value(4)  // dflt_value
             << query.value(5); // pk
        head[i++] = info;
    }
    return head;
}

QString Sqlite::dataTypeToString(DataType type) const
{
    switch (type) {
        case DataType::TEXT: return "TEXT";
        case DataType::INTEGER: return "INTEGER";
        case DataType::REAL: return "REAL";
        case DataType::BLOB: return "BLOB";
        case DataType::NULL_TYPE: return "NULL";
        case DataType::DATE: return "DATE";
        case DataType::TIME: return "TIME";
        case DataType::DATETIME: return "DATETIME";
        default: return "TEXT";
    }
}

QString Sqlite::limitStyleToString(LimitStyle style) const
{
    switch (style) {
        case LimitStyle::LIKE: return "LIKE";
        case LimitStyle::LIMIT_COUNT: return "LIMIT";
        case LimitStyle::MIN: return ">";
        case LimitStyle::MINEQU: return ">=";
        case LimitStyle::MAX: return "<";
        case LimitStyle::MAXEQU: return "<=";
        case LimitStyle::MINMAX: return "BETWEEN";
        case LimitStyle::MINEQUMAX: return "BETWEEN";
        case LimitStyle::MINMAXEQU: return "BETWEEN";
        case LimitStyle::MINEQUMAXEQU: return "BETWEEN";
        case LimitStyle::NOEQU: return "!=";
        case LimitStyle::EQU: return "=";
        case LimitStyle::ASC: return "ASC";
        case LimitStyle::DESC: return "DESC";
        case LimitStyle::COLUMN: return "COLUMN";
        default: return "=";
    }
}

QString Sqlite::buildWhereClause(const QVector<LimitStruct> &limits) const
{
    QStringList conditions;
    for (const LimitStruct &limit : limits) {
        QString condition;
        switch (limit.style) {
            case LimitStyle::LIKE:
                condition = QString("column%1 LIKE ?").arg(limit.column);
                break;
            case LimitStyle::MIN:
            case LimitStyle::MINEQU:
            case LimitStyle::MAX:
            case LimitStyle::MAXEQU:
            case LimitStyle::NOEQU:
            case LimitStyle::EQU:
                condition = QString("column%1 %2 ?").arg(limit.column)
                    .arg(limitStyleToString(limit.style));
                break;
            case LimitStyle::MINMAX:
            case LimitStyle::MINEQUMAX:
            case LimitStyle::MINMAXEQU:
            case LimitStyle::MINEQUMAXEQU:
                if (limit.values.size() >= 2) {
                    condition = QString("column%1 BETWEEN ? AND ?").arg(limit.column);
                }
                break;
            default:
                break;
        }
        if (!condition.isEmpty()) {
            conditions << condition;
        }
    }
    return conditions.join(" AND ");
}

void Sqlite::writeLog(const QString &error, const QString &sqlText) const
{
    if (m_logFileName.isEmpty()) {
        return;
    }
    
    QFile file(m_logFileName);
    if (file.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream stream(&file);
        stream << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss") << " - ";
        stream << "Error: " << error;
        if (!sqlText.isEmpty()) {
            stream << " SQL: " << sqlText;
        }
        stream << "\n";
        file.close();
    }
}

void Sqlite::setLogFile(const QString &fileName)
{
    m_logFileName = fileName;
}

QString Sqlite::version() const
{
    QSqlQuery query = execQuery("SELECT sqlite_version()");
    if (query.next()) {
        return query.value(0).toString();
    }
    return QString();
}

bool Sqlite::isNumber(const QString &type) const
{
    return type.toUpper() == "INTEGER" || 
           type.toUpper() == "REAL" || 
           type.toUpper() == "FLOAT";
}

bool Sqlite::addColumn(const QString &tableName, const QString &columnName, DataType type)
{
    return exec(QString("ALTER TABLE %1 ADD COLUMN %2 %3")
               .arg(tableName)
               .arg(columnName)
               .arg(dataTypeToString(type)));
}

bool Sqlite::addColumn(const QString &tableName, const QStringList &columnNames, const QVector<DataType> &types)
{
    if (columnNames.isEmpty()) {
        return false;
    }
    
    if (types.isEmpty()) {
        for (const QString &columnName : columnNames) {
            if (!addColumn(tableName, columnName, DataType::TEXT)) {
                return false;
            }
        }
        return true;
    }
    
    if (columnNames.size() != types.size()) {
        emit error("Column names and types size mismatch");
        return false;
    }
    
    for (int i = 0; i < columnNames.size(); ++i) {
        if (!addColumn(tableName, columnNames[i], types[i])) {
            return false;
        }
    }
    
    return true;
}

bool Sqlite::deleteColumn(const QString &tableName, int column)
{
    QWriteLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        emit error("Database is not open");
        return false;
    }

    QStringList columns = getColumnNames(tableName);
    if (column < 0 || column >= columns.size()) {
        emit error("Invalid column index");
        return false;
    }

    columns.removeAt(column);
    QString columnList = columns.join(", ");

    QString tempTable = tableName + "_temp";
    QString createCmd = QString("CREATE TABLE %1 AS SELECT %2 FROM %3")
        .arg(tempTable)
        .arg(columnList)
        .arg(tableName);

    QString dropCmd = QString("DROP TABLE %1").arg(tableName);
    QString renameCmd = QString("ALTER TABLE %1 RENAME TO %2")
        .arg(tempTable)
        .arg(tableName);

    return exec(QStringList() << createCmd << dropCmd << renameCmd);
}

bool Sqlite::deleteColumn(const QString &tableName, const QVector<int> &columns)
{
    QWriteLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        emit error("Database is not open");
        return false;
    }

    QStringList allColumns = getColumnNames(tableName);
    QVector<int> sortedColumns = columns;
    std::sort(sortedColumns.begin(), sortedColumns.end(), std::greater<int>());

    for (int column : sortedColumns) {
        if (column < 0 || column >= allColumns.size()) {
            emit error("Invalid column index");
            return false;
        }
        allColumns.removeAt(column);
    }

    QString columnList = allColumns.join(", ");
    QString tempTable = tableName + "_temp";
    QString createCmd = QString("CREATE TABLE %1 AS SELECT %2 FROM %3")
        .arg(tempTable)
        .arg(columnList)
        .arg(tableName);

    QString dropCmd = QString("DROP TABLE %1").arg(tableName);
    QString renameCmd = QString("ALTER TABLE %1 RENAME TO %2")
        .arg(tempTable)
        .arg(tableName);

    return exec(QStringList() << createCmd << dropCmd << renameCmd);
}

bool Sqlite::deleteColumn(const QString &tableName, const QString &columnName)
{
    QWriteLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        emit error("Database is not open");
        return false;
    }

    QStringList columns = getColumnNames(tableName);
    int index = columns.indexOf(columnName);
    if (index == -1) {
        emit error(QString("Column %1 not found").arg(columnName));
        return false;
    }

    return deleteColumn(tableName, index);
}

bool Sqlite::deleteColumn(const QString &tableName, const QStringList &columnNames)
{
    QWriteLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        emit error("Database is not open");
        return false;
    }

    QStringList allColumns = getColumnNames(tableName);
    for (const QString &columnName : columnNames) {
        int index = allColumns.indexOf(columnName);
        if (index == -1) {
            emit error(QString("Column %1 not found").arg(columnName));
            return false;
        }
        allColumns.removeAt(index);
    }

    QString columnList = allColumns.join(", ");
    QString tempTable = tableName + "_temp";
    QString createCmd = QString("CREATE TABLE %1 AS SELECT %2 FROM %3")
        .arg(tempTable)
        .arg(columnList)
        .arg(tableName);

    QString dropCmd = QString("DROP TABLE %1").arg(tableName);
    QString renameCmd = QString("ALTER TABLE %1 RENAME TO %2")
        .arg(tempTable)
        .arg(tableName);

    return exec(QStringList() << createCmd << dropCmd << renameCmd);
}

bool Sqlite::resetColumn(const QString &tableName, const QStringList &columnNames)
{
    QString tempTable = tableName + "_temp";
    
    // 创建临时表
    QMap<int, QVariantList> head = getTableHead(tableName);
    if (head.isEmpty()) {
        return false;
    }
    
    QStringList columns;
    QVector<DataType> types;
    QVector<int> primaryKeys;
    
    for (int i = 0; i < head.size(); ++i) {
        if (columnNames.contains(head[i][0].toString())) {
            columns << head[i][0].toString();
            types << static_cast<DataType>(head[i][1].toInt());
            if (head[i][2].toBool()) {
                primaryKeys << columns.size() - 1;
            }
        }
    }
    
    if (!createTable(tempTable, columns, types, primaryKeys)) {
        return false;
    }
    
    // 复制数据
    QString columnList = columns.join(", ");
    if (!exec(QString("INSERT INTO %1 (%2) SELECT %2 FROM %3")
             .arg(tempTable)
             .arg(columnList)
             .arg(tableName))) {
        dropTable(tempTable);
        return false;
    }
    
    // 删除原表
    if (!dropTable(tableName)) {
        dropTable(tempTable);
        return false;
    }
    
    // 重命名临时表
    return renameTable(tableName, tempTable);
}

bool Sqlite::resetColumn(const QString &tableName, int column1, int column2)
{
    QMap<int, QVariantList> head = getTableHead(tableName);
    if (head.isEmpty() || !head.contains(column1) || !head.contains(column2)) {
        return false;
    }
    
    QStringList columnNames;
    for (int i = 0; i < head.size(); ++i) {
        if (i == column1) {
            columnNames << head[column2][0].toString();
        } else if (i == column2) {
            columnNames << head[column1][0].toString();
        } else {
            columnNames << head[i][0].toString();
        }
    }
    
    return resetColumn(tableName, columnNames);
}

bool Sqlite::createView(const QString &viewName, const QString &selectStatement, bool ifNotExists)
{
    QWriteLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        emit error("Database is not open");
        return false;
    }

    QString cmd = QString("CREATE %1VIEW %2 AS %3")
        .arg(ifNotExists ? "OR REPLACE " : "")
        .arg(viewName)
        .arg(selectStatement);

    return exec(cmd);
}

bool Sqlite::createView(const QString &viewName, const QString &tableName,
                       const QStringList &columns, const QString &whereClause,
                       const QString &groupBy, const QString &having,
                       const QString &orderBy, bool desc, bool ifNotExists)
{
    QWriteLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        emit error("Database is not open");
        return false;
    }

    QString columnList = columns.isEmpty() ? "*" : columns.join(", ");
    QString cmd = QString("SELECT %1 FROM %2").arg(columnList).arg(tableName);

    if (!whereClause.isEmpty()) {
        cmd += " WHERE " + whereClause;
    }

    if (!groupBy.isEmpty()) {
        cmd += " GROUP BY " + groupBy;
    }

    if (!having.isEmpty()) {
        cmd += " HAVING " + having;
    }

    if (!orderBy.isEmpty()) {
        cmd += QString(" ORDER BY %1 %2").arg(orderBy).arg(desc ? "DESC" : "ASC");
    }

    return createView(viewName, cmd, ifNotExists);
}

bool Sqlite::dropView(const QString &viewName, bool ifExists)
{
    QWriteLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        emit error("Database is not open");
        return false;
    }

    QString cmd = QString("DROP VIEW %1%2")
        .arg(ifExists ? "IF EXISTS " : "")
        .arg(viewName);

    return exec(cmd);
}

bool Sqlite::renameView(const QString &oldName, const QString &newName)
{
    QWriteLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        emit error("Database is not open");
        return false;
    }

    QString cmd = QString("ALTER VIEW %1 RENAME TO %2")
        .arg(oldName)
        .arg(newName);

    return exec(cmd);
}

bool Sqlite::alterView(const QString &viewName, const QString &selectCmd)
{
    QWriteLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        emit error("Database is not open");
        return false;
    }

    QString cmd = QString("CREATE OR REPLACE VIEW %1 AS %2")
        .arg(viewName)
        .arg(selectCmd);

    return exec(cmd);
}

bool Sqlite::copyView(const QString &sourceName, const QString &targetName)
{
    QWriteLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        emit error("Database is not open");
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare("SELECT sql FROM sqlite_master WHERE type='view' AND name=?");
    query.addBindValue(sourceName);
    
    if (!query.exec() || !query.next()) {
        emit error(query.lastError().text());
        return false;
    }

    QString sql = query.value(0).toString();
    sql.replace(sourceName, targetName);

    return exec(sql);
}

bool Sqlite::refreshView(const QString &viewName)
{
    QWriteLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        emit error("Database is not open");
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare("SELECT sql FROM sqlite_master WHERE type='view' AND name=?");
    query.addBindValue(viewName);
    
    if (!query.exec() || !query.next()) {
        emit error(query.lastError().text());
        return false;
    }

    QString sql = query.value(0).toString();
    return exec(sql);
}

QStringList Sqlite::getViewColumns(const QString &viewName) const
{
    QReadLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        const_cast<Sqlite*>(this)->error("Database is not open");
        return QStringList();
    }

    QStringList columns;
    QSqlQuery query(m_db);
    query.prepare("PRAGMA table_info(" + viewName + ")");
    
    if (!query.exec()) {
        const_cast<Sqlite*>(this)->error(query.lastError().text());
        return QStringList();
    }

    while (query.next()) {
        columns << query.value(1).toString();
    }
    return columns;
}

QMap<QString, QString> Sqlite::getViewColumnTypes(const QString &viewName) const
{
    QReadLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        const_cast<Sqlite*>(this)->error("Database is not open");
        return QMap<QString, QString>();
    }

    QMap<QString, QString> columnTypes;
    QSqlQuery query(m_db);
    query.prepare("PRAGMA table_info(" + viewName + ")");
    
    if (!query.exec()) {
        const_cast<Sqlite*>(this)->error(query.lastError().text());
        return QMap<QString, QString>();
    }

    while (query.next()) {
        columnTypes[query.value(1).toString()] = query.value(2).toString();
    }
    return columnTypes;
}

bool Sqlite::isView(const QString &name) const
{
    QReadLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        const_cast<Sqlite*>(this)->error("Database is not open");
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare("SELECT type FROM sqlite_master WHERE name=?");
    query.addBindValue(name);
    
    if (!query.exec()) {
        const_cast<Sqlite*>(this)->error(query.lastError().text());
        return false;
    }

    return query.next() && query.value(0).toString() == "view";
}

bool Sqlite::deleteData(const QString &tableName, const QVector<LimitStruct> &limits)
{
    QString whereClause = buildWhereClause(limits);
    QString cmd = QString("DELETE FROM %1").arg(tableName);
    
    if (!whereClause.isEmpty()) {
        cmd += " WHERE " + whereClause;
    }
    
    QSqlQuery query(m_db);
    query.prepare(cmd);
    
    for (const LimitStruct &limit : limits) {
        for (const QVariant &value : limit.values) {
            query.addBindValue(value);
        }
    }
    
    if (!query.exec()) {
        emit error(query.lastError().text());
        writeLog(query.lastError().text(), cmd);
        return false;
    }
    
    return true;
}

bool Sqlite::select(QTableWidget *table, const QString &tableName,
                   const QStringList &columns, const QVector<LimitStruct> &limits,
                   const QString &orderBy, bool desc) const
{
    QReadLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        emitError(const_cast<Sqlite*>(this), "Database is not open");
        return false;
    }

    QString columnList = columns.isEmpty() ? "*" : columns.join(", ");
    QString whereClause = buildWhereClause(limits);
    
    QString cmd = QString("SELECT %1 FROM %2").arg(columnList).arg(tableName);
    
    if (!whereClause.isEmpty()) {
        cmd += " WHERE " + whereClause;
    }
    
    if (!orderBy.isEmpty()) {
        cmd += QString(" ORDER BY %1 %2").arg(orderBy).arg(desc ? "DESC" : "ASC");
    }
    
    QSqlQuery query(m_db);
    query.prepare(cmd);
    
    for (const LimitStruct &limit : limits) {
        for (const QVariant &value : limit.values) {
            query.addBindValue(value);
        }
    }
    
    if (!query.exec()) {
        emitError(const_cast<Sqlite*>(this), query.lastError().text());
        writeLog(query.lastError().text(), cmd);
        return false;
    }
    
    table->clear();
    table->setRowCount(0);
    table->setColumnCount(query.record().count());
    
    QStringList headers;
    for (int i = 0; i < query.record().count(); ++i) {
        headers << query.record().fieldName(i);
    }
    table->setHorizontalHeaderLabels(headers);
    
    int row = 0;
    while (query.next()) {
        table->insertRow(row);
        for (int col = 0; col < query.record().count(); ++col) {
            QTableWidgetItem *item = new QTableWidgetItem(query.value(col).toString());
            table->setItem(row, col, item);
        }
        ++row;
    }
    
    return true;
}

QVariant Sqlite::select(const QString &tableName, const QString &column,
                       const QVector<LimitStruct> &limits, const QString &orderBy,
                       bool desc) const
{
    QMap<int, QVariantList> dict = select(tableName, QStringList() << column, QString(), orderBy, desc);
    return dict.isEmpty() ? QVariant() : dict[0].first();
}

bool Sqlite::createIndex(const QString &tableName, const QString &indexName,
                        const QStringList &columns, bool unique, bool ifNotExists)
{
    if (columns.isEmpty()) {
        emit error("No columns specified for index");
        return false;
    }

    QString cmd = QString("CREATE %1INDEX %2%3 ON %4 (%5)")
        .arg(unique ? "UNIQUE " : "")
        .arg(ifNotExists ? "IF NOT EXISTS " : "")
        .arg(indexName)
        .arg(tableName)
        .arg(columns.join(", "));

    return exec(cmd);
}

bool Sqlite::createIndex(const QString &tableName, const QString &indexName,
                        const QString &column, bool unique, bool ifNotExists)
{
    return createIndex(tableName, indexName, QStringList() << column, unique, ifNotExists);
}

bool Sqlite::createIndex(const QString &tableName, const QString &indexName,
                        const QVector<int> &columns, bool unique, bool ifNotExists)
{
    QStringList columnNames = getColumnNames(tableName);
    if (columnNames.isEmpty()) {
        return false;
    }

    QStringList selectedColumns;
    for (int column : columns) {
        if (column >= 0 && column < columnNames.size()) {
            selectedColumns << columnNames[column];
        }
    }

    if (selectedColumns.isEmpty()) {
        emit error("No valid columns specified for index");
        return false;
    }

    return createIndex(tableName, indexName, selectedColumns, unique, ifNotExists);
}

bool Sqlite::dropIndex(const QString &indexName, bool ifExists)
{
    QString cmd = QString("DROP INDEX %1%2")
        .arg(ifExists ? "IF EXISTS " : "")
        .arg(indexName);

    return exec(cmd);
}

bool Sqlite::renameIndex(const QString &oldName, const QString &newName)
{
    // SQLite doesn't support RENAME INDEX directly
    // We need to get the index info, drop it, and recreate it
    QMap<QString, QStringList> indexInfo = getIndexInfo(oldName);
    if (indexInfo.isEmpty()) {
        return false;
    }

    QString tableName = indexInfo.keys().first();
    QStringList columns = indexInfo.values().first();
    bool isUnique = isIndexUnique(oldName);

    if (!dropIndex(oldName)) {
        return false;
    }

    return createIndex(tableName, newName, columns, isUnique);
}

bool Sqlite::indexExists(const QString &indexName) const
{
    QReadLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        const_cast<Sqlite*>(this)->error("Database is not open");
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare("SELECT name FROM sqlite_master WHERE type='index' AND name=?");
    query.addBindValue(indexName);
    
    if (!query.exec()) {
        const_cast<Sqlite*>(this)->error(query.lastError().text());
        return false;
    }

    return query.next();
}

QStringList Sqlite::getIndexNames(const QString &tableName) const
{
    QReadLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        const_cast<Sqlite*>(this)->error("Database is not open");
        return QStringList();
    }

    QStringList indexes;
    QSqlQuery query(m_db);
    query.prepare("SELECT name FROM sqlite_master WHERE type='index' AND tbl_name=?");
    query.addBindValue(tableName);
    
    if (!query.exec()) {
        const_cast<Sqlite*>(this)->error(query.lastError().text());
        return QStringList();
    }

    while (query.next()) {
        indexes << query.value(0).toString();
    }
    return indexes;
}

QMap<QString, QStringList> Sqlite::getIndexInfo(const QString &indexName) const
{
    QReadLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        const_cast<Sqlite*>(this)->error("Database is not open");
        return QMap<QString, QStringList>();
    }

    QMap<QString, QStringList> indexInfo;
    QSqlQuery query(m_db);
    query.prepare("SELECT tbl_name, sql FROM sqlite_master WHERE type='index' AND name=?");
    query.addBindValue(indexName);
    
    if (!query.exec()) {
        const_cast<Sqlite*>(this)->error(query.lastError().text());
        return QMap<QString, QStringList>();
    }

    if (query.next()) {
        QString tableName = query.value(0).toString();
        QString sql = query.value(1).toString();
        
        // Extract columns from SQL
        int start = sql.indexOf("(") + 1;
        int end = sql.lastIndexOf(")");
        if (start > 0 && end > start) {
            QString columnList = sql.mid(start, end - start);
            QStringList columns = columnList.split(",", Qt::SkipEmptyParts);
            for (QString &column : columns) {
                column = column.trimmed();
            }
            indexInfo[tableName] = columns;
        }
    }
    return indexInfo;
}

bool Sqlite::isIndexUnique(const QString &indexName) const
{
    QReadLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        const_cast<Sqlite*>(this)->error("Database is not open");
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare("SELECT [unique] FROM sqlite_master WHERE type='index' AND name=?");
    query.addBindValue(indexName);
    
    if (!query.exec()) {
        const_cast<Sqlite*>(this)->error(query.lastError().text());
        return false;
    }

    if (query.next()) {
        return query.value(0).toInt() == 1;
    }

    return false;
}

bool Sqlite::reindex(const QString &indexName)
{
    QString cmd = QString("REINDEX %1").arg(indexName);
    return exec(cmd);
}

bool Sqlite::reindexTable(const QString &tableName)
{
    QString cmd = QString("REINDEX %1").arg(tableName);
    return exec(cmd);
}

bool Sqlite::reindexAll()
{
    return exec("REINDEX");
}

bool Sqlite::analyzeIndex(const QString &indexName)
{
    QString cmd = QString("ANALYZE %1").arg(indexName);
    return exec(cmd);
}

bool Sqlite::analyzeTable(const QString &tableName)
{
    QString cmd = QString("ANALYZE %1").arg(tableName);
    return exec(cmd);
}

bool Sqlite::analyzeAll()
{
    return exec("ANALYZE");
}

bool Sqlite::update(const QString &tableName, const QMap<QString, QVariant> &data,
                   const QMap<QString, QVariant> &limits)
{
    QWriteLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        emit error("Database is not open");
        return false;
    }

    if (data.isEmpty()) {
        emit error("No data to update");
        return false;
    }

    QStringList setClauses;
    QVariantList values;

    for (auto it = data.begin(); it != data.end(); ++it) {
        setClauses << QString("%1 = ?").arg(it.key());
        values << it.value();
    }

    // Build WHERE clause
    QStringList whereClauses;
    for (auto it = limits.constBegin(); it != limits.constEnd(); ++it) {
        whereClauses.append(QString("%1 = ?").arg(it.key()));
        values.append(it.value());
    }

    // Construct SQL command
    QString cmd = QString("UPDATE %1 SET %2").arg(tableName).arg(setClauses.join(", "));
    if (!whereClauses.isEmpty()) {
        cmd += " WHERE " + whereClauses.join(" AND ");
    }

    QSqlQuery query(m_db);
    query.prepare(cmd);

    for (const QVariant &value : values) {
        query.addBindValue(value);
    }

    if (!query.exec()) {
        emit error(query.lastError().text());
        writeLog(query.lastError().text(), cmd);
        return false;
    }

    return true;
}

bool Sqlite::deleteData(const QString &tableName, const QMap<QString, QVariant> &limits)
{
    QWriteLocker locker(&m_lock);
    if (!m_db.isOpen()) {
        emit error("Database is not open");
        return false;
    }

    // Build WHERE clause
    QStringList whereClauses;
    QVariantList values;
    
    for (auto it = limits.constBegin(); it != limits.constEnd(); ++it) {
        whereClauses.append(QString("%1 = ?").arg(it.key()));
        values.append(it.value());
    }

    // Construct SQL command
    QString cmd = QString("DELETE FROM %1").arg(tableName);
    if (!whereClauses.isEmpty()) {
        cmd += " WHERE " + whereClauses.join(" AND ");
    }

    QSqlQuery query(m_db);
    query.prepare(cmd);

    for (const QVariant &value : values) {
        query.addBindValue(value);
    }

    if (!query.exec()) {
        emit error(query.lastError().text());
        writeLog(query.lastError().text(), cmd);
        return false;
    }

    return true;
}
