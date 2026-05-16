#include "Application.h"
#include "LogManager.h"
#include "ConfigManager.h"
#include "ThreadManager.h"
#include "DataFlowManager.h"
#include <QDebug>
#include <QDir>
#include <QStandardPaths>

// 初始化静态成员
Application* Application::s_instance = nullptr;

Application* Application::getInstance(QApplication* app)
{
    if (!s_instance) {
        s_instance = new Application(app);
    }
    return s_instance;
}

Application::Application(QApplication* app)
    : QObject(nullptr)
    , m_app(app)
    , m_initialized(false)
{
    qDebug() << "Application instance created";
}

Application::~Application()
{
    cleanup();
    qDebug() << "Application instance destroyed";
}

bool Application::init(const QString& configFile)
{
    if (m_initialized) {
        qWarning() << "Application already initialized";
        return true;
    }
    
    qDebug() << "Initializing application...";
    
    try {
        // 确保数据目录存在
        QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir dir(dataDir);
        if (!dir.exists()) {
            if (!dir.mkpath(".")) {
                qCritical() << "Failed to create data directory:" << dataDir;
                return false;
            }
        }
        
        // 初始化核心组件
        if (!initCoreComponents()) {
            qCritical() << "Failed to initialize core components";
            return false;
        }
        
        // 初始化UI组件
        if (!initUIComponents()) {
            qCritical() << "Failed to initialize UI components";
            return false;
        }
        
        // 初始化数据流组件
        if (!initDataFlowComponents()) {
            qCritical() << "Failed to initialize data flow components";
            return false;
        }
        
        m_initialized = true;
        emit initialized();
        
        qDebug() << "Application initialized successfully";
        return true;
    }
    catch (const std::exception& ex) {
        qCritical() << "Exception in Application::init():" << ex.what();
        return false;
    }
    catch (...) {
        qCritical() << "Unknown exception in Application::init()";
        return false;
    }
}

void Application::cleanup()
{
    if (!m_initialized) {
        return;
    }
    
    qDebug() << "Cleaning up application resources...";
    
    try {
        emit aboutToQuit();
        
        // 清理数据流管理器
        if (m_dataFlowManager) {
            m_dataFlowManager->stop();
            m_dataFlowManager.reset();
        }
        
        // 清理线程管理器
        if (m_threadManager) {
            m_threadManager->shutdown();
            m_threadManager.reset();
        }
        
        // 清理配置管理器
        if (m_configManager) {
            m_configManager.reset();
        }
        
        // 清理日志管理器
        if (m_logManager) {
            m_logManager->shutdown();
            m_logManager.reset();
        }
        
        m_initialized = false;
        qDebug() << "Application resources cleaned up";
    }
    catch (const std::exception& ex) {
        qCritical() << "Exception in Application::cleanup():" << ex.what();
    }
    catch (...) {
        qCritical() << "Unknown exception in Application::cleanup()";
    }
}

bool Application::initCoreComponents()
{
    qDebug() << "Initializing core components...";
    
    // 初始化日志管理器
    m_logManager = std::make_unique<LogManager>();
    if (!m_logManager->init()) {
        qCritical() << "Failed to initialize LogManager";
        return false;
    }
    
    // 初始化配置管理器
    m_configManager = std::make_unique<ConfigManager>();
    if (!m_configManager->init()) {
        qCritical() << "Failed to initialize ConfigManager";
        return false;
    }
    
    // 初始化线程管理器
    m_threadManager = std::make_unique<ThreadManager>();
    if (!m_threadManager->init()) {
        qCritical() << "Failed to initialize ThreadManager";
        return false;
    }
    
    qDebug() << "Core components initialized successfully";
    return true;
}

bool Application::initUIComponents()
{
    qDebug() << "Initializing UI components...";
    
    // UI组件初始化逻辑
    // 这里可以添加UI相关的初始化代码
    
    qDebug() << "UI components initialized successfully";
    return true;
}

bool Application::initDataFlowComponents()
{
    qDebug() << "Initializing data flow components...";
    
    // 初始化数据流管理器
    m_dataFlowManager = std::make_unique<DataFlowManager>();
    if (!m_dataFlowManager->init()) {
        qCritical() << "Failed to initialize DataFlowManager";
        return false;
    }
    
    qDebug() << "Data flow components initialized successfully";
    return true;
}
