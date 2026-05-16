#ifndef SQLITE_CONNECTION_FACTORY_H
#define SQLITE_CONNECTION_FACTORY_H

#include "DatabaseManager.h"
#include <QMutex>
#include <QRecursiveMutex>
#include <QMap>
#include <QSqlDatabase>

// SQLite连接工厂
class SQLiteConnectionFactory : public QObject {
    Q_OBJECT
    
public:
    static SQLiteConnectionFactory* getInstance();
    
    // 获取数据库连接
    QSqlDatabase getConnection(DBType dbType);
    
    // 创建连接
    bool createConnection(DBType dbType);
    
    // 关闭连接
    void closeConnection(DBType dbType);
    
    // 关闭所有连接
    void closeAllConnections();
    
    // 获取数据库文件路径
    QString getDatabasePath(DBType dbType) const;
    
    // 检查连接是否打开
    bool isConnectionOpen(DBType dbType) const;
    
    // 获取最后的错误
    QString getLastError() const;
    
private:
    explicit SQLiteConnectionFactory(QObject* parent = nullptr);
    ~SQLiteConnectionFactory();
    
    static SQLiteConnectionFactory* instance;
    QMap<DBType, QSqlDatabase> connections;
    mutable QRecursiveMutex mutex;
    QString lastError;
    
    // 获取连接名
    QString getConnectionName(DBType dbType) const;
    
    // 获取数据库文件名
    QString getDatabaseFileName(DBType dbType) const;
};

#endif // SQLITE_CONNECTION_FACTORY_H 