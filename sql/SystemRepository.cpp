#include "SystemRepository.h"
#include <QDebug>
#include <QSqlQuery>
#include <QSqlError>

// 构造函数
SystemRepository::SystemRepository(IDatabaseManager* dbManager, QObject* parent)
    : QObject(parent), dbManager(dbManager)
{
    // 确保数据库初始化
    dbManager->initDatabase(DBType::System);
    
    // 连接错误信号
    connect(dbManager, &IDatabaseManager::error, this, &SystemRepository::error);
}

// 析构函数
SystemRepository::~SystemRepository()
{
}

// 确保表存在
bool SystemRepository::ensureTableExists()
{
    if (!dbManager->tableExists(DBType::System, "properties")) {
        QVector<ColumnDef> columns;
        
        ColumnDef idCol;
        idCol.name = "id";
        idCol.type = "INTEGER PRIMARY KEY AUTOINCREMENT";
        
        ColumnDef nameCol;
        nameCol.name = "name";
        nameCol.type = "TEXT";
        nameCol.isNotNull = true;
        nameCol.isUnique = true;
        
        ColumnDef valueCol;
        valueCol.name = "value";
        valueCol.type = "TEXT";
        
        ColumnDef timestampCol;
        timestampCol.name = "timestamp";
        timestampCol.type = "DATETIME";
        timestampCol.isNotNull = true;
        
        columns.append(idCol);
        columns.append(nameCol);
        columns.append(valueCol);
        columns.append(timestampCol);
        
        if (!dbManager->createTable(DBType::System, "properties", columns)) {
            lastError = "无法创建properties表";
            qDebug() << lastError;
            emit error(lastError);
            return false;
        }
    }
    return true;
}

// 保存系统参数
bool SystemRepository::saveSystemParams(const QVariantMap& params)
{
    QMutexLocker locker(&mutex);
    
    if (!ensureTableExists()) {
        return false;
    }
    
    QDateTime now = QDateTime::currentDateTime();
    bool success = true;
    
    try {
        // 遍历参数Map
        QMapIterator<QString, QVariant> i(params);
        while (i.hasNext()) {
            i.next();
            
            // 用数据库管理器直接准备查询
            QSqlQuery query(dbManager->getDatabase(DBType::System));
            query.prepare("INSERT OR REPLACE INTO properties (name, value, timestamp) VALUES (?, ?, ?)");
            
            // 绑定参数
            query.bindValue(0, i.key());
            query.bindValue(1, i.value().toString());
            query.bindValue(2, now);
            
            if (!query.exec()) {
                lastError = QString("参数绑定失败: %1").arg(query.lastError().text());
                qDebug() << lastError;
                emit error(lastError);
                success = false;
            }
        }
    }
    catch (const std::exception& e) {
        lastError = QString("保存系统参数异常: %1").arg(e.what());
        qDebug() << lastError;
        emit error(lastError);
        success = false;
    }
    
    return success;
}

// 加载系统参数
QVariantMap SystemRepository::loadSystemParams()
{
    QMutexLocker locker(&mutex);
    QVariantMap result;
    
    if (!ensureTableExists()) {
        return result;
    }
    
    try {
        QString sql = "SELECT name, value FROM properties";
        
        QSqlQuery query;
        if (!dbManager->execQuery(DBType::System, sql, &query)) {
            lastError = "加载系统参数失败";
            qDebug() << lastError;
            emit error(lastError);
            return result;
        }
        
        while (query.next()) {
            QString name = query.value(0).toString();
            QString value = query.value(1).toString();
            result[name] = value;
        }
    }
    catch (const std::exception& e) {
        lastError = QString("加载系统参数异常: %1").arg(e.what());
        qDebug() << lastError;
        emit error(lastError);
    }
    
    return result;
}

// 更新单个系统属性
bool SystemRepository::updateProperty(const QString& propertyName, const QString& propertyValue, 
                                      const QDateTime& timestamp)
{
    QMutexLocker locker(&mutex);
    
    if (!ensureTableExists()) {
        return false;
    }
    
    try {
        // 直接使用数据库连接准备查询
        QSqlQuery query(dbManager->getDatabase(DBType::System));
        query.prepare("INSERT OR REPLACE INTO properties (name, value, timestamp) VALUES (?, ?, ?)");
        
        // 绑定参数
        query.bindValue(0, propertyName);
        query.bindValue(1, propertyValue);
        query.bindValue(2, timestamp);
        
        if (!query.exec()) {
            lastError = QString("执行更新失败: %1").arg(query.lastError().text());
            qDebug() << lastError;
            emit error(lastError);
            return false;
        }
        
        return true;
    }
    catch (const std::exception& e) {
        lastError = QString("更新系统属性异常: %1").arg(e.what());
        qDebug() << lastError;
        emit error(lastError);
        return false;
    }
}

// 获取最后的错误
QString SystemRepository::getLastError() const
{
    return lastError;
} 