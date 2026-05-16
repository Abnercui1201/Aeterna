#pragma once

#include <QObject>
#include <QVariant>
#include <QMap>
#include <QMutex>
#include <QTimer>
#include <functional>

/**
 * @brief 基础模型类
 * 
 * 提供数据模型的基础功能，包括：
 * - 数据存储和管理
 * - 数据变更通知
 * - 数据验证
 * - 自动保存
 */
class BaseModel : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief 构造函数
     * @param parent 父对象
     */
    explicit BaseModel(QObject* parent = nullptr);
    
    /**
     * @brief 析构函数
     */
    virtual ~BaseModel();
    
    /**
     * @brief 设置数据
     * @param key 数据键
     * @param value 数据值
     * @param notify 是否发送变更通知，默认为true
     * @return 是否设置成功
     */
    bool setData(const QString& key, const QVariant& value, bool notify = true);
    
    /**
     * @brief 获取数据
     * @param key 数据键
     * @param defaultValue 默认值
     * @return 数据值
     */
    QVariant getData(const QString& key, const QVariant& defaultValue = QVariant()) const;
    
    /**
     * @brief 检查数据是否存在
     * @param key 数据键
     * @return 是否存在
     */
    bool hasData(const QString& key) const;
    
    /**
     * @brief 移除数据
     * @param key 数据键
     * @return 是否移除成功
     */
    bool removeData(const QString& key);
    
    /**
     * @brief 获取所有数据
     * @return 数据映射
     */
    QMap<QString, QVariant> getAllData() const;
    
    /**
     * @brief 批量设置数据
     * @param data 数据映射
     * @param notify 是否发送变更通知，默认为true
     * @return 是否设置成功
     */
    bool setDataBatch(const QMap<QString, QVariant>& data, bool notify = true);
    
    /**
     * @brief 清空所有数据
     * @param notify 是否发送变更通知，默认为true
     */
    void clearData(bool notify = true);
    
    /**
     * @brief 设置数据验证器
     * @param key 数据键
     * @param validator 验证函数
     */
    void setValidator(const QString& key, std::function<bool(const QVariant&)> validator);
    
    /**
     * @brief 启用自动保存
     * @param interval 保存间隔（毫秒），0表示禁用
     */
    void enableAutoSave(int interval = 5000);
    
    /**
     * @brief 禁用自动保存
     */
    void disableAutoSave();
    
    /**
     * @brief 手动保存数据
     * @return 是否保存成功
     */
    virtual bool saveData();
    
    /**
     * @brief 加载数据
     * @return 是否加载成功
     */
    virtual bool loadData();

signals:
    /**
     * @brief 数据变更信号
     * @param key 数据键
     * @param oldValue 旧值
     * @param newValue 新值
     */
    void dataChanged(const QString& key, const QVariant& oldValue, const QVariant& newValue);
    
    /**
     * @brief 数据批量变更信号
     * @param changedData 变更的数据
     */
    void dataBatchChanged(const QMap<QString, QVariant>& changedData);
    
    /**
     * @brief 数据验证失败信号
     * @param key 数据键
     * @param value 数据值
     * @param error 错误信息
     */
    void dataValidationFailed(const QString& key, const QVariant& value, const QString& error);
    
    /**
     * @brief 数据保存完成信号
     * @param success 是否成功
     * @param error 错误信息（如果失败）
     */
    void dataSaved(bool success, const QString& error = QString());
    
    /**
     * @brief 数据加载完成信号
     * @param success 是否成功
     * @param error 错误信息（如果失败）
     */
    void dataLoaded(bool success, const QString& error = QString());

protected:
    /**
     * @brief 数据验证
     * @param key 数据键
     * @param value 数据值
     * @return 验证结果和错误信息
     */
    virtual std::pair<bool, QString> validateData(const QString& key, const QVariant& value);
    
    /**
     * @brief 数据变更前的处理
     * @param key 数据键
     * @param oldValue 旧值
     * @param newValue 新值
     * @return 是否允许变更
     */
    virtual bool beforeDataChange(const QString& key, const QVariant& oldValue, const QVariant& newValue);
    
    /**
     * @brief 数据变更后的处理
     * @param key 数据键
     * @param oldValue 旧值
     * @param newValue 新值
     */
    virtual void afterDataChange(const QString& key, const QVariant& oldValue, const QVariant& newValue);

private slots:
    /**
     * @brief 自动保存定时器触发
     */
    void onAutoSaveTimer();

private:
    QMap<QString, QVariant> m_data;                                    ///< 数据存储
    QMap<QString, std::function<bool(const QVariant&)>> m_validators;  ///< 数据验证器
    mutable QMutex m_dataMutex;                                        ///< 数据互斥锁
    QTimer* m_autoSaveTimer;                                           ///< 自动保存定时器
    bool m_autoSaveEnabled;                                            ///< 是否启用自动保存
};
