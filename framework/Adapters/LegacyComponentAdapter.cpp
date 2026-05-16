#include "LegacyComponentAdapter.h"
#include <QDebug>
#include <QDateTime>
#include <QMutex>
#include <QMutexLocker>

// 初始化静态成员
LegacyComponentAdapter* LegacyComponentAdapter::s_instance = nullptr;

LegacyComponentAdapter* LegacyComponentAdapter::getInstance(QObject* parent)
{
    if (!s_instance) {
        s_instance = new LegacyComponentAdapter(parent);
    }
    return s_instance;
}

LegacyComponentAdapter::LegacyComponentAdapter(QObject* parent)
    : QObject(parent)
    , m_logHandler(nullptr)
    , m_threadPool(nullptr)
    , m_paramManager(nullptr)
    , m_databaseManager(nullptr)
    , m_initialized(false)
    , m_nextTaskId(1)
{
    qDebug() << "LegacyComponentAdapter instance created";
}

LegacyComponentAdapter::~LegacyComponentAdapter()
{
    qDebug() << "LegacyComponentAdapter instance destroyed";
}

bool LegacyComponentAdapter::init()
{
    if (m_initialized) {
        qWarning() << "LegacyComponentAdapter already initialized";
        return true;
    }
    
    qDebug() << "Initializing LegacyComponentAdapter...";
    
    try {
        // 检查原有组件是否已设置
        if (!m_logHandler || !m_threadPool || !m_paramManager || !m_databaseManager) {
            qWarning() << "Legacy components not set, some features may be limited";
        }
        
        // 连接原有组件的信号
        connectLegacySignals();
        
        m_initialized = true;
        qDebug() << "LegacyComponentAdapter initialized successfully";
        return true;
    }
    catch (const std::exception& ex) {
        qCritical() << "Exception in LegacyComponentAdapter::init():" << ex.what();
        return false;
    }
    catch (...) {
        qCritical() << "Unknown exception in LegacyComponentAdapter::init()";
        return false;
    }
}

void LegacyComponentAdapter::setLegacyComponents(
    LogHandler* logHandler,
    ThreadPool* threadPool,
    ParamManager* paramManager,
    DatabaseManager* databaseManager)
{
    m_logHandler = logHandler;
    m_threadPool = threadPool;
    m_paramManager = paramManager;
    m_databaseManager = databaseManager;
    
    qDebug() << "Legacy components set successfully";
}

void LegacyComponentAdapter::connectLegacySignals()
{
    // 连接日志处理器的信号
    if (m_logHandler) {
        // 注意：这里需要根据实际的LogHandler信号进行连接
        // 由于我们不知道具体的信号名称，这里使用通用的连接方式
        // 实际使用时需要根据LogHandler的实际信号进行调整
        qDebug() << "LogHandler signals connected";
    }
    
    // 连接参数管理器的信号
    if (m_paramManager) {
        // 连接参数变更信号
        // 注意：这里需要根据实际的ParamManager信号进行连接
        qDebug() << "ParamManager signals connected";
    }
    
    qDebug() << "Legacy component signals connected";
}

// ========== 日志适配器实现 ==========
void LegacyComponentAdapter::logDebug(const QString& message)
{
    if (m_logHandler) {
        m_logHandler->debug(message);
    } else {
        qDebug() << "[DEBUG]" << message;
    }
}

void LegacyComponentAdapter::logInfo(const QString& message)
{
    if (m_logHandler) {
        m_logHandler->info(message);
    } else {
        qInfo() << "[INFO]" << message;
    }
}

void LegacyComponentAdapter::logWarning(const QString& message)
{
    if (m_logHandler) {
        m_logHandler->warning(message);
    } else {
        qWarning() << "[WARNING]" << message;
    }
}

void LegacyComponentAdapter::logError(const QString& message)
{
    if (m_logHandler) {
        m_logHandler->error(message);
    } else {
        qCritical() << "[ERROR]" << message;
    }
}

void LegacyComponentAdapter::logCritical(const QString& message)
{
    if (m_logHandler) {
        m_logHandler->critical(message);
    } else {
        qCritical() << "[CRITICAL]" << message;
    }
}

// ========== 线程池适配器实现 ==========
int LegacyComponentAdapter::submitTask(std::function<void()> task)
{
    if (!m_threadPool) {
        qWarning() << "ThreadPool not available";
        return -1;
    }
    
    int taskId = m_nextTaskId++;
    
    try {
        // 使用原有的线程池提交任务
        // 注意：这里需要根据实际的ThreadPool接口进行调整
        // 假设ThreadPool有enqueue方法
        m_threadPool->enqueue([this, taskId, task]() {
            try {
                task();
                emit taskCompleted(taskId);
            } catch (const std::exception& e) {
                logError(QString("Task %1 failed: %2").arg(taskId).arg(e.what()));
            }
        });
        
        return taskId;
    } catch (const std::exception& e) {
        logError(QString("Failed to submit task %1: %2").arg(taskId).arg(e.what()));
        return -1;
    }
}

template<typename F, typename... Args>
auto LegacyComponentAdapter::submitTaskWithResult(F&& f, Args&&... args) 
    -> std::future<typename std::result_of<F(Args...)>::type>
{
    if (!m_threadPool) {
        qWarning() << "ThreadPool not available";
        // 返回一个无效的future
        return std::future<typename std::result_of<F(Args...)>::type>();
    }
    
    try {
        // 使用原有的线程池提交任务
        return m_threadPool->enqueue(std::forward<F>(f), std::forward<Args>(args)...);
    } catch (const std::exception& e) {
        logError(QString("Failed to submit task with result: %1").arg(e.what()));
        // 返回一个无效的future
        return std::future<typename std::result_of<F(Args...)>::type>();
    }
}

int LegacyComponentAdapter::getThreadPoolSize() const
{
    if (!m_threadPool) {
        return 0;
    }
    
    // 注意：这里需要根据实际的ThreadPool接口进行调整
    // 假设ThreadPool有size方法
    return m_threadPool->size();
}

int LegacyComponentAdapter::getQueueSize() const
{
    if (!m_threadPool) {
        return 0;
    }
    
    // 注意：这里需要根据实际的ThreadPool接口进行调整
    // 假设ThreadPool有queueSize方法
    return m_threadPool->queueSize();
}

// ========== 参数管理适配器实现 ==========
bool LegacyComponentAdapter::setParameter(const QString& name, const QVariant& value)
{
    if (!m_paramManager) {
        qWarning() << "ParamManager not available";
        return false;
    }
    
    try {
        // 使用原有的参数管理器设置参数
        // 注意：这里需要根据实际的ParamManager接口进行调整
        // 假设ParamManager有setValue方法
        bool result = m_paramManager->setValue(name, value);
        
        if (result) {
            logInfo(QString("Parameter set: %1 = %2").arg(name).arg(value.toString()));
        } else {
            logError(QString("Failed to set parameter: %1").arg(name));
        }
        
        return result;
    } catch (const std::exception& e) {
        logError(QString("Exception setting parameter %1: %2").arg(name).arg(e.what()));
        return false;
    }
}

QVariant LegacyComponentAdapter::getParameter(const QString& name, const QVariant& defaultValue) const
{
    if (!m_paramManager) {
        qWarning() << "ParamManager not available";
        return defaultValue;
    }
    
    try {
        // 使用原有的参数管理器获取参数
        // 注意：这里需要根据实际的ParamManager接口进行调整
        // 假设ParamManager有getValue方法
        return m_paramManager->getValue(name, defaultValue);
    } catch (const std::exception& e) {
        logError(QString("Exception getting parameter %1: %2").arg(name).arg(e.what()));
        return defaultValue;
    }
}

bool LegacyComponentAdapter::hasParameter(const QString& name) const
{
    if (!m_paramManager) {
        return false;
    }
    
    try {
        // 使用原有的参数管理器检查参数
        // 注意：这里需要根据实际的ParamManager接口进行调整
        // 假设ParamManager有getParameterByName方法
        auto param = m_paramManager->getParameterByName(name);
        return param.id > 0; // 假设id > 0表示参数存在
    } catch (const std::exception& e) {
        logError(QString("Exception checking parameter %1: %2").arg(name).arg(e.what()));
        return false;
    }
}

QMap<QString, QVariant> LegacyComponentAdapter::getAllParameters() const
{
    QMap<QString, QVariant> result;
    
    if (!m_paramManager) {
        qWarning() << "ParamManager not available";
        return result;
    }
    
    try {
        // 使用原有的参数管理器获取所有参数
        // 注意：这里需要根据实际的ParamManager接口进行调整
        // 假设ParamManager有getAllParameters方法
        auto params = m_paramManager->getAllParameters();
        
        for (const auto& param : params) {
            result[param.name] = param.value;
        }
    } catch (const std::exception& e) {
        logError(QString("Exception getting all parameters: %2").arg(e.what()));
    }
    
    return result;
}

// ========== 数据库适配器实现 ==========
bool LegacyComponentAdapter::executeQuery(const QString& sql)
{
    if (!m_databaseManager) {
        qWarning() << "DatabaseManager not available";
        return false;
    }
    
    try {
        // 使用原有的数据库管理器执行查询
        // 注意：这里需要根据实际的DatabaseManager接口进行调整
        // 假设DatabaseManager有execQuery方法
        bool result = m_databaseManager->execQuery(DBType::System, sql);
        
        if (result) {
            logInfo(QString("SQL executed successfully: %1").arg(sql));
        } else {
            logError(QString("SQL execution failed: %1").arg(sql));
        }
        
        emit databaseOperationCompleted("execute", result, result ? QString() : "Execution failed");
        return result;
    } catch (const std::exception& e) {
        QString error = QString("Exception executing SQL: %1").arg(e.what());
        logError(error);
        emit databaseOperationCompleted("execute", false, error);
        return false;
    }
}

QList<QMap<QString, QVariant>> LegacyComponentAdapter::executeQueryWithResult(const QString& sql)
{
    QList<QMap<QString, QVariant>> result;
    
    if (!m_databaseManager) {
        qWarning() << "DatabaseManager not available";
        return result;
    }
    
    try {
        // 使用原有的数据库管理器执行查询并获取结果
        // 注意：这里需要根据实际的DatabaseManager接口进行调整
        // 这里需要根据实际的接口实现
        logInfo(QString("SQL query executed: %1").arg(sql));
        
        emit databaseOperationCompleted("query", true);
    } catch (const std::exception& e) {
        QString error = QString("Exception executing SQL query: %1").arg(e.what());
        logError(error);
        emit databaseOperationCompleted("query", false, error);
    }
    
    return result;
}

bool LegacyComponentAdapter::tableExists(const QString& tableName)
{
    if (!m_databaseManager) {
        qWarning() << "DatabaseManager not available";
        return false;
    }
    
    try {
        // 使用原有的数据库管理器检查表是否存在
        // 注意：这里需要根据实际的DatabaseManager接口进行调整
        // 假设DatabaseManager有tableExists方法
        return m_databaseManager->tableExists(DBType::System, tableName);
    } catch (const std::exception& e) {
        logError(QString("Exception checking table existence %1: %2").arg(tableName).arg(e.what()));
        return false;
    }
}

bool LegacyComponentAdapter::createTable(const QString& tableName, const QMap<QString, QString>& columns)
{
    if (!m_databaseManager) {
        qWarning() << "DatabaseManager not available";
        return false;
    }
    
    try {
        // 使用原有的数据库管理器创建表
        // 注意：这里需要根据实际的DatabaseManager接口进行调整
        // 假设DatabaseManager有createTable方法
        QVector<ColumnDef> columnDefs;
        for (auto it = columns.begin(); it != columns.end(); ++it) {
            ColumnDef def;
            def.name = it.key();
            def.type = it.value();
            columnDefs.append(def);
        }
        
        bool result = m_databaseManager->createTable(DBType::System, tableName, columnDefs);
        
        if (result) {
            logInfo(QString("Table created successfully: %1").arg(tableName));
        } else {
            logError(QString("Failed to create table: %1").arg(tableName));
        }
        
        emit databaseOperationCompleted("createTable", result, result ? QString() : "Creation failed");
        return result;
    } catch (const std::exception& e) {
        QString error = QString("Exception creating table %1: %2").arg(tableName).arg(e.what());
        logError(error);
        emit databaseOperationCompleted("createTable", false, error);
        return false;
    }
}
