#ifndef DATABASE_MANAGER_H
#define DATABASE_MANAGER_H

#include <QObject>
#include <QString>
#include <QSqlDatabase>
#include <QVariant>
#include <QVector>
#include <QStringList>
#include <QDateTime>
#include <QVariantMap>

// 数据库类型枚举
enum class DBType {
    System,     // 系统配置数据库
    PlcData,    // PLC数据库（字段和属性）
    Parameters  // 参数列表数据库
};

// 列定义结构体
struct ColumnDef {
    QString name;
    QString type;
    bool isPrimaryKey = false;
    bool isNotNull = false;
    bool isUnique = false;
    QString defaultValue;
};

// 数据库管理器接口
class IDatabaseManager : public QObject {
    Q_OBJECT
    
public:
    explicit IDatabaseManager(QObject* parent = nullptr) : QObject(parent) {}
    virtual ~IDatabaseManager() {}
    
    // 初始化数据库
    virtual bool init() = 0;
    virtual bool initDatabase(DBType dbType) = 0;
    
    // 关闭数据库
    virtual void close() = 0;
    virtual void closeDatabase(DBType dbType) = 0;
    
    // 获取数据库连接
    virtual QSqlDatabase getDatabase(DBType dbType) const = 0;
    
    // 查询执行
    virtual bool execQuery(DBType dbType, const QString& sql, QSqlQuery* queryOut = nullptr) = 0;
    
    // 表操作
    virtual bool tableExists(DBType dbType, const QString& tableName) = 0;
    virtual bool createTable(DBType dbType, const QString& tableName, 
                           const QVector<ColumnDef>& columns,
                           const QStringList& primaryKeys = QStringList()) = 0;
    
    // 错误获取
    virtual QString getLastError() const = 0;

signals:
    void error(const QString& message);
};

#endif // DATABASE_MANAGER_H 