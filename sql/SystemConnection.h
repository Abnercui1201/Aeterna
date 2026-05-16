#pragma once

#include "SQLiteConnection.h"

/**
 * @brief 系统数据特定的数据库连接类
 * 
 * 该类提供对系统配置数据的特定操作
 */
class SystemConnection : public SQLiteConnection {
    Q_OBJECT
    
public:
    /**
     * @brief 构造函数
     * @param parent 父对象
     */
    explicit SystemConnection(QObject* parent = nullptr);
    
    /**
     * @brief 更新系统属性
     * @param propertyName 属性名
     * @param propertyValue 属性值
     * @param timestamp 时间戳
     * @return 是否成功
     */
    bool updateProperty(const QString& propertyName, const QString& propertyValue, 
                       const QDateTime& timestamp = QDateTime::currentDateTime());
    
    /**
     * @brief 获取系统属性
     * @param propertyName 属性名
     * @return 属性值，如果不存在则返回空字符串
     */
    QString getProperty(const QString& propertyName);
    
    /**
     * @brief 确保系统属性表存在
     * @return 是否成功
     */
    bool ensurePropertiesTableExists();
    
signals:
    /**
     * @brief 配置更改信号
     * @param key 属性名
     */
    void configChanged(const QString& key);
}; 