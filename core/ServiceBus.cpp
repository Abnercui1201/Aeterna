#include "ServiceBus.h"
#include <QDebug>

void ServiceBus::registerService(const QString& name, QObject* service) {
    QMutexLocker locker(&m_mutex);
    m_services[name] = service;
    qInfo() << "Service Registered in Bus:" << name;
}

void ServiceBus::unregisterService(const QString& name) {
    QMutexLocker locker(&m_mutex);
    m_services.remove(name);
    qInfo() << "Service Unregistered from Bus:" << name;
}

QObject* ServiceBus::getServiceObject(const QString& name) {
    QMutexLocker locker(&m_mutex);
    return m_services.value(name, nullptr);
}
