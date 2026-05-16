#ifndef SYSTEM_REPOSITORY_H
#define SYSTEM_REPOSITORY_H

#include "DatabaseManager.h"
#include <QObject>
#include <QVariantMap>
#include <QDateTime>
#include <QMutex>

// 系统参数仓储
class SystemRepository : public QObject {
    Q_OBJECT
    
public:
    explicit SystemRepository(IDatabaseManager* dbManager, QObject* parent = nullptr);
    ~SystemRepository();
    
    // 保存系统参数
    bool saveSystemParams(const QVariantMap& params);
    
    // 加载系统参数
    QVariantMap loadSystemParams();
    
    // 更新单个系统属性
    bool updateProperty(const QString& propertyName, const QString& propertyValue, 
                       const QDateTime& timestamp = QDateTime::currentDateTime());
    
    // 获取最后的错误
    QString getLastError() const;
    
signals:
    void error(const QString& message);
    
private:
    IDatabaseManager* dbManager;
    mutable QMutex mutex;
    QString lastError;
    
    // 确保表存在
    bool ensureTableExists();
};

#endif // SYSTEM_REPOSITORY_H 