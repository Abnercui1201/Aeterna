#pragma once

#include <QWidget>
#include <QVariant>
#include <QMap>
#include <QTimer>
#include <memory>

class BaseModel;
class BaseController;

/**
 * @brief 基础视图类
 * 
 * 提供视图的基础功能，包括：
 * - 数据绑定
 * - 界面更新
 * - 用户交互处理
 * - 生命周期管理
 */
class BaseView : public QWidget
{
    Q_OBJECT

public:
    /**
     * @brief 构造函数
     * @param parent 父窗口
     */
    explicit BaseView(QWidget* parent = nullptr);
    
    /**
     * @brief 析构函数
     */
    virtual ~BaseView();
    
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
     * @brief 设置控制器
     * @param controller 控制器
     */
    void setController(BaseController* controller);
    
    /**
     * @brief 获取控制器
     * @return 控制器指针
     */
    BaseController* getController() const { return m_controller; }
    
    /**
     * @brief 绑定数据到界面元素
     * @param key 数据键
     * @param widget 界面元素
     * @param property 属性名
     */
    void bindData(const QString& key, QWidget* widget, const QString& property = "text");
    
    /**
     * @brief 解绑数据
     * @param key 数据键
     */
    void unbindData(const QString& key);
    
    /**
     * @brief 更新界面
     * @param key 数据键，为空则更新所有绑定的数据
     */
    void updateView(const QString& key = QString());
    
    /**
     * @brief 启用自动更新
     * @param interval 更新间隔（毫秒），0表示禁用
     */
    void enableAutoUpdate(int interval = 1000);
    
    /**
     * @brief 禁用自动更新
     */
    void disableAutoUpdate();
    
    /**
     * @brief 显示消息
     * @param message 消息内容
     * @param type 消息类型：info, warning, error, success
     */
    void showMessage(const QString& message, const QString& type = "info");
    
    /**
     * @brief 显示加载状态
     * @param loading 是否显示加载状态
     * @param message 加载消息
     */
    void showLoading(bool loading, const QString& message = "加载中...");

signals:
    /**
     * @brief 用户操作信号
     * @param action 操作名称
     * @param data 操作数据
     */
    void userAction(const QString& action, const QVariant& data = QVariant());
    
    /**
     * @brief 界面事件信号
     * @param event 事件名称
     * @param data 事件数据
     */
    void viewEvent(const QString& event, const QVariant& data = QVariant());

protected:
    /**
     * @brief 初始化界面
     * 子类应该重写此方法来设置界面元素
     */
    virtual void initUI() {}
    
    /**
     * @brief 设置界面样式
     * 子类可以重写此方法来设置自定义样式
     */
    virtual void setupStyle() {}
    
    /**
     * @brief 连接信号槽
     * 子类应该重写此方法来连接界面信号
     */
    virtual void connectSignals() {}
    
    /**
     * @brief 数据变更处理
     * @param key 数据键
     * @param value 数据值
     */
    virtual void onDataChanged(const QString& key, const QVariant& value);
    
    /**
     * @brief 界面显示事件
     */
    virtual void onViewShown();
    
    /**
     * @brief 界面隐藏事件
     */
    virtual void onViewHidden();
    
    /**
     * @brief 界面关闭事件
     */
    virtual void onViewClosed();

protected slots:
    /**
     * @brief 处理用户操作
     * @param action 操作名称
     * @param data 操作数据
     */
    virtual void handleUserAction(const QString& action, const QVariant& data = QVariant());
    
    /**
     * @brief 处理界面事件
     * @param event 事件名称
     * @param data 事件数据
     */
    virtual void handleViewEvent(const QString& event, const QVariant& data = QVariant());

private slots:
    /**
     * @brief 模型数据变更处理
     * @param key 数据键
     * @param oldValue 旧值
     * @param newValue 新值
     */
    void onModelDataChanged(const QString& key, const QVariant& oldValue, const QVariant& newValue);
    
    /**
     * @brief 自动更新定时器触发
     */
    void onAutoUpdateTimer();

private:
    /**
     * @brief 更新绑定的界面元素
     * @param key 数据键
     * @param value 数据值
     */
    void updateBoundWidget(const QString& key, const QVariant& value);

protected:
    BaseModel* m_model;                                    ///< 数据模型
    BaseController* m_controller;                          ///< 控制器
    QMap<QString, QPair<QWidget*, QString>> m_dataBindings; ///< 数据绑定映射
    QTimer* m_autoUpdateTimer;                             ///< 自动更新定时器
    bool m_autoUpdateEnabled;                              ///< 是否启用自动更新
};
