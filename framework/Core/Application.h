#pragma once

#include <QObject>
#include <QApplication>
#include <QMainWindow>
#include <memory>

class LogManager;
class ConfigManager;
class ThreadManager;
class DataFlowManager;

/**
 * @brief 应用程序核心类
 * 
 * 负责管理整个应用程序的生命周期和核心组件
 * 提供统一的初始化、配置和清理接口
 */
class Application : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief 获取单例实例
     * @param app QApplication指针，仅在第一次调用时需要
     * @return Application单例实例指针
     */
    static Application* getInstance(QApplication* app = nullptr);
    
    /**
     * @brief 初始化应用程序
     * @param configFile 配置文件路径，默认为"config.json"
     * @return 是否成功初始化
     */
    bool init(const QString& configFile = "config.json");
    
    /**
     * @brief 清理应用程序资源
     */
    void cleanup();
    
    /**
     * @brief 获取日志管理器
     * @return 日志管理器指针
     */
    LogManager* getLogManager() const { return m_logManager.get(); }
    
    /**
     * @brief 获取配置管理器
     * @return 配置管理器指针
     */
    ConfigManager* getConfigManager() const { return m_configManager.get(); }
    
    /**
     * @brief 获取线程管理器
     * @return 线程管理器指针
     */
    ThreadManager* getThreadManager() const { return m_threadManager.get(); }
    
    /**
     * @brief 获取数据流管理器
     * @return 数据流管理器指针
     */
    DataFlowManager* getDataFlowManager() const { return m_dataFlowManager.get(); }
    
    /**
     * @brief 获取QApplication实例
     * @return QApplication指针
     */
    QApplication* getQApplication() const { return m_app; }

signals:
    /**
     * @brief 应用程序初始化完成信号
     */
    void initialized();
    
    /**
     * @brief 应用程序即将退出信号
     */
    void aboutToQuit();

private:
    /**
     * @brief 私有构造函数（单例模式）
     * @param app QApplication指针
     */
    explicit Application(QApplication* app = nullptr);
    
    /**
     * @brief 析构函数
     */
    ~Application();
    
    // 禁用拷贝构造和赋值
    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;
    
    /**
     * @brief 初始化核心组件
     * @return 是否成功初始化
     */
    bool initCoreComponents();
    
    /**
     * @brief 初始化UI组件
     * @return 是否成功初始化
     */
    bool initUIComponents();
    
    /**
     * @brief 初始化数据流组件
     * @return 是否成功初始化
     */
    bool initDataFlowComponents();

private:
    static Application* s_instance;                    ///< 单例实例
    QApplication* m_app;                              ///< QApplication实例
    
    std::unique_ptr<LogManager> m_logManager;         ///< 日志管理器
    std::unique_ptr<ConfigManager> m_configManager;   ///< 配置管理器
    std::unique_ptr<ThreadManager> m_threadManager;   ///< 线程管理器
    std::unique_ptr<DataFlowManager> m_dataFlowManager; ///< 数据流管理器
    
    bool m_initialized;                               ///< 是否已初始化
};
