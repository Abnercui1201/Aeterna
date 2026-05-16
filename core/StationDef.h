#ifndef STATIONDEF_H
#define STATIONDEF_H

#include <QString>
#include <QList>
#include <QMap>
#include <QVariant>
#include <QUuid>
#include "core/AlarmDefs.h"

enum class StationDataType {
    BOOL,
    INT,
    DOUBLE,
    STRING,
    POS_2D,
    POS_3D,
    POS_6D,
    OFFSET_2D,
    OFFSET_3D,
    RESULT,
    VARIANT
};

struct StationParamDef {
    QString name;
    QString dataType;
    QString defaultValue;
    QString unit;
    QString description;
    QString group;  // 参数分组，用于 UI 显示
};

struct StationAxisDef {
    QString name;
    QString driver;     // servo / stepper / cylinder
    double minLimit;
    double maxLimit;
    QStringList sensors;
};

struct StationChannelDef {
    QString name;
    QString mode;       // Passthrough / DoubleHandshake / Queue
    QString dataType;
    QString description;
};

struct StationAlarmDef {
    int code;
    AlarmLevel level;
    QString message;
};

struct StationInputDef {
    QString name;
    QString sourceStation;
    QString sourceOutput;
    QString description;
};

struct StationOutputDef {
    QString name;
    QString dataType;
    QString description;
};

struct Recipe {
    QString name;
    QMap<QString, QVariant> values;
};

struct StationDef {
    QString name;
    QString description;
    QList<int> axes;
    QList<StationAxisDef> axisDefs;
    QList<int> ioPorts;
    QList<int> coords;
    QList<StationParamDef> parameters;
    QList<StationInputDef> statusInputs;
    QList<StationOutputDef> statusOutputs;
    QList<StationChannelDef> channelInputs;
    QList<StationChannelDef> channelOutputs;
    QList<StationAlarmDef> alarms;
    QList<Recipe> recipes;
    QString activeRecipe;
};

struct StationGroupDef {
    QString name;
    QList<StationDef> stations;

    const StationDef* findStation(const QString& name) const {
        for (const auto& s : stations) {
            if (s.name == name) return &s;
        }
        return nullptr;
    }

    StationDef* findStation(const QString& name) {
        for (auto& s : stations) {
            if (s.name == name) return &s;
        }
        return nullptr;
    }
};

#endif