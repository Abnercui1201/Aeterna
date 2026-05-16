#include "StepManager.h"
#include <QDebug>
#include <QThread>
#include <QCoreApplication>

StepManager::StepManager(QObject* parent)
    : QObject(parent), m_currentIndex(-1), m_running(false), m_paused(false)
{
    m_pollTimer = new QTimer(this);
    m_pollTimer->setInterval(50);  // 50ms polling
    connect(m_pollTimer, &QTimer::timeout, this, &StepManager::checkStepCompletion);
    
    m_timeoutTimer = new QTimer(this);
    m_timeoutTimer->setSingleShot(true);
    connect(m_timeoutTimer, &QTimer::timeout, this, &StepManager::handleTimeout);
}

StepManager::~StepManager()
{
    stop();
    // 卸载所有插件
    for (const QString& name : m_pluginLoaders.keys()) {
        unloadPlugin(name);
    }
}

// ==================== 插件管理 ====================

bool StepManager::loadPlugin(const QString& path)
{
    QPluginLoader* loader = new QPluginLoader(path, this);
    if (!loader->load()) {
        qWarning() << "Failed to load plugin:" << loader->errorString();
        delete loader;
        return false;
    }
    
    QObject* instance = loader->instance();
    if (!instance) {
        qWarning() << "Failed to get plugin instance";
        loader->unload();
        delete loader;
        return false;
    }
    
    IStepSequencePlugin* plugin = qobject_cast<IStepSequencePlugin*>(instance);
    if (!plugin) {
        qWarning() << "Plugin does not implement IStepSequencePlugin";
        loader->unload();
        delete loader;
        return false;
    }
    
    if (!plugin->initialize(QVariantMap())) {
        qWarning() << "Plugin initialization failed";
        loader->unload();
        delete loader;
        return false;
    }
    
    // 注册处理器
    QString pluginName = plugin->name();
    for (IStepHandler* handler : plugin->handlers()) {
        if (handler) {
            QString type = handler->stepType();
            m_handlers[type] = handler;
            qDebug() << "Registered handler:" << type << "from" << pluginName;
        }
    }
    
    m_pluginLoaders[pluginName] = loader;
    m_plugins[pluginName] = plugin;
    
    emit pluginLoaded(pluginName);
    qDebug() << "Plugin loaded successfully:" << pluginName << "v" << plugin->version();
    return true;
}

void StepManager::unloadPlugin(const QString& name)
{
    if (!m_pluginLoaders.contains(name)) return;
    
    IStepSequencePlugin* plugin = m_plugins[name];
    
    // 注销处理器
    for (IStepHandler* handler : plugin->handlers()) {
        if (handler) {
            m_handlers.remove(handler->stepType());
        }
    }
    
    plugin->release();
    
    QPluginLoader* loader = m_pluginLoaders[name];
    loader->unload();
    delete loader;
    
    m_pluginLoaders.remove(name);
    m_plugins.remove(name);
    
    emit pluginUnloaded(name);
}

QStringList StepManager::loadedPlugins() const
{
    return m_pluginLoaders.keys();
}

// ==================== 步骤序列管理 ====================

void StepManager::setSteps(const QList<StepDefinition>& steps)
{
    if (m_running) {
        qWarning() << "Cannot modify steps while running";
        return;
    }
    m_steps = steps;
    m_currentIndex = -1;
}

void StepManager::addStep(const StepDefinition& step)
{
    if (m_running) {
        qWarning() << "Cannot add steps while running";
        return;
    }
    m_steps.append(step);
}

void StepManager::clearSteps()
{
    if (m_running) {
        qWarning() << "Cannot clear steps while running";
        return;
    }
    m_steps.clear();
    m_currentIndex = -1;
}

void StepManager::insertStep(int index, const StepDefinition& step)
{
    if (m_running) {
        qWarning() << "Cannot insert steps while running";
        return;
    }
    if (index < 0 || index > m_steps.size()) return;
    m_steps.insert(index, step);
    if (m_currentIndex >= index) {
        m_currentIndex++;
    }
}

void StepManager::removeStep(int index)
{
    if (m_running) {
        qWarning() << "Cannot remove steps while running";
        return;
    }
    if (index < 0 || index >= m_steps.size()) return;
    m_steps.removeAt(index);
    if (m_currentIndex > index) {
        m_currentIndex--;
    }
}

// ==================== 执行控制 ====================

void StepManager::start()
{
    if (m_steps.isEmpty()) {
        qWarning() << "No steps to execute";
        return;
    }
    if (m_running) {
        qWarning() << "Already running";
        return;
    }
    
    m_running = true;
    m_paused = false;
    m_abortRequested = false;
    m_currentIndex = 0;
    
    emit sequenceStarted();
    setStatus("Running");
    
    executeNextStep();
}

void StepManager::pause()
{
    if (!m_running || m_paused) return;
    
    m_paused = true;
    m_pollTimer->stop();
    m_timeoutTimer->stop();
    
    setStatus("Paused");
    emit statusChanged("Paused");
}

void StepManager::resume()
{
    if (!m_running || !m_paused) return;
    
    m_paused = false;
    setStatus("Running");
    
    // 恢复当前步骤的轮询
    if (m_currentHandler && !m_currentHandler->isComplete(m_currentContext)) {
        m_pollTimer->start();
    } else {
        executeNextStep();
    }
}

void StepManager::stop()
{
    if (!m_running) return;
    
    m_running = false;
    m_paused = false;
    m_pollTimer->stop();
    m_timeoutTimer->stop();
    
    // 中止当前步骤
    if (m_currentHandler) {
        m_currentHandler->abort();
        emit stepAborted(m_currentIndex);
    }
    
    m_currentIndex = -1;
    m_currentHandler = nullptr;
    
    setStatus("Stopped");
    emit sequenceAborted();
}

void StepManager::stepForward()
{
    if (!m_running) {
        m_running = true;
        m_currentIndex = 0;
        emit sequenceStarted();
    }
    
    if (m_paused) {
        m_paused = false;
    }
    
    executeNextStep();
}

void StepManager::skipTo(int index)
{
    if (!m_running) {
        qWarning() << "Cannot skip when not running";
        return;
    }
    
    if (index < 0 || index >= m_steps.size()) {
        qWarning() << "Invalid step index:" << index;
        return;
    }
    
    // 停止当前步骤
    if (m_currentHandler) {
        m_currentHandler->abort();
    }
    
    m_pollTimer->stop();
    m_timeoutTimer->stop();
    
    m_currentIndex = index;
    executeNextStep();
}

// ==================== 状态查询 ====================

QStringList StepManager::availableStepTypes() const
{
    return m_handlers.keys();
}

bool StepManager::validateStep(const StepDefinition& step, QString& error) const
{
    IStepHandler* handler = findHandler(step.type);
    if (!handler) {
        error = QString("Unknown step type: %1").arg(step.type);
        return false;
    }
    return handler->validate(step.parameters, error);
}

// ==================== 内部实现 ====================

IStepHandler* StepManager::findHandler(const QString& stepType) const
{
    return m_handlers.value(stepType, nullptr);
}

void StepManager::setStatus(const QString& status)
{
    m_status = status;
    emit statusChanged(status);
}

void StepManager::executeNextStep()
{
    if (m_abortRequested) {
        stop();
        return;
    }
    
    if (m_currentIndex >= m_steps.size()) {
        // 序列完成
        setStatus("Finished");
        m_running = false;
        emit sequenceFinished(true);
        return;
    }
    
    const StepDefinition& stepDef = m_steps[m_currentIndex];
    
    // 查找处理器
    IStepHandler* handler = findHandler(stepDef.type);
    if (!handler) {
        QString error = QString("No handler for step type: %1").arg(stepDef.type);
        qWarning() << error;
        emit errorOccurred(m_currentIndex, error);
        
        if (!stepDef.skipOnError) {
            stop();
            emit sequenceFinished(false);
            return;
        }
        // 跳过错误
        m_currentIndex++;
        executeNextStep();
        return;
    }
    
    // 准备上下文
    m_currentHandler = handler;
    m_currentContext.stepIndex = m_currentIndex;
    m_currentContext.stepType = stepDef.type;
    m_currentContext.parameters = stepDef.parameters;
    
    // 设置超时
    int timeout = stepDef.timeoutMs > 0 ? stepDef.timeoutMs : 30000;
    m_timeoutTimer->setInterval(timeout);
    m_timeoutTimer->start();
    
    // 执行步骤
    emit stepStarted(m_currentIndex, stepDef.type, stepDef.name);
    setStatus(QString("Executing: %1").arg(stepDef.name));
    
    StepResult result = handler->execute(m_currentContext);
    m_lastResult = result;
    
    if (!result.success) {
        // 执行失败
        m_pollTimer->stop();
        m_timeoutTimer->stop();
        emit errorOccurred(m_currentIndex, result.message);
        
        if (!stepDef.skipOnError) {
            stop();
            emit sequenceFinished(false);
            return;
        }
    }
    
    // 检查是否立即完成
    if (handler->isComplete(m_currentContext)) {
        onStepCompleted();
    } else {
        // 异步步骤 - 开始轮询
        m_pollTimer->start();
    }
}

void StepManager::checkStepCompletion()
{
    if (!m_currentHandler) return;
    
    if (m_currentHandler->isComplete(m_currentContext)) {
        onStepCompleted();
    }
}

void StepManager::onStepCompleted()
{
    m_pollTimer->stop();
    m_timeoutTimer->stop();
    
    if (m_currentIndex < m_steps.size()) {
        emit stepFinished(m_currentIndex, m_lastResult);
    }
    
    // 检查是否有延迟
    const StepDefinition& stepDef = m_steps[m_currentIndex];
    int delayMs = stepDef.parameters.value("delayMs", 0).toInt();
    
    m_currentIndex++;
    emit progressChanged(m_currentIndex, m_steps.size());
    
    if (delayMs > 0) {
        setStatus(QString("Dwell: %1ms").arg(delayMs));
        QTimer::singleShot(delayMs, this, &StepManager::executeNextStep);
    } else {
        executeNextStep();
    }
}

void StepManager::handleTimeout()
{
    qWarning() << "Step timeout at index:" << m_currentIndex;
    emit errorOccurred(m_currentIndex, "Step execution timeout");
    
    if (m_currentHandler) {
        m_currentHandler->abort();
    }
    
    if (m_currentIndex < m_steps.size() && m_steps[m_currentIndex].skipOnError) {
        m_currentIndex++;
        executeNextStep();
    } else {
        stop();
        emit sequenceFinished(false);
    }
}
