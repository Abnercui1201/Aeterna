#include "SimpleParamManager.h"
#include "../util/LogHandler.h"
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QJsonDocument>
#include <QJsonObject>

SimpleParamManager* SimpleParamManager::instance = nullptr;

SimpleParamManager* SimpleParamManager::getInstance()
{
    if (!instance) {
        instance = new SimpleParamManager();
    }
    return instance;
}

SimpleParamManager::SimpleParamManager(QObject* parent)
    : QObject(parent), initialized(false)
{
    qDebug() << "SimpleParamManager created";
}

SimpleParamManager::~SimpleParamManager()
{
    cleanup();
    instance = nullptr;
}

bool SimpleParamManager::init()
{
    QMutexLocker locker(&mutex);
    
    if (initialized) {
        return true;
    }
    
    qDebug() << "SimpleParamManager::init() - 开始初始化";
    
    try {
        // 确保数据目录存在
        QDir dataDir("./data");
        if (!dataDir.exists()) {
            if (!dataDir.mkpath(".")) {
                qDebug() << "无法创建数据目录";
                return false;
            }
        }
        
        // 加载默认参数
        setParameter("app_name", "ControlStudio");
        setParameter("version", "1.0.0");
        setParameter("log_level", "INFO");
        setParameter("max_log_lines", 1000);
        setParameter("auto_save", true);
        setParameter("theme", "dark");
        
        initialized = true;
        qDebug() << "SimpleParamManager::init() - 初始化成功";
        
        if (LogHandler::getInstance()) {
            LogHandler::getInstance()->info("SimpleParamManager initialized successfully");
        }
        
        return true;
    }
    catch (const std::exception& e) {
        qDebug() << "SimpleParamManager::init() - 异常:" << e.what();
        return false;
    }
    catch (...) {
        qDebug() << "SimpleParamManager::init() - 未知异常";
        return false;
    }
}

void SimpleParamManager::cleanup()
{
    QMutexLocker locker(&mutex);
    
    if (!initialized) {
        return;
    }
    
    qDebug() << "SimpleParamManager::cleanup() - 开始清理";
    
    // 保存参数到文件（可选）
    try {
        QFile file("./data/parameters.json");
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QJsonObject json;
            for (auto it = parameters.begin(); it != parameters.end(); ++it) {
                json[it.key()] = QJsonValue::fromVariant(it.value());
            }
            
            QJsonDocument doc(json);
            QTextStream out(&file);
            out << doc.toJson();
        }
    }
    catch (...) {
        qDebug() << "保存参数文件失败";
    }
    
    parameters.clear();
    initialized = false;
    
    qDebug() << "SimpleParamManager::cleanup() - 清理完成";
}

void SimpleParamManager::setParameter(const QString& name, const QVariant& value)
{
    QMutexLocker locker(&mutex);
    
    if (parameters.value(name) != value) {
        parameters[name] = value;
        emit parameterChanged(name, value);
        qDebug() << "参数设置:" << name << "=" << value;
    }
}

QVariant SimpleParamManager::getParameter(const QString& name, const QVariant& defaultValue) const
{
    QMutexLocker locker(&mutex);
    
    return parameters.value(name, defaultValue);
}

bool SimpleParamManager::hasParameter(const QString& name) const
{
    QMutexLocker locker(&mutex);
    
    return parameters.contains(name);
}

QStringList SimpleParamManager::getParameterNames() const
{
    QMutexLocker locker(&mutex);
    
    return parameters.keys();
}

