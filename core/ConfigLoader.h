#ifndef CONFIGLOADER_H
#define CONFIGLOADER_H

#include <QString>
#include <QJsonObject>
#include <QJsonArray>
#include <QMap>
#include <memory>

class StationGroupExecutor;
class StationStateManager;
class FlowExecutor;
class RecipeManager;
class AlarmManager;

// 配置加载器：读取 JSON 配置文件，自动实例化运行时对象
//
// 用法：
//   ConfigLoader loader;
//   StationGroupExecutor* executor = loader.loadStationGroup("config/station_group.json");
//   loader.loadChannelMap("config/channel_map.json", executor);
//   loader.loadAllFlows("flows/", executor);

class ConfigLoader
{
public:
    ConfigLoader() = default;
    ~ConfigLoader() = default;

    // ========== 加载工站定义 ==========
    // 读取 station_group.json，为每个工站创建 StationStateManager + FlowExecutor
    StationGroupExecutor* loadStationGroup(const QString& configPath);
    // 加载单个工站定义
    bool loadSingleStation(const QString& stationName,
                           const QJsonObject& stationDef,
                           StationGroupExecutor* executor);

    // ========== 加载通道连接 ==========
    // 读取 channel_map.json，自动建立 AtomicChannelTable 路由
    bool loadChannelMap(const QString& configPath, StationGroupExecutor* executor);
    bool loadChannelConnections(const QJsonArray& connections,
                                StationGroupExecutor* executor);

    // ========== 加载流程图 ==========
    // 批量加载 flows/ 目录下的所有 .flow.json 文件
    int loadAllFlows(const QString& flowDir, StationGroupExecutor* executor);
    // 加载单个流程图
    bool loadFlow(const QString& filePath, StationGroupExecutor* executor);

    // ========== 加载配方 ==========
    bool loadRecipe(const QString& filePath, RecipeManager* recipeMgr);

    // ========== 工具 ==========
    static QJsonObject readJsonFile(const QString& path);
    bool writeJsonFile(const QString& path, const QJsonObject& obj);

    // 错误信息
    QString lastError() const { return m_lastError; }

private:
    QString m_lastError;
};

#endif // CONFIGLOADER_H
