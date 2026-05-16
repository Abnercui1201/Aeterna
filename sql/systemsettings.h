#ifndef SYSTEMSETTINGS_H
#define SYSTEMSETTINGS_H

#include <QObject>
#include <QVariantMap>
#include <QMutex>
#ifndef PLC_CONFIG_INLINE
#define PLC_CONFIG_INLINE
// 内联定义 PlcConfig 以消除外部依赖
struct PlcConfig {
    QString name;
    QByteArray netId;
    int port = 0;
    QString triggerAddress;
    QString commandAddress;
    bool isDefault = false;
};
#endif
#include "sql/sqlite.h"
#include <QDir>

class SystemSettings : public QObject
{
    Q_OBJECT

public:
    explicit SystemSettings(QObject* parent = nullptr);
    ~SystemSettings();

    // 初始化系统设置
    // 初始化：在应用目录下创建 data 目录并打开各数据库
    bool init();

    // PLC配置相关方法
    bool savePlcConfig(const PlcConfig& config);
    bool updatePlcConfig(const PlcConfig& config);
    bool deletePlcConfig(const QString& name);
    PlcConfig getPlcConfig(const QString& name);
    PlcConfig getDefaultPlcConfig();
    QVector<PlcConfig> getAllPlcConfigs();
    bool setDefaultPlcConfig(const QString& name);

    // 网络设置
    bool saveNetworkSettings(const QByteArray& netId, int port);
    QByteArray getNetworkId();
    int getNetworkPort();
    
    // 通用系统参数管理
    bool saveSystemParam(const QString& paramName, const QVariant& value);
    QVariant getSystemParam(const QString& paramName, const QVariant& defaultValue = QVariant());
    bool saveSystemParams(const QVariantMap& params);
    QVariantMap loadSystemParams();
    QVariantMap loadSystemParamsByGroup(const QString& groupPrefix);

    // 系统配置管理
    bool saveAppConfig(const QString& key, const QVariant& value);
    QVariant getAppConfig(const QString& key, const QVariant& defaultValue = QVariant());
    
    // 用户设置
    bool saveUserSetting(const QString& username, const QString& key, const QVariant& value);
    QVariant getUserSetting(const QString& username, const QString& key, const QVariant& defaultValue = QVariant());
    QVariantMap getUserSettings(const QString& username);
    
    // 参数库（paramdb）相关
    bool ensureParamTables();
    bool fillParametersTable(QTableWidget* table, const QString& keyword = QString());
    bool updateParameter(const QString& name, const QString& value);
    bool getParameter(const QString& name, QString& valueOut, QString& typeOut, QString& descOut, QDateTime& updatedAtOut);
    bool setParameterWithType(const QString& name, const QString& value, const QString& type, const QString& description = QString());
    bool deleteParameter(const QString& name);

    // 历史记录（paramhistory）
    bool ensureParamHistoryTable();
    bool logParameterChange(const QString& name, const QString& oldValue, const QString& newValue);

    // 表创建工具（示例）
    bool createCustomDataTable(const QString& tableName, const QVector<QPair<QString, QString>>& columns);

    // 获取最后的错误信息
    QString getLastError() const;

signals:
    void settingChanged(const QString& key, const QVariant& value);
    void plcConfigChanged(const QString& configName);
    void error(const QString& message);

private:
    // 四个独立数据库
    Sqlite* systemConfigDb;   // systemconfig.db 硬件与系统设置
    Sqlite* paramDb;          // paramdb.db 工艺与机械参数
    Sqlite* paramHistoryDb;   // paramhistory.db 参数修改记录
    Sqlite* alarmDb;          // alarms.db 报警记录
    QString lastError;
    QMutex mutex;
};

#endif // SYSTEMSETTINGS_H 