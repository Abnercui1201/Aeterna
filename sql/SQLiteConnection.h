#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QMutex>
#include <QDateTime>
#include <QDebug>
#include <QDir>

/**
 * @brief SQLite数据库连接基类
 * 
 * 该类提供SQLite数据库连接的基本功能
 */
class SQLiteConnection : public QObject {
    Q_OBJECT
    
public:
    /**
     * @brief 构造函数
     * @param dbFileName 数据库文件名
     * @param connectionName 连接名称
     * @param parent 父对象
     */
    explicit SQLiteConnection(const QString& dbFileName, const QString& connectionName, QObject* parent = nullptr);
    
    /**
     * @brief 析构函数
     */
    virtual ~SQLiteConnection();
    
    /**
     * @brief 打开数据库连接
     * @return 是否成功
     */
    bool open();
    
    /**
     * @brief 关闭数据库连接
     */
    void close();
    
    /**
     * @brief 检查连接是否打开
     * @return 是否打开
     */
    bool isOpen() const;
    
    /**
     * @brief 获取最后一次错误
     * @return 错误信息
     */
    QString lastError() const;
    
protected:
    QSqlDatabase db;           ///< 数据库连接
    mutable QMutex mutex;      ///< 用于线程安全的互斥锁
    QString m_dbFileName;      ///< 数据库文件名
    QString m_connectionName;  ///< 连接名称
    QString m_lastError;       ///< 最后一次错误
    
    /**
     * @brief 执行SQL语句
     * @param sql SQL语句
     * @return 是否成功
     */
    bool execute(const QString& sql);
    
    /**
     * @brief 确保表存在
     * @param tableName 表名
     * @param createSql 创建表的SQL语句
     * @return 是否成功
     */
    bool ensureTableExists(const QString& tableName, const QString& createSql);
};


/**
 * @brief 参数数据库连接类
 * 
 * 用于存储系统参数数据
 */
class ParametersConnection : public SQLiteConnection {
    Q_OBJECT
    
public:
    /**
     * @brief 构造函数
     * @param parent 父对象
     */
    explicit ParametersConnection(QObject* parent = nullptr);
    
    /**
     * @brief 确保参数表存在
     * @return 是否成功
     */
    bool ensureParametersTableExists();
}; 