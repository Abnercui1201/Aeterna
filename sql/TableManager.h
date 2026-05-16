#ifndef TABLE_MANAGER_H
#define TABLE_MANAGER_H

#include "DatabaseManager.h"
#include "SQLiteConnectionFactory.h"
#include <QMutex>
#include <QRecursiveMutex>
#include <QMap>
#include <QSqlDatabase>

// 表管理器类
class TableManager : public QObject {
    Q_OBJECT
    
public:
    explicit TableManager(QObject* parent = nullptr);
    ~TableManager();
    
    // 表是否存在
    bool tableExists(DBType dbType, const QString& tableName);
    
    // 创建表
    bool createTable(DBType dbType, const QString& tableName, 
                   const QVector<ColumnDef>& columns,
                   const QStringList& primaryKeys = QStringList());
    
    // 创建复合主键表
    bool createTableWithCompositePK(DBType dbType, const QString& tableName, 
                                  const QVector<ColumnDef>& columns, 
                                  const QStringList& primaryKeys);
    
    // 为特定数据库类型创建所需的表
    bool createRequiredTables(DBType dbType);
    
    // 重置表初始化状态（主要用于测试）
    void resetInitializationState(DBType dbType);
    
    // 获取最后的错误
    QString getLastError() const;
    
signals:
    void error(const QString& message);
    
private:
    SQLiteConnectionFactory* connectionFactory;
    QMap<DBType, bool> tablesInitialized;
    mutable QRecursiveMutex mutex;
    QString lastError;
    
    // 创建系统表
    bool createSystemTables(QSqlDatabase& db);
    
    // 创建PLC数据表
    bool createPlcDataTables(QSqlDatabase& db);
    
    // 创建参数表
    bool createParametersTables(QSqlDatabase& db);
    
    // 执行SQL查询辅助方法
    bool execQuery(QSqlDatabase& db, const QString& sql);
};

#endif // TABLE_MANAGER_H 
