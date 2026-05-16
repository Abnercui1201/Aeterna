#ifndef SIMPLEPARAMMANAGER_H
#define SIMPLEPARAMMANAGER_H

#include <QObject>
#include <QMap>
#include <QString>
#include <QVariant>
#include <QMutex>

class SimpleParamManager : public QObject
{
    Q_OBJECT

public:
    static SimpleParamManager* getInstance();
    
    // 简单的参数管理
    void setParameter(const QString& name, const QVariant& value);
    QVariant getParameter(const QString& name, const QVariant& defaultValue = QVariant()) const;
    bool hasParameter(const QString& name) const;
    QStringList getParameterNames() const;
    
    // 初始化（简化版本）
    bool init();
    void cleanup();

signals:
    void parameterChanged(const QString& name, const QVariant& value);

private:
    explicit SimpleParamManager(QObject* parent = nullptr);
    ~SimpleParamManager();
    
    static SimpleParamManager* instance;
    mutable QMutex mutex;
    QMap<QString, QVariant> parameters;
    bool initialized;
};

#endif // SIMPLEPARAMMANAGER_H
