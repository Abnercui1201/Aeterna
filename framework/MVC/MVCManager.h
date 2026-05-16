#pragma once

#include <QObject>
#include <QMap>
#include <QString>
#include <memory>
#include "BaseModel.h"
#include "BaseView.h"
#include "BaseController.h"

// 前向声明，避免包含原有底层组件头文件
class LogHandler;
class ThreadPool;

/**
 * @brief MVC管理器
 * 
 * 负责管理MVC组件的生命周期和与底层组件的集成
 * 不修改原有底层组件，通过适配器模式进行集成
 */
class MVCManager : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief 获取单例实例
     * @param parent 父对象
     * @return MVC管理器实例
     */
    static MVCManager* getInstance(QObject* parent = nullptr);
    
    /**
     * @brief 析构函数
     */
    ~MVCManager();
    
    /**
     * @brief 初始化MVC管理器
     * @return 是否成功初始化
     */
    bool init();
    
    /**
     * @brief 注册模型
     * @param name 模型名称
     * @param model 模型实例
     * @return 是否注册成功
     */
    bool registerModel(const QString& name, std::shared_ptr<BaseModel> model);
    
    /**
     * @brief 注册视图
     * @param name 视图名称
     * @param view 视图实例
     * @return 是否注册成功
     */
    bool registerView(const QString& name, std::shared_ptr<BaseView> view);
    
    /**
     * @brief 注册控制器
     * @param name 控制器名称
     * @param controller 控制器实例
     * @return 是否注册成功
     */
    bool registerController(const QString& name, std::shared_ptr<BaseController> controller);
    
    /**
     * @brief 获取模型
     * @param name 模型名称
     * @return 模型实例
     */
    std::shared_ptr<BaseModel> getModel(const QString& name) const;
    
    /**
     * @brief 获取视图
     * @param name 视图名称
     * @return 视图实例
     */
    std::shared_ptr<BaseView> getView(const QString& name) const;
    
    /**
     * @brief 获取控制器
     * @param name 控制器名称
     * @return 控制器实例
     */
    std::shared_ptr<BaseController> getController(const QString& name) const;
    
    /**
     * @brief 连接MVC组件
     * @param modelName 模型名称
     * @param viewName 视图名称
     * @param controllerName 控制器名称
     * @return 是否连接成功
     */
    bool connectMVC(const QString& modelName, const QString& viewName, const QString& controllerName);
    
    /**
     * @brief 断开MVC组件连接
     * @param modelName 模型名称
     * @param viewName 视图名称
     * @param controllerName 控制器名称
     */
    void disconnectMVC(const QString& modelName, const QString& viewName, const QString& controllerName);
    
    /**
     * @brief 启动MVC组件
     * @param name 组件名称
     * @return 是否启动成功
     */
    bool startMVC(const QString& name);
    
    /**
     * @brief 停止MVC组件
     * @param name 组件名称
     */
    void stopMVC(const QString& name);
    
    /**
     * @brief 启动所有MVC组件
     */
    void startAllMVC();
    
    /**
     * @brief 停止所有MVC组件
     */
    void stopAllMVC();
    
    /**
     * @brief 获取所有注册的模型名称
     * @return 模型名称列表
     */
    QStringList getModelNames() const;
    
    /**
     * @brief 获取所有注册的视图名称
     * @return 视图名称列表
     */
    QStringList getViewNames() const;
    
    /**
     * @brief 获取所有注册的控制器名称
     * @return 控制器名称列表
     */
    QStringList getControllerNames() const;

signals:
    /**
     * @brief MVC组件注册信号
     * @param type 组件类型：model, view, controller
     * @param name 组件名称
     */
    void mvcComponentRegistered(const QString& type, const QString& name);
    
    /**
     * @brief MVC组件连接信号
     * @param modelName 模型名称
     * @param viewName 视图名称
     * @param controllerName 控制器名称
     */
    void mvcComponentsConnected(const QString& modelName, const QString& viewName, const QString& controllerName);
    
    /**
     * @brief MVC组件启动信号
     * @param name 组件名称
     */
    void mvcComponentStarted(const QString& name);
    
    /**
     * @brief MVC组件停止信号
     * @param name 组件名称
     */
    void mvcComponentStopped(const QString& name);

private:
    /**
     * @brief 私有构造函数（单例模式）
     * @param parent 父对象
     */
    explicit MVCManager(QObject* parent = nullptr);
    
    /**
     * @brief 初始化底层组件适配器
     * @return 是否成功初始化
     */
    bool initAdapters();
    
    /**
     * @brief 获取日志处理器适配器
     * @return 日志处理器指针
     */
    LogHandler* getLogHandler() const;
    
    /**
     * @brief 获取线程池适配器
     * @return 线程池指针
     */
    ThreadPool* getThreadPool() const;

private:
    static MVCManager* s_instance;                                    ///< 单例实例
    
    QMap<QString, std::shared_ptr<BaseModel>> m_models;              ///< 模型映射
    QMap<QString, std::shared_ptr<BaseView>> m_views;                ///< 视图映射
    QMap<QString, std::shared_ptr<BaseController>> m_controllers;     ///< 控制器映射
    
    QMap<QString, QString> m_modelToView;                            ///< 模型到视图的映射
    QMap<QString, QString> m_viewToController;                       ///< 视图到控制器的映射
    QMap<QString, QString> m_controllerToModel;                      ///< 控制器到模型的映射
    
    bool m_initialized;                                              ///< 是否已初始化
};
