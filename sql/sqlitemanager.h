#ifndef SQLITEMANAGER_H
#define SQLITEMANAGER_H

#include <QObject>
#include <QString>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QVector>
#include <QMap>
#include <QMutex>
#include <QVariantMap>
#include <memory>
#include <QDateTime>

// SQLite管理器类
class SQLiteManager : public QObject {
    Q_OBJECT
    
public:
    // 数据库类型枚举
    enum class DBType {
        System = 0,     // 系统配置数据库
        PlcData = 1,    // PLC数据库
        Parameters = 2  // 参数数据库
    };
    
    // 列定义结构体
    struct ColumnDef {
        QString name;           // 列名
        QString type;           // 数据类型
        bool isNotNull = false; // 是否非空
        bool isUnique = false;  // 是否唯一
        QString defaultValue;   // 默认值
    };
    
    // 获取单例实例
    static SQLiteManager* getInstance();
    
    // 构造函数
    explicit SQLiteManager(QObject* parent = nullptr);
    
    // 析构函数
    virtual ~SQLiteManager();
    
    // 初始化数据库
    bool init();
    
    // 关闭数据库连接
    void close();
    void closeDatabase(DBType dbType);
    
    // 检查数据库连接状态
    bool ensureConnectionOpen(DBType dbType, bool lockMutex = true);
    
    // 数据库基本操作
    bool tableExists(DBType dbType, const QString& tableName);
    
    /**
     * @brief 检查表是否存在（PlcData数据库中）
     * @param tableName 表名
     * @return 表是否存在
     */
    bool isTableExist(const QString& tableName);
    
    bool createTable(DBType dbType, const QString& tableName);
    
    /**
     * @brief 创建表（PlcData数据库中）
     * @param tableName 表名
     * @return 创建是否成功
     */
    bool createTable(const QString& tableName);
    
    /**
     * @brief 检查字段是否存在（PlcData数据库中）
     * @param tableName 表名
     * @param fieldName 字段名
     * @return 字段是否存在
     */
    bool isFieldExist(const QString& tableName, const QString& fieldName);
    
    /**
     * @brief 添加字段（PlcData数据库中）
     * @param tableName 表名
     * @param fieldName 字段名
     * @return 添加是否成功
     */
    bool addField(const QString& tableName, const QString& fieldName);
    
    bool createTableWithCompositePK(DBType dbType, const QString& tableName, 
                              const QVector<ColumnDef>& columns, 
                              const QStringList& primaryKeys);
    
    // 执行SQL语句
    bool execQuery(DBType dbType, const QString& sql, QSqlQuery* queryOut = nullptr);
    
    // 获取数据库连接
    QSqlDatabase getDatabase(DBType dbType) const;
    
    // 获取最后的错误信息
    QString getLastError() const;
    
    // 保存配置值
    bool saveConfigValue(const QString& key, const QVariant& value);
    
    // 获取配置值
    QVariant getConfigValue(const QString& key, const QVariant& defaultValue = QVariant());
    
    // 保存系统参数
    bool saveSystemParams(const QVariantMap& params);
    
    // 加载系统参数
    QVariantMap loadSystemParams();
    
    // 插入字段值
    bool insertField(const QString& tableName, const QString& fieldName, 
                const QString& value, const QDateTime& timestamp = QDateTime::currentDateTime());
    
    /**
     * @brief 更新字段值
     * @param tableName 表名
     * @param fieldName 字段名
     * @param fieldValue 字段值
     * @param timestamp 时间戳
     * @return 是否成功
     */
    bool updateFieldValue(const QString& tableName, const QString& fieldName, const QString& fieldValue, const QDateTime& timestamp = QDateTime::currentDateTime());
    
    /**
     * @brief 通过SN值更新特定字段
     * @param tableName 表名
     * @param snValue SN字段的值
     * @param fieldName 要更新的字段名
     * @param fieldValue 字段新值
     * @param timestamp 时间戳
     * @return 是否成功
     */
    bool updateFieldValue(const QString& tableName, const QString& snValue, const QString& fieldName, const QString& fieldValue, const QDateTime& timestamp = QDateTime::currentDateTime());
    
    // 插入表数据
    bool insertTableData(const QString& tableName, const QString& values,
                    const QDateTime& timestamp = QDateTime::currentDateTime());
    
    // 更新系统属性
    bool updateProperty(const QString& propertyName, const QString& propertyValue, 
                   const QDateTime& timestamp = QDateTime::currentDateTime());
    
    // 插入报警信息
    bool insertAlarm(const QString& alarmType, const QString& location, 
                const QString& value, const QString& level,
                const QDateTime& timestamp = QDateTime::currentDateTime());
    
    // 初始化所有数据库连接的辅助函数
    void initAllDatabases();
    
    // 初始化单个数据库的辅助函数
    void initSingleDatabase(DBType dbType);

signals:
    // 配置更改信号
    void configChanged(const QString& key);
    
    // 错误信号
    void error(const QString& errorMessage);
    
private:
    // 获取数据库连接名
    QString getConnectionName(DBType dbType) const;
    
    // 获取数据库文件名
    QString getDatabaseFileName(DBType dbType) const;
    
    // 初始化数据库连接
    bool initDatabase(DBType dbType, const QString& dbName);
    
    // 创建必要的表
    bool createRequiredTables(DBType dbType);
    
    // 辅助函数，用于执行查询并处理错误
    bool executeQuery(QSqlQuery& query, const QString& errorContext);
    
    // 数据库连接映射
    QMap<DBType, QSqlDatabase> databases;
    
    // 表初始化标志映射
    QMap<DBType, bool> tablesInitialized;
    
    // 线程同步互斥量
    QMutex mutex;
    
    // 最后的错误信息
    QString lastError;
};

#endif // SQLITEMANAGER_H 
