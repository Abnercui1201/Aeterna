#include "SQLiteDatabaseManager.h"
#include <QDebug>
#include <QSqlError>
#include <QSqlQuery>

// 构造函数
SQLiteDatabaseManager::SQLiteDatabaseManager(QObject* parent)
    : IDatabaseManager(parent)
{
    connectionFactory = SQLiteConnectionFactory::getInstance();
    tableManager = new TableManager(this);
    
    // 连接错误信号
    connect(tableManager, &TableManager::error, this, &SQLiteDatabaseManager::error);
}

// 析构函数
SQLiteDatabaseManager::~SQLiteDatabaseManager()
{
    close();
}

// 初始化所有数据库
bool SQLiteDatabaseManager::init()
{
    QMutexLocker locker(&mutex);
    qDebug() << "SQLiteDatabaseManager::init: 初始化所有数据库";
    
    bool success = true;
    
    try {
        // 初始化各个数据库
        qDebug() << "SQLiteDatabaseManager::init: 初始化系统数据库";
        if (!initDatabase(DBType::System)) {
            qDebug() << "SQLiteDatabaseManager::init: 系统数据库初始化失败";
            success = false;
        }
        
        qDebug() << "SQLiteDatabaseManager::init: 初始化PLC数据库";
        if (!initDatabase(DBType::PlcData)) {
            qDebug() << "SQLiteDatabaseManager::init: PLC数据库初始化失败";
            success = false;
        }
        
        qDebug() << "SQLiteDatabaseManager::init: 初始化参数数据库";
        if (!initDatabase(DBType::Parameters)) {
            qDebug() << "SQLiteDatabaseManager::init: 参数数据库初始化失败";
            success = false;
        }
        
        qDebug() << "SQLiteDatabaseManager::init: 数据库初始化" << (success ? "成功" : "部分失败");
        return success;
    }
    catch (const std::exception& e) {
        qDebug() << "SQLiteDatabaseManager::init 异常:" << e.what();
        return false;
    }
    catch (...) {
        qDebug() << "SQLiteDatabaseManager::init 未知异常";
        return false;
    }
}

// 初始化特定数据库
bool SQLiteDatabaseManager::initDatabase(DBType dbType)
{
    QMutexLocker locker(&mutex);
    qDebug() << "初始化数据库: " << static_cast<int>(dbType);
    
    try {
        // 创建数据库连接
        if (!connectionFactory->createConnection(dbType)) {
            lastError = connectionFactory->getLastError();
            qDebug() << "创建数据库连接失败: " << lastError;
            emit error(lastError);
            return false;
        }
        
        // 创建必要的表
        if (!tableManager->createRequiredTables(dbType)) {
            lastError = tableManager->getLastError();
            qDebug() << "创建必要的表失败: " << lastError;
            emit error(lastError);
            return false;
        }
        
        qDebug() << "数据库初始化成功: " << static_cast<int>(dbType);
        return true;
    }
    catch (const std::exception& e) {
        lastError = QString("初始化数据库异常: %1").arg(e.what());
        qDebug() << lastError;
        emit error(lastError);
        return false;
    }
    catch (...) {
        lastError = "初始化数据库时发生未知异常";
        qDebug() << lastError;
        emit error(lastError);
        return false;
    }
}

// 关闭所有数据库
void SQLiteDatabaseManager::close()
{
    QMutexLocker locker(&mutex);
    qDebug() << "关闭所有数据库";
    connectionFactory->closeAllConnections();
}

// 关闭特定数据库
void SQLiteDatabaseManager::closeDatabase(DBType dbType)
{
    QMutexLocker locker(&mutex);
    qDebug() << "关闭数据库: " << static_cast<int>(dbType);
    connectionFactory->closeConnection(dbType);
}

// 获取数据库连接
QSqlDatabase SQLiteDatabaseManager::getDatabase(DBType dbType) const
{
    return connectionFactory->getConnection(dbType);
}

// 执行SQL查询
bool SQLiteDatabaseManager::execQuery(DBType dbType, const QString& sql, QSqlQuery* queryOut)
{
    QMutexLocker locker(&mutex);
    qDebug() << "执行SQL查询: " << static_cast<int>(dbType) << " SQL: " << sql.left(100) << (sql.length() > 100 ? "..." : "");
    
    try {
        // 获取数据库连接
        QSqlDatabase db = connectionFactory->getConnection(dbType);
        if (!db.isValid() || !db.isOpen()) {
            lastError = "数据库连接无效或未打开";
            qDebug() << lastError;
            emit error(lastError);
            return false;
        }
        
        // 执行查询
        QSqlQuery query(db);
        query.setForwardOnly(true); // 减少内存使用
        
        if (!query.exec(sql)) {
            lastError = QString("SQL执行失败: %1").arg(query.lastError().text());
            qDebug() << lastError;
            emit error(lastError);
            return false;
        }
        
        // 复制结果（如果需要）
        if (queryOut) {
            *queryOut = query;
        }
        
        return true;
    }
    catch (const std::exception& e) {
        lastError = QString("执行SQL异常: %1").arg(e.what());
        qDebug() << lastError;
        emit error(lastError);
        return false;
    }
    catch (...) {
        lastError = "执行SQL时发生未知异常";
        qDebug() << lastError;
        emit error(lastError);
        return false;
    }
}

// 检查表是否存在
bool SQLiteDatabaseManager::tableExists(DBType dbType, const QString& tableName)
{
    return tableManager->tableExists(dbType, tableName);
}

// 创建表
bool SQLiteDatabaseManager::createTable(DBType dbType, const QString& tableName, 
                                      const QVector<ColumnDef>& columns,
                                      const QStringList& primaryKeys)
{
    return tableManager->createTable(dbType, tableName, columns, primaryKeys);
}

// 获取最后的错误
QString SQLiteDatabaseManager::getLastError() const
{
    return lastError;
} 