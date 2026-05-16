#pragma once

#include "framework/MVC/BaseModel.h"
#include "core/PackMLStateMachine.h"
#include "core/StationDef.h"
#include <QList>
#include <QVariantMap>

class StationModel : public BaseModel
{
    Q_OBJECT
public:
    explicit StationModel(const QString& stationName, QObject* parent = nullptr);
    ~StationModel() override;

    QString stationName() const { return m_stationName; }

    void setPackMLState(PackMLState state);
    PackMLState packMLState() const { return m_currentState; }

    void setAxisReady(bool ready);
    bool isAxisReady() const { return m_axisReady; }

    void setEnabled(bool enabled);
    bool isEnabled() const { return m_enabled; }

    void setAlarmCode(int code);
    int alarmCode() const { return m_alarmCode; }

    void setCurrentStep(int stepIndex, const QString& stepName);
    int currentStepIndex() const { return m_currentStepIndex; }
    QString currentStepName() const { return m_currentStepName; }

    void setFlowName(const QString& flowName);
    QString flowName() const { return m_flowName; }

    void setParamValue(const QString& paramName, const QVariant& value);
    QVariant paramValue(const QString& paramName) const;

    void registerParam(const StationParamDef& paramDef);
    void registerParams(const QList<StationParamDef>& paramDefs);
    QList<StationParamDef> registeredParams() const { return m_paramDefs; }
    QList<StationParamDef> paramsByGroup(const QString& group) const;
    QStringList paramGroups() const;

    QVariantMap getDynamicParams() const;
    QVariantMap getStatusValues() const;
    QVariantMap getParamsByGroup(const QString& group) const;

signals:
    void stationStateChanged(const QString& stationName);
    void packMLStateChanged(PackMLState oldState, PackMLState newState);
    void alarmChanged(int alarmCode, const QString& message);
    void stepChanged(int stepIndex, const QString& stepName);
    void paramValueChanged(const QString& paramName, const QVariant& value);

private:
    QString m_stationName;
    PackMLState m_currentState = PackMLState::Idle;
    bool m_axisReady = false;
    bool m_enabled = false;
    int m_alarmCode = 0;
    int m_currentStepIndex = -1;
    QString m_currentStepName;
    QString m_flowName;

    QList<StationParamDef> m_paramDefs;
    QMap<QString, QVariant> m_paramValues;
};
