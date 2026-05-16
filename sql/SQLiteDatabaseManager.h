#ifndef SQLITE_DATABASE_MANAGER_H
#define SQLITE_DATABASE_MANAGER_H

#include "DatabaseManager.h"
#include "SQLiteConnectionFactory.h"
#include "TableManager.h"
#include <QMutex>
#include <QRecursiveMutex>
#include <QMap>
#include <QSqlQuery>

// SQLite数据库管理器
class SQLiteDatabaseManager : public IDatabaseManager {
    Q_OBJECT
    
public:
    explicit SQLiteDatabaseManager(QObject* parent = nullptr);
    ~SQLiteDatabaseManager() override;
    
    // 初始化数据库
    bool init() override;
    bool initDatabase(DBType dbType) override;
    
    // 关闭数据库
    void close() override;
    void closeDatabase(DBType dbType) override;
    
    // 获取数据库连接
    QSqlDatabase getDatabase(DBType dbType) const override;
    
    // 查询执行
    bool execQuery(DBType dbType, const QString& sql, QSqlQuery* queryOut = nullptr) override;
    
    // 表操作
    bool tableExists(DBType dbType, const QString& tableName) override;
    bool createTable(DBType dbType, const QString& tableName, 
                   const QVector<ColumnDef>& columns,
                   const QStringList& primaryKeys = QStringList()) override;
    
    // 获取最后的错误
    QString getLastError() const override;
    
private:
    SQLiteConnectionFactory* connectionFactory;
    TableManager* tableManager;
    mutable QRecursiveMutex mutex;
    QString lastError;
};

#endif // SQLITE_DATABASE_MANAGER_H 