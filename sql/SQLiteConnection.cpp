#include "SQLiteConnection.h"

SQLiteConnection::SQLiteConnection(const QString& dbFileName, const QString& connectionName, QObject* parent)
    : QObject(parent)
    , m_dbFileName(dbFileName)
    , m_connectionName(connectionName)
{
}

SQLiteConnection::~SQLiteConnection()
{
    close();
}

bool SQLiteConnection::open()
{
    QMutexLocker locker(&mutex);
    
    if (db.isOpen()) {
        return true;
    }
    
    // 确保数据目录存在
    QDir dataDir("./data");
    if (!dataDir.exists()) {
        if (!dataDir.mkpath(".")) {
            m_lastError = "无法创建数据目录";
            return false;
        }
    }
    
    // 创建数据库连接
    db = QSqlDatabase::addDatabase("QSQLITE", m_connectionName);
    db.setDatabaseName(dataDir.absoluteFilePath(m_dbFileName));
    
    // 设置一些SQLite连接选项
    db.setConnectOptions("QSQLITE_BUSY_TIMEOUT=5000");
    
    if (!db.open()) {
        m_lastError = db.lastError().text();
        qDebug() << "数据库连接打开失败:" << m_lastError;
        return false;
    }
    
    qDebug() << "数据库连接已打开:" << m_dbFileName;
    return true;
}

void SQLiteConnection::close()
{
    QMutexLocker locker(&mutex);
    
    if (db.isOpen()) {
        db.close();
    }
    
    if (QSqlDatabase::contains(m_connectionName)) {
        QSqlDatabase::removeDatabase(m_connectionName);
    }
}

bool SQLiteConnection::isOpen() const
{
    QMutexLocker locker(&mutex);
    return db.isOpen();
}

QString SQLiteConnection::lastError() const
{
    return m_lastError;
}

bool SQLiteConnection::execute(const QString& sql)
{
    QMutexLocker locker(&mutex);
    
    if (!isOpen() && !open()) {
        return false;
    }
    
    QSqlQuery query(db);
    if (!query.exec(sql)) {
        m_lastError = query.lastError().text();
        return false;
    }
    
    return true;
}

bool SQLiteConnection::ensureTableExists(const QString& tableName, const QString& createSql)
{
    QMutexLocker locker(&mutex);
    
    if (!isOpen() && !open()) {
        return false;
    }
    
    // 检查表是否存在
    QSqlQuery query(db);
    query.prepare("SELECT name FROM sqlite_master WHERE type='table' AND name=?");
    query.bindValue(0, tableName);
    
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    
    // 如果表不存在，创建表
    if (!query.next()) {
        return execute(createSql);
    }
    
    return true;
} 