#ifndef STEPMANAGER_H
#define STEPMANAGER_H

#include <QObject>
#include <QList>
#include <QTimer>
#include <QMap>
#include <QPluginLoader>
#include "shared/IStepSequence.h"

struct StepDefinition {
    QString type;
    QString name;
    QVariantMap parameters;
    int timeoutMs;
    bool skipOnError;
    
    StepDefinition() : timeoutMs(30000), skipOnError(false) {}
};

/**
 * @brief 步骤管理器 - 核心调度器
 * 负责加载插件、调度步骤执行、管理状态
 */
class StepManager : public QObject {
    Q_OBJECT
public:
    explicit StepManager(QObject* parent = nullptr);
    ~StepManager();
    
    // 插件管理
    bool loadPlugin(const QString& path);
    void unloadPlugin(const QString& name);
    QStringList loadedPlugins() const;
    
    // 步骤序列管理
    void setSteps(const QList<StepDefinition>& steps);
    void addStep(const StepDefinition& step);
    void clearSteps();
    void insertStep(int index, const StepDefinition& step);
    void removeStep(int index);
    
    // 执行控制
    void start();
    void pause();
    void resume();
    void stop();
    void stepForward();  // 单步执行
    void skipTo(int index);  // 跳转到指定步骤
    
    // 状态查询
    bool isRunning() const { return m_running; }
    bool isPaused() const { return m_paused; }
    int currentStepIndex() const { return m_currentIndex; }
    int totalSteps() const { return m_steps.size(); }
    QString currentStatus() const { return m_status; }
    StepResult lastResult() const { return m_lastResult; }
    
    // 获取可用的步骤类型
    QStringList availableStepTypes() const;
    
    // 验证步骤是否有效
    bool validateStep(const StepDefinition& step, QString& error) const;
    
signals:
    void sequenceStarted();
    void sequenceFinished(bool success);
    void sequenceAborted();
    
    void stepStarted(int index, const QString& type, const QString& name);
    void stepFinished(int index, const StepResult& result);
    void stepAborted(int index);
    
    void progressChanged(int current, int total);
    void statusChanged(const QString& status);
    void errorOccurred(int index, const QString& error);
    
    // 插件相关
    void pluginLoaded(const QString& name);
    void pluginUnloaded(const QString& name);
    
private slots:
    void executeNextStep();
    void checkStepCompletion();
    void handleTimeout();
    void onStepCompleted();
    
private:
    // 执行器
    IStepHandler* findHandler(const QString& stepType) const;
    void setStatus(const QString& status);
    
    // 步骤存储
    QList<StepDefinition> m_steps;
    int m_currentIndex = -1;
    
    // 状态
    bool m_running = false;
    bool m_paused = false;
    bool m_abortRequested = false;
    QString m_status;
    StepResult m_lastResult;
    
    // 插件管理
    QMap<QString, QPluginLoader*> m_pluginLoaders;
    QMap<QString, IStepSequencePlugin*> m_plugins;
    QMap<QString, IStepHandler*> m_handlers;  // type -> handler
    
    // 当前执行
    IStepHandler* m_currentHandler = nullptr;
    StepContext m_currentContext;
    
    // 定时器
    QTimer* m_pollTimer = nullptr;
    QTimer* m_timeoutTimer = nullptr;
};

#endif // STEPMANAGER_H
