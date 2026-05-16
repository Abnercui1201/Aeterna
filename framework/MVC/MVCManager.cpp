#include "MVCManager.h"
#include "BaseModel.h"
#include "BaseView.h"
#include "BaseController.h"
#include <QDebug>
#include <QApplication>

// 前向声明的实现 - 通过全局函数获取底层组件
// 这些函数将在框架初始化时设置
static LogHandler* g_logHandler = nullptr;
static ThreadPool* g_threadPool = nullptr;

// 设置底层组件的全局函数（由Application类调用）
void setGlobalLogHandler(LogHandler* handler) { g_logHandler = handler; }
void setGlobalThreadPool(ThreadPool* pool) { g_threadPool = pool; }

// 初始化静态成员
MVCManager* MVCManager::s_instance = nullptr;

MVCManager* MVCManager::getInstance(QObject* parent)
{
    if (!s_instance) {
        s_instance = new MVCManager(parent);
    }
    return s_instance;
}

MVCManager::MVCManager(QObject* parent)
    : QObject(parent)
    , m_initialized(false)
{
    qDebug() << "MVCManager instance created";
}

MVCManager::~MVCManager()
{
    stopAllMVC();
    qDebug() << "MVCManager instance destroyed";
}

bool MVCManager::init()
{
    if (m_initialized) {
        qWarning() << "MVCManager already initialized";
        return true;
    }
    
    qDebug() << "Initializing MVCManager...";
    
    try {
        // 初始化适配器
        if (!initAdapters()) {
            qCritical() << "Failed to initialize adapters";
            return false;
        }
        
        m_initialized = true;
        qDebug() << "MVCManager initialized successfully";
        return true;
    }
    catch (const std::exception& ex) {
        qCritical() << "Exception in MVCManager::init():" << ex.what();
        return false;
    }
    catch (...) {
        qCritical() << "Unknown exception in MVCManager::init()";
        return false;
    }
}

bool MVCManager::initAdapters()
{
    qDebug() << "Initializing MVC adapters...";
    
    // 检查底层组件是否可用
    if (!g_logHandler) {
        qWarning() << "LogHandler not available, MVC logging will be limited";
    }
    
    if (!g_threadPool) {
        qWarning() << "ThreadPool not available, MVC async operations will be limited";
    }
    
    qDebug() << "MVC adapters initialized";
    return true;
}

LogHandler* MVCManager::getLogHandler() const
{
    return g_logHandler;
}

ThreadPool* MVCManager::getThreadPool() const
{
    return g_threadPool;
}

bool MVCManager::registerModel(const QString& name, std::shared_ptr<BaseModel> model)
{
    if (name.isEmpty() || !model) {
        qWarning() << "Invalid model name or model instance";
        return false;
    }
    
    if (m_models.contains(name)) {
        qWarning() << "Model already registered:" << name;
        return false;
    }
    
    m_models[name] = model;
    emit mvcComponentRegistered("model", name);
    
    qDebug() << "Model registered:" << name;
    return true;
}

bool MVCManager::registerView(const QString& name, std::shared_ptr<BaseView> view)
{
    if (name.isEmpty() || !view) {
        qWarning() << "Invalid view name or view instance";
        return false;
    }
    
    if (m_views.contains(name)) {
        qWarning() << "View already registered:" << name;
        return false;
    }
    
    m_views[name] = view;
    emit mvcComponentRegistered("view", name);
    
    qDebug() << "View registered:" << name;
    return true;
}

bool MVCManager::registerController(const QString& name, std::shared_ptr<BaseController> controller)
{
    if (name.isEmpty() || !controller) {
        qWarning() << "Invalid controller name or controller instance";
        return false;
    }
    
    if (m_controllers.contains(name)) {
        qWarning() << "Controller already registered:" << name;
        return false;
    }
    
    m_controllers[name] = controller;
    emit mvcComponentRegistered("controller", name);
    
    qDebug() << "Controller registered:" << name;
    return true;
}

std::shared_ptr<BaseModel> MVCManager::getModel(const QString& name) const
{
    return m_models.value(name, nullptr);
}

std::shared_ptr<BaseView> MVCManager::getView(const QString& name) const
{
    return m_views.value(name, nullptr);
}

std::shared_ptr<BaseController> MVCManager::getController(const QString& name) const
{
    return m_controllers.value(name, nullptr);
}

bool MVCManager::connectMVC(const QString& modelName, const QString& viewName, const QString& controllerName)
{
    auto model = getModel(modelName);
    auto view = getView(viewName);
    auto controller = getController(controllerName);
    
    if (!model || !view || !controller) {
        qWarning() << "Cannot connect MVC components - missing components";
        return false;
    }
    
    // 连接模型和视图
    view->setModel(model.get());
    
    // 连接控制器和模型
    controller->setModel(model.get());
    
    // 连接控制器和视图
    controller->setView(view.get());
    
    // 记录连接关系
    m_modelToView[modelName] = viewName;
    m_viewToController[viewName] = controllerName;
    m_controllerToModel[controllerName] = modelName;
    
    emit mvcComponentsConnected(modelName, viewName, controllerName);
    
    qDebug() << "MVC components connected:" << modelName << "->" << viewName << "->" << controllerName;
    return true;
}

void MVCManager::disconnectMVC(const QString& modelName, const QString& viewName, const QString& controllerName)
{
    auto model = getModel(modelName);
    auto view = getView(viewName);
    auto controller = getController(controllerName);
    
    if (model && view) {
        view->setModel(nullptr);
    }
    
    if (controller && model) {
        controller->setModel(nullptr);
    }
    
    if (controller && view) {
        controller->setView(nullptr);
    }
    
    // 清除连接关系
    m_modelToView.remove(modelName);
    m_viewToController.remove(viewName);
    m_controllerToModel.remove(controllerName);
    
    qDebug() << "MVC components disconnected:" << modelName << "->" << viewName << "->" << controllerName;
}

bool MVCManager::startMVC(const QString& name)
{
    // 尝试启动控制器
    auto controller = getController(name);
    if (controller) {
        controller->start();
        emit mvcComponentStarted(name);
        return true;
    }
    
    // 尝试启动视图
    auto view = getView(name);
    if (view) {
        view->show();
        emit mvcComponentStarted(name);
        return true;
    }
    
    // 尝试启动模型
    auto model = getModel(name);
    if (model) {
        // 模型通常不需要显式启动
        emit mvcComponentStarted(name);
        return true;
    }
    
    qWarning() << "MVC component not found:" << name;
    return false;
}

void MVCManager::stopMVC(const QString& name)
{
    // 尝试停止控制器
    auto controller = getController(name);
    if (controller) {
        controller->stop();
        emit mvcComponentStopped(name);
        return;
    }
    
    // 尝试隐藏视图
    auto view = getView(name);
    if (view) {
        view->hide();
        emit mvcComponentStopped(name);
        return;
    }
    
    // 模型通常不需要显式停止
    auto model = getModel(name);
    if (model) {
        emit mvcComponentStopped(name);
        return;
    }
    
    qWarning() << "MVC component not found:" << name;
}

void MVCManager::startAllMVC()
{
    qDebug() << "Starting all MVC components...";
    
    // 启动所有控制器
    for (auto it = m_controllers.begin(); it != m_controllers.end(); ++it) {
        it.value()->start();
        emit mvcComponentStarted(it.key());
    }
    
    // 显示所有视图
    for (auto it = m_views.begin(); it != m_views.end(); ++it) {
        it.value()->show();
        emit mvcComponentStarted(it.key());
    }
    
    qDebug() << "All MVC components started";
}

void MVCManager::stopAllMVC()
{
    qDebug() << "Stopping all MVC components...";
    
    // 停止所有控制器
    for (auto it = m_controllers.begin(); it != m_controllers.end(); ++it) {
        it.value()->stop();
        emit mvcComponentStopped(it.key());
    }
    
    // 隐藏所有视图
    for (auto it = m_views.begin(); it != m_views.end(); ++it) {
        it.value()->hide();
        emit mvcComponentStopped(it.key());
    }
    
    qDebug() << "All MVC components stopped";
}

QStringList MVCManager::getModelNames() const
{
    return m_models.keys();
}

QStringList MVCManager::getViewNames() const
{
    return m_views.keys();
}

QStringList MVCManager::getControllerNames() const
{
    return m_controllers.keys();
}
