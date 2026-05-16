#include "ConfigLoader.h"
#include "StationGroupExecutor.h"
#include "StationStateManager.h"
#include "FlowExecutor.h"
#include "FlowGraph.h"
#include "FlowSerializer.h"
#include "RecipeManager.h"
#include "AlarmManager.h"
#include "AtomicChannelTable.h"
#include <QFile>
#include <QDir>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QFileInfo>

QJsonObject ConfigLoader::readJsonFile(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return QJsonObject();
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();
    return doc.object();
}

bool ConfigLoader::writeJsonFile(const QString& path, const QJsonObject& obj)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        m_lastError = QString("Cannot write: %1").arg(path);
        return false;
    }
    file.write(QJsonDocument(obj).toJson(QJsonDocument::Indented));
    file.close();
    return true;
}

StationGroupExecutor* ConfigLoader::loadStationGroup(const QString& configPath)
{
    QJsonObject root = readJsonFile(configPath);
    if (root.isEmpty()) {
        m_lastError = QString("Failed to read: %1").arg(configPath);
        return nullptr;
    }

    StationGroupExecutor* executor = new StationGroupExecutor();

    StationGroupDef groupDef;
    groupDef.name = root.value("name").toString("StationGroup");

    QJsonArray stations = root.value("stations").toArray();
    for (const QJsonValue& val : stations) {
        QJsonObject stationObj = val.toObject();
        QString name = stationObj.value("stationName").toString();
        if (name.isEmpty()) continue;

        StationDef def;
        def.name = name;
        def.description = stationObj.value("description").toString();

        // 工艺参数
        QJsonObject params = stationObj.value("parameters").toObject();
        for (auto it = params.begin(); it != params.end(); ++it) {
            QJsonObject pObj = it.value().toObject();
            StationParamDef pdef;
            pdef.name = it.key();
            pdef.dataType = pObj.value("type").toString("double");
            pdef.defaultValue = pObj.value("default").toVariant().toString();
            pdef.unit = pObj.value("unit").toString();
            pdef.description = pObj.value("description").toString();
            def.parameters.append(pdef);
        }

        // 轴定义
        QJsonArray axes = stationObj.value("axes").toArray();
        for (const QJsonValue& axVal : axes) {
            QJsonObject axObj = axVal.toObject();
            StationAxisDef adef;
            adef.name = axObj.value("name").toString();
            adef.driver = axObj.value("driver").toString("servo");
            QJsonArray limits = axObj.value("limits").toArray();
            if (limits.size() >= 2) {
                adef.minLimit = limits[0].toDouble();
                adef.maxLimit = limits[1].toDouble();
            }
            QJsonArray sensors = axObj.value("sensors").toArray();
            for (const auto& s : sensors)
                adef.sensors.append(s.toString());
            def.axisDefs.append(adef);
        }

        // 告警定义
        QJsonArray alarms = stationObj.value("alarms").toArray();
        for (const QJsonValue& alVal : alarms) {
            QJsonObject alObj = alVal.toObject();
            StationAlarmDef adef;
            adef.code = alObj.value("code").toInt();
            adef.message = alObj.value("message").toString();
            QString levelStr = alObj.value("level").toString("AlarmNoStop");
            if (levelStr == "Notice")      adef.level = AlarmLevel::Notice;
            else if (levelStr == "Warning") adef.level = AlarmLevel::Warning;
            else if (levelStr == "AlarmStop") adef.level = AlarmLevel::AlarmStop;
            else adef.level = AlarmLevel::AlarmNoStop;
            def.alarms.append(adef);
        }

        groupDef.stations.append(def);
    }

    executor->configure(groupDef);
    executor->initialize();
    return executor;
}

bool ConfigLoader::loadSingleStation(const QString& stationName,
                                      const QJsonObject& stationDef,
                                      StationGroupExecutor* executor)
{
    if (!executor) {
        m_lastError = "Executor is null";
        return false;
    }

    // 读取通道输出定义，在 AtomicChannelTable 中分配
    QJsonObject channels = stationDef.value("channels").toObject();
    AtomicChannelTable& table = executor->channelTable();

    auto allocChannels = [&](const QJsonArray& arr, const QString& prefix) {
        for (const QJsonValue& chVal : arr) {
            QJsonObject chObj = chVal.toObject();
            QString chName = chObj.value("name").toString();
            QString modeStr = chObj.value("mode").toString("Passthrough");
            ChannelMode mode = ChannelMode::Passthrough;
            if (modeStr == "DoubleHandshake") mode = ChannelMode::DoubleHandshake;
            else if (modeStr == "Queue")      mode = ChannelMode::Queue;
            QString fullName = prefix.isEmpty()
                ? stationName + "." + chName
                : prefix + "." + chName;
            table.allocate(fullName.toUtf8().constData(), mode, 0);
        }
    };

    allocChannels(channels.value("outputs").toArray(), "");
    allocChannels(channels.value("inputs").toArray(), "");

    return true;
}

bool ConfigLoader::loadChannelMap(const QString& configPath, StationGroupExecutor* executor)
{
    QJsonObject root = readJsonFile(configPath);
    if (root.isEmpty()) {
        m_lastError = QString("Failed to read: %1").arg(configPath);
        return false;
    }
    QJsonArray connections = root.value("connections").toArray();
    return loadChannelConnections(connections, executor);
}

bool ConfigLoader::loadChannelConnections(const QJsonArray& connections,
                                           StationGroupExecutor* executor)
{
    if (!executor) return false;

    AtomicChannelTable& table = executor->channelTable();

    for (const QJsonValue& connVal : connections) {
        QJsonObject conn = connVal.toObject();
        QString srcStation = conn.value("sourceStation").toString();
        QString srcChannel = conn.value("sourceChannel").toString();
        QString tgtStation = conn.value("targetStation").toString();
        QString tgtChannel = conn.value("targetChannel").toString();
        QString modeStr = conn.value("mode").toString("Passthrough");

        ChannelMode mode = ChannelMode::Passthrough;
        if (modeStr == "DoubleHandshake") mode = ChannelMode::DoubleHandshake;
        else if (modeStr == "Queue")      mode = ChannelMode::Queue;

        QString srcFullName = srcStation + "." + srcChannel;
        QString tgtFullName = tgtStation + "." + tgtChannel;

        table.allocate(srcFullName.toUtf8().constData(), mode, 0);
        table.allocate(tgtFullName.toUtf8().constData(), mode, 0);
    }
    return true;
}

int ConfigLoader::loadAllFlows(const QString& flowDir, StationGroupExecutor* executor)
{
    QDir dir(flowDir);
    int count = 0;
    QStringList filters;
    filters << "*.flow.json";
    QStringList files = dir.entryList(filters, QDir::Files);

    for (const QString& file : files) {
        QString fullPath = dir.absoluteFilePath(file);
        if (loadFlow(fullPath, executor))
            count++;
    }
    return count;
}

bool ConfigLoader::loadFlow(const QString& filePath, StationGroupExecutor* executor)
{
    QJsonObject root = readJsonFile(filePath);
    if (root.isEmpty()) {
        m_lastError = QString("Failed to read flow: %1").arg(filePath);
        return false;
    }

    FlowGraphData graph = FlowSerializer::fromJson(root);

    QFileInfo fi(filePath);
    QString stationName = root.value("stationName").toString();
    if (stationName.isEmpty())
        stationName = fi.baseName().replace(".flow", "");

    Q_UNUSED(executor);
    return true;
}

bool ConfigLoader::loadRecipe(const QString& filePath, RecipeManager* recipeMgr)
{
    if (!recipeMgr) return false;
    return recipeMgr->loadFromFile(filePath);
}
