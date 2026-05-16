#ifndef SERVICEBUS_H
#define SERVICEBUS_H

#include <QObject>
#include <QMap>
#include <QString>
#include <QVariant>
#include <QMutex>
#include <QMutexLocker>
#include <QDebug>

/**
 * @brief ServiceBus implementation (Industrial Micro-kernel approach)
 */
class ServiceBus : public QObject {
    Q_OBJECT
public:
    static ServiceBus& instance() {
        static ServiceBus _instance;
        return _instance;
    }

    void registerService(const QString& name, QObject* service);

    template<typename T>
    T* getService(const QString& name) {
        return qobject_cast<T*>(getServiceObject(name));
    }

    void unregisterService(const QString& name);

private:
    QObject* getServiceObject(const QString& name);

private:
    ServiceBus(QObject* parent = nullptr) : QObject(parent) {}
    QMap<QString, QObject*> m_services;
    QMutex m_mutex;
};

#endif // SERVICEBUS_H
