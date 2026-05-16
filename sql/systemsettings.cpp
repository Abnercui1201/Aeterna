#include "systemsettings.h"
#include "util/LogHandler.h"
#include <QDebug>
#include <QSqlQuery>
#include <QSqlError>
#include <QDateTime>
#include <QCoreApplication>

SystemSettings::SystemSettings(QObject* parent)
    : QObject(parent)
    , systemConfigDb(nullptr)
    , paramDb(nullptr)
    , paramHistoryDb(nullptr)
    , alarmDb(nullptr)
{
    // 注册PLC配置结构体为元类型
    qRegisterMetaType<PlcConfig>("PlcConfig");
}

SystemSettings::~SystemSettings()
{
    // 显式关闭所有数据库连接，确保在析构时正确清理
    if (systemConfigDb) {
        systemConfigDb->close();
        systemConfigDb = nullptr;
    }
    if (paramDb) {
        paramDb->close();
        paramDb = nullptr;
    }
    if (paramHistoryDb) {
        paramHistoryDb->close();
        paramHistoryDb = nullptr;
    }
    if (alarmDb) {
        alarmDb->close();
        alarmDb = nullptr;
    }
}

bool SystemSettings::init()
{
    // 创建数据目录
    QString dataDir = QCoreApplication::applicationDirPath() + "/data";
    QDir().mkpath(dataDir);

    // 打开四个数据库
    systemConfigDb = new Sqlite(dataDir + "/systemconfig.db", this);
    paramDb        = new Sqlite(dataDir + "/paramdb.db", this);
    paramHistoryDb = new Sqlite(dataDir + "/paramhistory.db", this);
    alarmDb        = new Sqlite(dataDir + "/alarms.db", this);

    bool ok = systemConfigDb->isOpen() && paramDb->isOpen() && paramHistoryDb->isOpen() && alarmDb->isOpen();
    if (!ok) {
        lastError = "打开数据库失败";
        LogHandler::getInstance()->error(lastError);
        return false;
    }

    // 初始化必要表（如系统参数、配置表）
    QMap<QString, QString> sysParamsColumns = {
        {"param_name", "TEXT"},
        {"param_value", "TEXT"},
        {"updated_at", "DATETIME"}
    };
    systemConfigDb->createTable("system_params", sysParamsColumns, "param_name");

    QMap<QString, QString> configValuesColumns = {
        {"key", "TEXT"},
        {"value", "TEXT"},
        {"updated_at", "DATETIME"}
    };
    systemConfigDb->createTable("config_values", configValuesColumns, "key");
    // 参数库必要表
    ensureParamTables();
    ensureParamHistoryTable();
    return true;
}
bool SystemSettings::getParameter(const QString& name, QString& valueOut, QString& typeOut, QString& descOut, QDateTime& updatedAtOut)
{
    QMutexLocker locker(&mutex);
    if (!paramDb || !paramDb->isOpen()) return false;
    QString safeName = name; safeName.replace("'", "''");
    QMap<int, QVariantList> dict;
    if (!paramDb->getExec(dict, QString("SELECT value,type,description,updated_at FROM parameters WHERE name='%1'").arg(safeName))) {
        return false;
    }
    if (dict.isEmpty() || dict[0].isEmpty()) return false;
    valueOut = dict[0][0].toString();
    typeOut = dict[1][0].toString();
    descOut = dict[2][0].toString();
    updatedAtOut = QDateTime::fromString(dict[3][0].toString(), Qt::ISODate);
    return true;
}

bool SystemSettings::setParameterWithType(const QString& name, const QString& value, const QString& type, const QString& description)
{
    QMutexLocker locker(&mutex);
    if (!paramDb || !paramDb->isOpen()) return false;

    QVariantMap data = {
        {"name", name},
        {"value", value},
        {"type", type},
        {"description", description},
        {"updated_at", QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss")}
    };

    paramDb->transaction();
    // 模拟 UPSERT：先尝试更新，如果影响行数为0则插入
    bool updated = paramDb->update("parameters", data, QString("name='%1'").arg(name));
    bool ok = updated || paramDb->insert("parameters", data);
    ok ? paramDb->commit() : paramDb->rollback();
    return ok;
}

bool SystemSettings::ensureParamHistoryTable()
{
    if (!paramHistoryDb || !paramHistoryDb->isOpen()) return false;
    QMap<QString, QString> columns = {
        {"id", "INTEGER PRIMARY KEY AUTOINCREMENT"},
        {"name", "TEXT"},
        {"old_value", "TEXT"},
        {"new_value", "TEXT"},
        {"changed_at", "DATETIME"}
    };
    return paramHistoryDb->createTable("param_history", columns, "id");
}

bool SystemSettings::logParameterChange(const QString& name, const QString& oldValue, const QString& newValue)
{
    QMutexLocker locker(&mutex);
    if (!paramHistoryDb || !paramHistoryDb->isOpen()) return false;

    QVariantMap data = {
        {"name", name},
        {"old_value", oldValue},
        {"new_value", newValue},
        {"changed_at", QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss")}
    };
    return paramHistoryDb->insert("param_history", data);
}
bool SystemSettings::ensureParamTables()
{
    if (!paramDb || !paramDb->isOpen()) return false;
    // 参数表：name 唯一，value 文本，type 类型，可选描述
    return paramDb->exec("CREATE TABLE IF NOT EXISTS parameters(\n"
                        "  name TEXT PRIMARY KEY,\n"
                        "  value TEXT,\n"
                        "  type TEXT,\n"
                        "  description TEXT,\n"
                        "  updated_at DATETIME\n"
                        ")");
}

bool SystemSettings::fillParametersTable(QTableWidget* table, const QString& keyword)
{
    if (!table) return false;
    if (!paramDb || !paramDb->isOpen()) return false;
    QString sql = "SELECT name,value,type,description,updated_at FROM parameters";
    if (!keyword.trimmed().isEmpty()) {
        const QString like = "%" + keyword.trimmed().replace("'", "''") + "%";
        sql += QString(" WHERE name LIKE '%1' OR description LIKE '%1'").arg(like);
    }
    return paramDb->getExec(table, sql);
}

bool SystemSettings::updateParameter(const QString& name, const QString& value)
{
    QMutexLocker locker(&mutex);
    if (!paramDb || !paramDb->isOpen()) return false;
    paramDb->transaction();
    QString safeName = name;
    safeName.replace("'", "''");
    QString safeValue = value;
    safeValue.replace("'", "''");
    // 如果不存在则插入，存在则更新
    bool ok = paramDb->exec(QString("INSERT INTO parameters(name,value,updated_at) VALUES('%1','%2',datetime('now'))\n"
                                   "ON CONFLICT(name) DO UPDATE SET value=excluded.value, updated_at=datetime('now')")
                                   .arg(safeName, safeValue));
    ok ? paramDb->commit() : paramDb->rollback();
    return ok;
}

bool SystemSettings::deleteParameter(const QString& name)
{
    QMutexLocker locker(&mutex);
    if (!paramDb || !paramDb->isOpen()) return false;
    QString n = name; n.replace("'","''");
    return paramDb->exec(QString("DELETE FROM parameters WHERE name='%1'").arg(n));
}

// ==================== PLC配置相关方法 ====================

bool SystemSettings::savePlcConfig(const PlcConfig& config)
{
    QMutexLocker locker(&mutex);
    if (!systemConfigDb || !systemConfigDb->isOpen()) { lastError = "systemconfig.db 未打开"; return false; }
    // 确保表存在
    systemConfigDb->exec("CREATE TABLE IF NOT EXISTS plc_configs(\n"
                        " name TEXT PRIMARY KEY,\n"
                        " net_id BLOB,\n"
                        " port INTEGER,\n"
                        " trigger_address TEXT,\n"
                        " command_address TEXT,\n"
                        " is_default INTEGER\n"
                        ")");
    // 检查名称是否为空
    if (config.name.isEmpty()) {
        lastError = "PLC配置名称不能为空";
        return false;
    }
    QString n = config.name; n.replace("'","''");
    QString trig = config.triggerAddress; trig.replace("'","''");
    QString cmd = config.commandAddress; cmd.replace("'","''");
    if (config.isDefault) {
        systemConfigDb->exec("UPDATE plc_configs SET is_default = 0");
    }
    bool ok = systemConfigDb->exec(QString("INSERT INTO plc_configs(name,net_id,port,trigger_address,command_address,is_default) VALUES('%1',?,%2,'%3','%4',%5)\n"
                                         "ON CONFLICT(name) DO UPDATE SET net_id=excluded.net_id, port=excluded.port, trigger_address=excluded.trigger_address, command_address=excluded.command_address, is_default=excluded.is_default")
                                         .arg(n)
                                         .arg(config.port)
                                         .arg(trig)
                                         .arg(cmd)
                                         .arg(config.isDefault ? 1 : 0));
    if (!ok) { lastError = systemConfigDb->getLastError(); LogHandler::getInstance()->error(lastError); return false; }
    
    emit plcConfigChanged(config.name);
    return true;
}

bool SystemSettings::updatePlcConfig(const PlcConfig& config)
{
    QMutexLocker locker(&mutex);
    if (!systemConfigDb || !systemConfigDb->isOpen()) { lastError = "systemconfig.db 未打开"; return false; }
    // 准备安全字符串
    QString n = config.name; n.replace("'","''");
    QString trig = config.triggerAddress; trig.replace("'","''");
    QString cmd = config.commandAddress; cmd.replace("'","''");
    
    // 检查名称是否为空
    if (config.name.isEmpty()) {
        lastError = "PLC配置名称不能为空";
        return false;
    }
    
    QMap<int, QVariantList> dict;
    if (!systemConfigDb->getExec(dict, QString("SELECT name FROM plc_configs WHERE name='%1'").arg(n))) {
        lastError = systemConfigDb->getLastError(); return false;
    }
    if (dict.isEmpty() || dict[0].isEmpty()) {
        lastError = QString("更新失败：PLC配置 '%1' 不存在").arg(config.name);
        return false;
    }
    if (config.isDefault) { systemConfigDb->exec("UPDATE plc_configs SET is_default = 0"); }
    bool ok = systemConfigDb->exec(QString("UPDATE plc_configs SET net_id=?, port=%1, trigger_address='%2', command_address='%3', is_default=%4 WHERE name='%5'")
                                   .arg(config.port)
                                   .arg(trig)
                                   .arg(cmd)
                                   .arg(config.isDefault ? 1 : 0)
                                   .arg(n));
    if (!ok) { lastError = systemConfigDb->getLastError(); LogHandler::getInstance()->error(lastError); return false; }
    
    emit plcConfigChanged(config.name);
    return true;
}

bool SystemSettings::deletePlcConfig(const QString& name)
{
    QMutexLocker locker(&mutex);
    if (!systemConfigDb || !systemConfigDb->isOpen()) { lastError = "systemconfig.db 未打开"; return false; }
    QString n = name; n.replace("'","''");
    bool ok = systemConfigDb->exec(QString("DELETE FROM plc_configs WHERE name='%1'").arg(n));
    if (!ok) { lastError = systemConfigDb->getLastError(); LogHandler::getInstance()->error(lastError); return false; }
    
    emit plcConfigChanged(name);
    return true;
}

PlcConfig SystemSettings::getPlcConfig(const QString& name)
{
    QMutexLocker locker(&mutex);
    
    PlcConfig config;
    
    if (!systemConfigDb || !systemConfigDb->isOpen()) return config;
    QString n = name; n.replace("'","''");
    QMap<int, QVariantList> dict;
    if (systemConfigDb->getExec(dict, QString("SELECT name,net_id,port,trigger_address,command_address,is_default FROM plc_configs WHERE name='%1'").arg(n)) && !dict.isEmpty() && !dict[0].isEmpty()) {
        config.name = dict[0][0].toString();
        config.netId = dict[1][0].toByteArray();
        config.port = dict[2][0].toInt();
        config.triggerAddress = dict[3][0].toString();
        config.commandAddress = dict[4][0].toString();
        config.isDefault = dict[5][0].toBool();
    } else {
        lastError = systemConfigDb->getLastError();
    }
    
    return config;
}

PlcConfig SystemSettings::getDefaultPlcConfig()
{
    QMutexLocker locker(&mutex);
    
    PlcConfig config;
    
    if (!systemConfigDb || !systemConfigDb->isOpen()) return config;
    QMap<int, QVariantList> dict;
    if (systemConfigDb->getExec(dict, "SELECT name,net_id,port,trigger_address,command_address,is_default FROM plc_configs WHERE is_default=1") && !dict.isEmpty() && !dict[0].isEmpty()) {
        config.name = dict[0][0].toString();
        config.netId = dict[1][0].toByteArray();
        config.port = dict[2][0].toInt();
        config.triggerAddress = dict[3][0].toString();
        config.commandAddress = dict[4][0].toString();
        config.isDefault = true;
    } else {
        QMap<int, QVariantList> dict2;
        if (systemConfigDb->getExec(dict2, "SELECT name,net_id,port,trigger_address,command_address,is_default FROM plc_configs LIMIT 1") && !dict2.isEmpty() && !dict2[0].isEmpty()) {
            config.name = dict2[0][0].toString();
            config.netId = dict2[1][0].toByteArray();
            config.port = dict2[2][0].toInt();
            config.triggerAddress = dict2[3][0].toString();
            config.commandAddress = dict2[4][0].toString();
            config.isDefault = dict2[5][0].toBool();
        } else {
            lastError = "未找到默认PLC配置";
        }
    }
    
    return config;
}

QVector<PlcConfig> SystemSettings::getAllPlcConfigs()
{
    QMutexLocker locker(&mutex);
    
    QVector<PlcConfig> configs;
    
    if (!systemConfigDb || !systemConfigDb->isOpen()) return configs;
    QMap<int, QVariantList> dict;
    if (systemConfigDb->getExec(dict, "SELECT name,net_id,port,trigger_address,command_address,is_default FROM plc_configs ORDER BY name")) {
        int rows = dict.isEmpty() ? 0 : dict.begin().value().size();
        for (int i = 0; i < rows; ++i) {
            PlcConfig c;
            c.name = dict[0][i].toString();
            c.netId = dict[1][i].toByteArray();
            c.port = dict[2][i].toInt();
            c.triggerAddress = dict[3][i].toString();
            c.commandAddress = dict[4][i].toString();
            c.isDefault = dict[5][i].toBool();
            configs.append(c);
        }
    } else {
        lastError = systemConfigDb->getLastError();
        LogHandler::getInstance()->error(lastError);
    }
    
    return configs;
}

bool SystemSettings::setDefaultPlcConfig(const QString& name)
{
    QMutexLocker locker(&mutex);
    
    if (!systemConfigDb || !systemConfigDb->isOpen()) { lastError = "systemconfig.db 未打开"; return false; }
    QString n = name; n.replace("'","''");
    QMap<int, QVariantList> dict;
    if (!systemConfigDb->getExec(dict, QString("SELECT name FROM plc_configs WHERE name='%1'").arg(n)) || dict.isEmpty() || dict[0].isEmpty()) {
        lastError = QString("设置默认失败：PLC配置 '%1' 不存在").arg(name);
        return false;
    }
    if (!systemConfigDb->exec("UPDATE plc_configs SET is_default = 0")) { lastError = systemConfigDb->getLastError(); return false; }
    if (!systemConfigDb->exec(QString("UPDATE plc_configs SET is_default = 1 WHERE name='%1'").arg(n))) { lastError = systemConfigDb->getLastError(); LogHandler::getInstance()->error(lastError); return false; }
    
    emit plcConfigChanged(name);
    return true;
}

// ==================== 网络设置方法 ====================

bool SystemSettings::saveNetworkSettings(const QByteArray& netId, int port)
{
    QMutexLocker locker(&mutex);
    if (!systemConfigDb || !systemConfigDb->isOpen()) {
        lastError = "systemconfig.db 未打开";
        return false;
    }
    systemConfigDb->transaction();
    bool ok1 = systemConfigDb->exec(QString("INSERT OR REPLACE INTO system_params(param_name,param_value,updated_at) VALUES('plc_net_id','%1',datetime('now'))")
                                    .arg(QString::fromUtf8(netId)));
    bool ok2 = systemConfigDb->exec(QString("INSERT OR REPLACE INTO system_params(param_name,param_value,updated_at) VALUES('plc_port','%1',datetime('now'))")
                                    .arg(port));
    bool ok = ok1 && ok2;
    ok ? systemConfigDb->commit() : systemConfigDb->rollback();
    if (!ok) lastError = systemConfigDb->getLastError();
    return ok;
}

QByteArray SystemSettings::getNetworkId()
{
    QMutexLocker locker(&mutex);
    if (!systemConfigDb || !systemConfigDb->isOpen()) return QByteArray();
    QVariant v = systemConfigDb->getExec("SELECT param_value FROM system_params WHERE param_name='plc_net_id'", 0);
    return v.toByteArray();
}

int SystemSettings::getNetworkPort()
{
    QMutexLocker locker(&mutex);
    if (!systemConfigDb || !systemConfigDb->isOpen()) return 851;
    QVariant v = systemConfigDb->getExec("SELECT param_value FROM system_params WHERE param_name='plc_port'", 0);
    return v.isValid() ? v.toInt() : 851;
}

// ==================== 通用系统参数方法 ====================

bool SystemSettings::saveSystemParam(const QString& paramName, const QVariant& value)
{
    QMutexLocker locker(&mutex);
    if (!systemConfigDb || !systemConfigDb->isOpen()) {
        lastError = "systemconfig.db 未打开";
        return false;
    }
    QString sql = QString("INSERT OR REPLACE INTO system_params(param_name,param_value,updated_at) VALUES('%1','%2',datetime('now'))")
                    .arg(paramName, value.toString());
    bool ok = systemConfigDb->exec(sql);
    if (!ok) lastError = systemConfigDb->getLastError();
    return ok;
}

QVariant SystemSettings::getSystemParam(const QString& paramName, const QVariant& defaultValue)
{
    QMutexLocker locker(&mutex);
    if (!systemConfigDb || !systemConfigDb->isOpen()) return defaultValue;
    QVariant v = systemConfigDb->getExec(QString("SELECT param_value FROM system_params WHERE param_name='%1'").arg(paramName), 0);
    return v.isValid() ? v : defaultValue;
}

bool SystemSettings::saveSystemParams(const QVariantMap& params)
{
    QMutexLocker locker(&mutex);
    if (!systemConfigDb || !systemConfigDb->isOpen()) {
        lastError = "systemconfig.db 未打开";
        return false;
    }
    systemConfigDb->transaction();
    bool ok = true;
    for (auto it = params.constBegin(); it != params.constEnd(); ++it) {
        QString sql = QString("INSERT OR REPLACE INTO system_params(param_name,param_value,updated_at) VALUES('%1','%2',datetime('now'))")
                        .arg(it.key(), it.value().toString());
        if (!systemConfigDb->exec(sql)) {
            ok = false;
            lastError = systemConfigDb->getLastError();
            break;
        }
        emit settingChanged(it.key(), it.value());
    }
    ok ? systemConfigDb->commit() : systemConfigDb->rollback();
    return ok;
}

QVariantMap SystemSettings::loadSystemParams()
{
    QVariantMap params;
    QMutexLocker locker(&mutex);
    if (!systemConfigDb || !systemConfigDb->isOpen()) return params;
    QMap<int, QVariantList> dict;
    if (systemConfigDb->getExec(dict, "SELECT param_name, param_value FROM system_params")) {
        int rows = dict.isEmpty() ? 0 : dict.begin().value().size();
        for (int i = 0; i < rows; ++i) {
            QString name = dict[0][i].toString();
            QVariant value = dict[1][i];
            params[name] = value;
        }
    }
    return params;
}

QVariantMap SystemSettings::loadSystemParamsByGroup(const QString& groupPrefix)
{
    QVariantMap params;
    QMutexLocker locker(&mutex);
    if (!systemConfigDb || !systemConfigDb->isOpen()) return params;
    QMap<int, QVariantList> dict;
    QString sql = QString("SELECT param_name, param_value FROM system_params WHERE param_name LIKE '%1%'")
                    .arg(groupPrefix);
    if (systemConfigDb->getExec(dict, sql)) {
        int rows = dict.isEmpty() ? 0 : dict.begin().value().size();
        for (int i = 0; i < rows; ++i) {
            QString name = dict[0][i].toString();
            QVariant value = dict[1][i];
            params[name] = value;
        }
    }
    return params;
}

// ==================== 应用程序配置方法 ====================

bool SystemSettings::saveAppConfig(const QString& key, const QVariant& value)
{
    QMutexLocker locker(&mutex);
    if (!systemConfigDb || !systemConfigDb->isOpen()) { lastError = "systemconfig.db 未打开"; return false; }
    if (!systemConfigDb->tableExists("config_values")) {
        // 使用 createTable 创建
        QMap<QString, QString> columns = {
            {"key", "TEXT"},
            {"value", "TEXT"},
            {"updated_at", "DATETIME"}
        };
        if (!systemConfigDb->createTable("config_values", columns, "key")) {
            lastError = systemConfigDb->getLastError();
            LogHandler::getInstance()->error(lastError);
            return false;
        }
    }
    // NOTE:
    // Sqlite::update(...) 在“0行受影响”时也会返回 true，因此“先 update 再 insert”的写法会导致首次写入不落库。
    // 这里改成 SQLite 原生 UPSERT，确保首次/重复写入都成功。
    QString k = key;
    QString v = value.toString();
    k.replace("'", "''");
    v.replace("'", "''");

    const QString sql = QString(
        "INSERT INTO config_values(key,value,updated_at) "
        "VALUES('%1','%2',datetime('now')) "
        "ON CONFLICT(key) DO UPDATE SET value=excluded.value, updated_at=datetime('now')"
    ).arg(k, v);

    if (!systemConfigDb->exec(sql)) {
            lastError = systemConfigDb->getLastError();
            LogHandler::getInstance()->error(lastError);
            return false;
        }

    emit settingChanged(key, value);
    return true;
}

QVariant SystemSettings::getAppConfig(const QString& key, const QVariant& defaultValue)
{
    QMutexLocker locker(&mutex);
    if (!systemConfigDb || !systemConfigDb->isOpen()) return defaultValue;

    if (!systemConfigDb->tableExists("config_values")) {
        LogHandler::getInstance()->info("创建 config_values 表");
        QMap<QString, QString> columns = {
            {"key", "TEXT"},
            {"value", "TEXT"},
            {"updated_at", "DATETIME"}
        };
        if (!systemConfigDb->createTable("config_values", columns, "key")) {
            lastError = systemConfigDb->getLastError();
            LogHandler::getInstance()->error(lastError);
            return defaultValue;
        }
    }

    // 使用 select 方法（key 做简单转义，避免引号导致查询失败）
    QString k = key;
    k.replace("'", "''");
    QMap<int, QVariantList> result = systemConfigDb->select("config_values", {"value"}, QString("key='%1'").arg(k));
    if (!result.isEmpty() && !result[0].isEmpty()) {
        QVariant val = result[0][0];
        LogHandler::getInstance()->debug(QString("getAppConfig: key=%1, value=%2").arg(key).arg(val.toString()));
        return val;
    }
    LogHandler::getInstance()->debug(QString("getAppConfig: key=%1, using default=%2").arg(key).arg(defaultValue.toString()));
    return defaultValue;
}

// ==================== 用户设置方法 ====================

bool SystemSettings::saveUserSetting(const QString& username, const QString& key, const QVariant& value)
{
    QMutexLocker locker(&mutex);
    if (!systemConfigDb || !systemConfigDb->isOpen()) { lastError = "systemconfig.db 未打开"; return false; }
    systemConfigDb->exec("CREATE TABLE IF NOT EXISTS user_settings( username TEXT, setting_key TEXT, setting_value TEXT, updated_at DATETIME, PRIMARY KEY(username,setting_key) )");
    QString u=username, k=key, v=value.toString();
    u.replace("'","''"); k.replace("'","''"); v.replace("'","''");
    bool ok = systemConfigDb->exec(QString("INSERT OR REPLACE INTO user_settings(username,setting_key,setting_value,updated_at) VALUES('%1','%2','%3',datetime('now'))")
                                   .arg(u,k,v));
    if (!ok) { lastError = systemConfigDb->getLastError(); LogHandler::getInstance()->error(lastError); return false; }
    emit settingChanged(username + "." + key, value);
    return true;
}

QVariant SystemSettings::getUserSetting(const QString& username, const QString& key, const QVariant& defaultValue)
{
    QMutexLocker locker(&mutex);
    if (!systemConfigDb || !systemConfigDb->isOpen()) return defaultValue;
    QString u=username, k=key; u.replace("'","''"); k.replace("'","''");
    QVariant v = systemConfigDb->getExec(QString("SELECT setting_value FROM user_settings WHERE username='%1' AND setting_key='%2'")
                                         .arg(u,k), 0);
    return v.isValid() ? v : defaultValue;
}

QVariantMap SystemSettings::getUserSettings(const QString& username)
{
    QMutexLocker locker(&mutex);
    
    QVariantMap settings;
    if (!systemConfigDb || !systemConfigDb->isOpen()) return settings;
    QString u=username; u.replace("'","''");
    QMap<int, QVariantList> dict;
    if (systemConfigDb->getExec(dict, QString("SELECT setting_key, setting_value FROM user_settings WHERE username='%1'").arg(u))) {
        int rows = dict.isEmpty()?0:dict.begin().value().size();
        for (int i=0;i<rows;++i) settings[dict[0][i].toString()] = dict[1][i];
    }
    return settings;
}

// ==================== 错误处理 ====================

QString SystemSettings::getLastError() const
{
    return lastError;
}

// 示例方法：创建自定义数据表
bool SystemSettings::createCustomDataTable(const QString& tableName, const QVector<QPair<QString, QString>>& columns)
{
    QMutexLocker locker(&mutex);
    // 直接用 Sqlite 语句创建
    if (!systemConfigDb || !systemConfigDb->isOpen()) return false;
    QStringList defs;
    for (const auto& column : columns) {
        defs << QString("%1 %2").arg(column.first, column.second);
    }
    QString sql = QString("CREATE TABLE IF NOT EXISTS %1 (%2)").arg(tableName, defs.join(", "));
    bool ok = systemConfigDb->exec(sql);
    if (!ok) lastError = systemConfigDb->getLastError();
    return ok;
}

