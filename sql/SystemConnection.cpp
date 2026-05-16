#include "SystemConnection.h"

SystemConnection::SystemConnection(QObject* parent)
    : SQLiteConnection("system.db", "system_connection", parent)
{
}

bool SystemConnection::updateProperty(const QString& propertyName, const QString& propertyValue, const QDateTime& timestamp)
{
    QMutexLocker locker(&mutex);
    
    if (!isOpen() && !open()) {
        return false;
    }
    
    // 确保属性表存在
    if (!ensurePropertiesTableExists()) {
        return false;
    }
    
    QSqlQuery query(db);
    
    // 检查属性是否已存在
    query.prepare("SELECT COUNT(*) FROM properties WHERE name = ?");
    query.bindValue(0, propertyName);
    
    if (!query.exec() || !query.next()) {
        m_lastError = query.lastError().text();
        return false;
    }
    
    bool propertyExists = query.value(0).toInt() > 0;
    
    if (propertyExists) {
        // 更新现有属性
        query.prepare("UPDATE properties SET value = ?, timestamp = ? WHERE name = ?");
        query.bindValue(0, propertyValue);
        query.bindValue(1, timestamp.toString(Qt::ISODate));
        query.bindValue(2, propertyName);
    } else {
        // 插入新属性
        query.prepare("INSERT INTO properties (name, value, timestamp) VALUES (?, ?, ?)");
        query.bindValue(0, propertyName);
        query.bindValue(1, propertyValue);
        query.bindValue(2, timestamp.toString(Qt::ISODate));
    }
    
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    
    // 发出配置更改信号
    emit configChanged(propertyName);
    
    return true;
}

QString SystemConnection::getProperty(const QString& propertyName)
{
    QMutexLocker locker(&mutex);
    
    if (!isOpen() && !open()) {
        return QString();
    }
    
    // 确保属性表存在
    if (!ensurePropertiesTableExists()) {
        return QString();
    }
    
    QSqlQuery query(db);
    query.prepare("SELECT value FROM properties WHERE name = ?");
    query.bindValue(0, propertyName);
    
    if (!query.exec() || !query.next()) {
        return QString();
    }
    
    return query.value(0).toString();
}

bool SystemConnection::ensurePropertiesTableExists()
{
    QMutexLocker locker(&mutex);
    
    if (!isOpen() && !open()) {
        return false;
    }
    
    // 检查表是否存在
    QSqlQuery query(db);
    query.prepare("SELECT name FROM sqlite_master WHERE type='table' AND name='properties'");
    
    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }
    
    // 如果表不存在，创建表
    if (!query.next()) {
        QString sql = "CREATE TABLE properties ("
                    "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                    "name TEXT NOT NULL UNIQUE, "
                    "value TEXT, "
                    "timestamp DATETIME DEFAULT CURRENT_TIMESTAMP)";
        
        return execute(sql);
    }
    
    return true;
} 