#pragma once

#include <QObject>
#include <QVariant>
#include <QMap>
#include <QTimer>
#include <memory>

class BaseModel;
class BaseView;
class ThreadManager;

/**
 * @brief 基础控制器类
 * 
 * 提供控制器的基础功能，包括：
 * - 业务逻辑处理
 * - 模型和视图协调
 * - 异步任务管理
 * - 事件处理
 */
class BaseController : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief 构造函数
     * @param parent 父对象
     */
    explicit BaseController(QObject* parent = nullptr);
    
    /**
     * @brief 析构函数
     */
    virtual ~BaseController();
    
    /**
     * @brief 设置模型
     * @param model 数据模型
     */
    void setModel(BaseModel* model);
    
    /**
     * @brief 获取模型
     * @return 数据模型指针
     */
    BaseModel* getModel() const { return m_model; }
    
    /**
     * @brief 设置视图
     * @param view 视图
     */
    void setView(BaseView* view);
    
    /**
     * @brief 获取视图
     * @return 视图指针
     */
    BaseView* getView() const { return m_view; }
    
    /**
     * @brief 初始化控制器
     * @return 是否成功初始化
     */
    virtual bool init();
    
    /**
     * @brief 启动控制器
     */
    virtual void start();
    
    /**
     * @brief 停止控制器
     */
    virtual void stop();
    
    /**
     * @brief 处理用户操作
     * @param action 操作名称
     * @param data 操作数据
     * @return 是否处理成功
     */
    virtual bool handleAction(const QString& action, const QVariant& data = QVariant());
    
    /**
     * @brief 处理业务逻辑
     * @param operation 操作名称
     * @param data 操作数据
     * @return 处理结果
     */
    virtual QVariant processBusinessLogic(const QString& operation, const QVariant& data = QVariant());
    
    /**
     * @brief 异步执行任务
     * @param task 任务函数
     * @param callback 完成回调
     */
    void executeAsync(std::function<void()> task, std::function<void()> callback = nullptr);
    
    /**
     * @brief 异步执行带返回值的任务
     * @param task 任务函数
     * @param callback 完成回调
     */
    template<typename F, typename... Args>
    void executeAsyncWithResult(F&& f, Args&&... args, std::function<void()> callback = nullptr);
    
    /**
     * @brief 设置定时任务
     * @param interval 间隔（毫秒）
     * @param task 任务函数
     * @return 定时器ID
     */
    int setTimer(int interval, std::function<void()> task);
    
    /**
     * @brief 清除定时任务
     * @param timerId 定时器ID
     */
    void clearTimer(int timerId);
    
    /**
     * @brief 设置单次定时任务
     * @param delay 延迟（毫秒）
     * @param task 任务函数
     * @return 定时器ID
     */
    int setSingleShotTimer(int delay, std::function<void()> task);

signals:
    /**
     * @brief 操作完成信号
     * @param action 操作名称
     * @param success 是否成功
     * @param result 操作结果
     * @param error 错误信息（如果失败）
     */
    void actionCompleted(const QString& action, bool success, const QVariant& result = QVariant(), const QString& error = QString());
    
    /**
     * @brief 业务逻辑处理完成信号
     * @param operation 操作名称
     * @param result 处理结果
     */
    void businessLogicCompleted(const QString& operation, const QVariant& result);
    
    /**
     * @brief 控制器状态变更信号
     * @param state 新状态
     */
    void controllerStateChanged(const QString& state);
    
    /**
     * @brief 错误信号
     * @param error 错误信息
     * @param details 错误详情
     */
    void errorOccurred(const QString& error, const QString& details = QString());

protected:
    /**
     * @brief 初始化业务逻辑
     * 子类应该重写此方法来初始化特定的业务逻辑
     */
    virtual void initBusinessLogic() {}
    
    /**
     * @brief 清理业务逻辑
     * 子类应该重写此方法来清理特定的业务逻辑
     */
    virtual void cleanupBusinessLogic() {}
    
    /**
     * @brief 验证操作权限
     * @param action 操作名称
     * @param data 操作数据
     * @return 是否有权限
     */
    virtual bool validateAction(const QString& action, const QVariant& data = QVariant());
    
    /**
     * @brief 记录操作日志
     * @param action 操作名称
     * @param data 操作数据
     * @param result 操作结果
     */
    virtual void logAction(const QString& action, const QVariant& data = QVariant(), const QVariant& result = QVariant());

protected slots:
    /**
     * @brief 模型数据变更处理
     * @param key 数据键
     * @param oldValue 旧值
     * @param newValue 新值
     */
    virtual void onModelDataChanged(const QString& key, const QVariant& oldValue, const QVariant& newValue);
    
    /**
     * @brief 视图事件处理
     * @param event 事件名称
     * @param data 事件数据
     */
    virtual void onViewEvent(const QString& event, const QVariant& data = QVariant());

private slots:
    /**
     * @brief 定时任务执行
     * @param timerId 定时器ID
     */
    void onTimerTimeout(int timerId);

protected:
    BaseModel* m_model;                                    ///< 数据模型
    BaseView* m_view;                                      ///< 视图

private:
    ThreadManager* m_threadManager;                        ///< 线程管理器
    QMap<int, QTimer*> m_timers;                           ///< 定时器映射
    QMap<int, std::function<void()>> m_timerTasks;         ///< 定时任务映射
    int m_nextTimerId;                                     ///< 下一个定时器ID
    bool m_initialized;                                    ///< 是否已初始化
    bool m_running;                                        ///< 是否正在运行
};
