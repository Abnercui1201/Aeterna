#ifndef LOG_MANAGER_H
#define LOG_MANAGER_H

#include <QObject>
#include <QString>
#include <QDebug>
#include "util/LogHandler.h"

/**
 * @brief 日志管理器
 * 
 * 应用程序级别的日志服务包装器
 */
class LogManager : public QObject {
    Q_OBJECT
    
public:
    explicit LogManager(QObject* parent = nullptr) : QObject(parent) {}
    
    bool init() {
        LogHandler::getInstance()->start();
        return true;
    }
    
    void shutdown() {
        // LogHandler cleanup if needed
    }

    void log(const QString& message) {
        qDebug() << "LogManager:" << message;
    }
};

#endif // LOG_MANAGER_H
