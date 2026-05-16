#ifndef CONFIGMANAGER_H
#define CONFIGMANAGER_H

#include <QString>
#include <QVariantMap>
#include <QDebug>
#include "SystemRepository.h"
#include "SQLiteDatabaseManager.h"

struct MotionParams {
    int axis = 0;
    double target = 4000.0;
    double velocity = 3000.0;
    double accel = 0.1;
    double decel = 0.1;
};

struct HomeParams {
    double lowVel = 1000.0;
    double highVel = 5000.0;
    double accel = 0.1;
    double decel = 0.1;
    int mode = 1;
    int dir = 0;
};

class ConfigManager : public QObject
{
    Q_OBJECT
public:
    explicit ConfigManager(QObject *parent = nullptr);
    ~ConfigManager();
    
    bool init() { return true; }
    bool load();
    bool save();

    MotionParams motion;
    HomeParams home;

private:
    SQLiteDatabaseManager* m_dbManager;
    SystemRepository* m_repository;
};

#endif // CONFIGMANAGER_H
