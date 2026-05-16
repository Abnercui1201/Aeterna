#pragma once

#include <QObject>
#include <QApplication>
#include <QMainWindow>
#include <memory>

class LogManager;
class ConfigManager;
class ThreadManager;
class DataFlowManager;
class StationGroupExecutor;
class SystemStateManager;
class MotionHandlerBridge;
class SimulationEngine;
class PluginManager;
class CommandRouter;
class MainWindow;

class Application : public QObject
{
    Q_OBJECT

public:
    static Application* getInstance(QApplication* app = nullptr);

    bool init(const QString& configFile = "config.json");
    void cleanup();

    LogManager* getLogManager() const { return m_logManager.get(); }
    ConfigManager* getConfigManager() const { return m_configManager.get(); }
    ThreadManager* getThreadManager() const { return m_threadManager.get(); }
    DataFlowManager* getDataFlowManager() const { return m_dataFlowManager.get(); }
    StationGroupExecutor* getStationGroupExecutor() const { return m_stationGroupExecutor; }
    SystemStateManager* getSystemStateManager() const { return m_systemStateManager; }
    MotionHandlerBridge* getMotionHandlerBridge() const { return m_motionBridge; }
    SimulationEngine* getSimulationEngine() const { return m_simEngine; }
    PluginManager* getPluginManager() const { return m_pluginManager; }
    CommandRouter* getCommandRouter() const { return m_commandRouter; }
    QApplication* getQApplication() const { return m_app; }

    void showMainWindow();

signals:
    void initialized();
    void aboutToQuit();

private:
    explicit Application(QApplication* app = nullptr);
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    bool initCoreComponents();
    bool initEngineComponents();
    bool initUIComponents();
    bool initDataFlowComponents();
    void registerServices();

    static Application* s_instance;
    QApplication* m_app;

    std::unique_ptr<LogManager> m_logManager;
    std::unique_ptr<ConfigManager> m_configManager;
    std::unique_ptr<ThreadManager> m_threadManager;
    std::unique_ptr<DataFlowManager> m_dataFlowManager;

    StationGroupExecutor* m_stationGroupExecutor = nullptr;
    SystemStateManager* m_systemStateManager = nullptr;
    MotionHandlerBridge* m_motionBridge = nullptr;
    SimulationEngine* m_simEngine = nullptr;
    PluginManager* m_pluginManager = nullptr;
    CommandRouter* m_commandRouter = nullptr;

    MainWindow* m_mainWindow = nullptr;
    bool m_initialized;
};
