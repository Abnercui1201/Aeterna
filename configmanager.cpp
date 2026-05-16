#include "configmanager.h"

ConfigManager::ConfigManager(QObject *parent)
    : QObject(parent)
{
    m_dbManager = new SQLiteDatabaseManager(this);
    m_dbManager->init();
    
    m_repository = new SystemRepository(m_dbManager, this);
}

ConfigManager::~ConfigManager()
{
}

bool ConfigManager::load()
{
    QVariantMap params = m_repository->loadSystemParams();
    if (params.isEmpty()) return false;

    if (params.contains("motion_axis")) motion.axis = params["motion_axis"].toInt();
    if (params.contains("motion_target")) motion.target = params["motion_target"].toDouble();
    if (params.contains("motion_velocity")) motion.velocity = params["motion_velocity"].toDouble();
    if (params.contains("motion_accel")) motion.accel = params["motion_accel"].toDouble();
    if (params.contains("motion_decel")) motion.decel = params["motion_decel"].toDouble();

    if (params.contains("home_lowVel")) home.lowVel = params["home_lowVel"].toDouble();
    if (params.contains("home_highVel")) home.highVel = params["home_highVel"].toDouble();
    if (params.contains("home_accel")) home.accel = params["home_accel"].toDouble();
    if (params.contains("home_decel")) home.decel = params["home_decel"].toDouble();
    if (params.contains("home_mode")) home.mode = params["home_mode"].toInt();
    if (params.contains("home_dir")) home.dir = params["home_dir"].toInt();

    return true;
}

bool ConfigManager::save()
{
    QVariantMap params;
    params["motion_axis"] = motion.axis;
    params["motion_target"] = motion.target;
    params["motion_velocity"] = motion.velocity;
    params["motion_accel"] = motion.accel;
    params["motion_decel"] = motion.decel;

    params["home_lowVel"] = home.lowVel;
    params["home_highVel"] = home.highVel;
    params["home_accel"] = home.accel;
    params["home_decel"] = home.decel;
    params["home_mode"] = home.mode;
    params["home_dir"] = home.dir;

    return m_repository->saveSystemParams(params);
}
