#pragma once

#include <QObject>
#include <QString>
#include <QVariant>
#include <functional>

// 前向声明原有组件，避免直接包含头文件
class LogHandler;
class ThreadPool;
class ParamManager;
class DatabaseManager;

/**
 * @brief 原有组件适配器
 * 
 * 将经过实战检验的原有组件适配到新的MVC框架中
 * 不修改任何原有代码，通过适配器模式进行集成
 */
class LegacyComponentAdapter : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief 获取单例实例
     * @param parent 父对象
     * @return 适配器实例
     */
    static LegacyComponentAdapter* getInstance(QObject* parent = nullptr);
    
    /**
     * @brief 析构函数
     */
    ~LegacyComponentAdapter();
    
    /**
     * @brief 初始化适配器
     * @return 是否成功初始化
     */
    bool init();
    
    /**
     * @brief 设置原有组件实例
     * @param logHandler 日志处理器实例
     * @param threadPool 线程池实例
     * @param paramManager 参数管理器实例
     * @param databaseManager 数据库管理器实例
     */
    void setLegacyComponents(
        LogHandler* logHandler,
        ThreadPool* threadPool,
        ParamManager* paramManager,
        DatabaseManager* databaseManager
    );
    
    // ========== 日志适配器接口 ==========
    /**
     * @brief 记录调试日志
     * @param message 日志消息
     */
    void logDebug(const QString& message);
    
    /**
     * @brief 记录信息日志
     * @param message 日志消息
     */
    void logInfo(const QString& message);
    
    /**
     * @brief 记录警告日志
     * @param message 日志消息
     */
    void logWarning(const QString& message);
    
    /**
     * @brief 记录错误日志
     * @param message 日志消息
     */
    void logError(const QString& message);
    
    /**
     * @brief 记录严重错误日志
     * @param message 日志消息
     */
    void logCritical(const QString& message);
    
    // ========== 线程池适配器接口 ==========
    /**
     * @brief 提交任务到线程池
     * @param task 任务函数
     * @return 任务ID
     */
    int submitTask(std::function<void()> task);
    
    /**
     * @brief 提交带返回值的任务
     * @param task 任务函数
     * @return std::future对象
     */
    template<typename F, typename... Args>
    auto submitTaskWithResult(F&& f, Args&&... args) 
        -> std::future<typename std::result_of<F(Args...)>::type>;
    
    /**
     * @brief 获取线程池大小
     * @return 线程池大小
     */
    int getThreadPoolSize() const;
    
    /**
     * @brief 获取队列大小
     * @return 队列大小
     */
    int getQueueSize() const;
    
    // ========== 参数管理适配器接口 ==========
    /**
     * @brief 设置参数值
     * @param name 参数名称
     * @param value 参数值
     * @return 是否设置成功
     */
    bool setParameter(const QString& name, const QVariant& value);
    
    /**
     * @brief 获取参数值
     * @param name 参数名称
     * @param defaultValue 默认值
     * @return 参数值
     */
    QVariant getParameter(const QString& name, const QVariant& defaultValue = QVariant()) const;
    
    /**
     * @brief 检查参数是否存在
     * @param name 参数名称
     * @return 是否存在
     */
    bool hasParameter(const QString& name) const;
    
    /**
     * @brief 获取所有参数
     * @return 参数映射
     */
    QMap<QString, QVariant> getAllParameters() const;
    
    // ========== 数据库适配器接口 ==========
    /**
     * @brief 执行SQL查询
     * @param sql SQL语句
     * @return 是否执行成功
     */
    bool executeQuery(const QString& sql);
    
    /**
     * @brief 执行SQL查询并返回结果
     * @param sql SQL语句
     * @return 查询结果
     */
    QList<QMap<QString, QVariant>> executeQueryWithResult(const QString& sql);
    
    /**
     * @brief 检查表是否存在
     * @param tableName 表名
     * @return 是否存在
     */
    bool tableExists(const QString& tableName);
    
    /**
     * @brief 创建表
     * @param tableName 表名
     * @param columns 列定义
     * @return 是否创建成功
     */
    bool createTable(const QString& tableName, const QMap<QString, QString>& columns);

signals:
    /**
     * @brief 日志消息信号
     * @param level 日志级别
     * @param message 日志消息
     * @param timestamp 时间戳
     */
    void logMessage(int level, const QString& message, const QString& timestamp);
    
    /**
     * @brief 任务完成信号
     * @param taskId 任务ID
     */
    void taskCompleted(int taskId);
    
    /**
     * @brief 参数变更信号
     * @param name 参数名称
     * @param oldValue 旧值
     * @param newValue 新值
     */
    void parameterChanged(const QString& name, const QVariant& oldValue, const QVariant& newValue);
    
    /**
     * @brief 数据库操作完成信号
     * @param operation 操作类型
     * @param success 是否成功
     * @param error 错误信息
     */
    void databaseOperationCompleted(const QString& operation, bool success, const QString& error = QString());

private:
    /**
     * @brief 私有构造函数（单例模式）
     * @param parent 父对象
     */
    explicit LegacyComponentAdapter(QObject* parent = nullptr);
    
    /**
     * @brief 连接原有组件的信号
     */
    void connectLegacySignals();

private:
    static LegacyComponentAdapter* s_instance;    ///< 单例实例
    
    LogHandler* m_logHandler;                     ///< 原有日志处理器
    ThreadPool* m_threadPool;                     ///< 原有线程池
    ParamManager* m_paramManager;                 ///< 原有参数管理器
    DatabaseManager* m_databaseManager;           ///< 原有数据库管理器
    
    bool m_initialized;                           ///< 是否已初始化
    int m_nextTaskId;                             ///< 下一个任务ID
};
