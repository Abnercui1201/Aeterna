#include "framework/MVC/StationModel.h"

StationModel::StationModel(const QString& stationName, QObject* parent)
    : BaseModel(parent)
    , m_stationName(stationName)
{
}

StationModel::~StationModel()
{
}

void StationModel::setPackMLState(PackMLState state)
{
    PackMLState oldState = m_currentState;
    m_currentState = state;
    setData("packMLState", static_cast<int>(state));
    emit packMLStateChanged(oldState, state);
    emit stationStateChanged(m_stationName);
}

void StationModel::setAxisReady(bool ready)
{
    m_axisReady = ready;
    setData("axisReady", ready);
    emit stationStateChanged(m_stationName);
}

void StationModel::setEnabled(bool enabled)
{
    m_enabled = enabled;
    setData("enabled", enabled);
    emit stationStateChanged(m_stationName);
}

void StationModel::setAlarmCode(int code)
{
    m_alarmCode = code;
    setData("alarmCode", code);
    emit alarmChanged(code, code > 0 ? "Alarm Active" : "No Alarm");
    emit stationStateChanged(m_stationName);
}

void StationModel::setCurrentStep(int stepIndex, const QString& stepName)
{
    m_currentStepIndex = stepIndex;
    m_currentStepName = stepName;
    setData("currentStepIndex", stepIndex);
    setData("currentStepName", stepName);
    emit stepChanged(stepIndex, stepName);
    emit stationStateChanged(m_stationName);
}

void StationModel::setFlowName(const QString& flowName)
{
    m_flowName = flowName;
    setData("flowName", flowName);
    emit stationStateChanged(m_stationName);
}

void StationModel::setParamValue(const QString& paramName, const QVariant& value)
{
    m_paramValues[paramName] = value;
    setData(QString("param_%1").arg(paramName), value);
    emit paramValueChanged(paramName, value);
}

QVariant StationModel::paramValue(const QString& paramName) const
{
    return m_paramValues.value(paramName, QVariant());
}

void StationModel::registerParam(const StationParamDef& paramDef)
{
    m_paramDefs.append(paramDef);
    if (!m_paramValues.contains(paramDef.name)) {
        m_paramValues[paramDef.name] = QVariant(paramDef.defaultValue);
    }
}

void StationModel::registerParams(const QList<StationParamDef>& paramDefs)
{
    for (const auto& paramDef : paramDefs) {
        registerParam(paramDef);
    }
}

QList<StationParamDef> StationModel::paramsByGroup(const QString& group) const
{
    QList<StationParamDef> result;
    for (const auto& paramDef : m_paramDefs) {
        if (paramDef.group == group) {
            result.append(paramDef);
        }
    }
    return result;
}

QStringList StationModel::paramGroups() const
{
    QStringList groups;
    for (const auto& paramDef : m_paramDefs) {
        if (!paramDef.group.isEmpty() && !groups.contains(paramDef.group)) {
            groups.append(paramDef.group);
        }
    }
    return groups;
}

QVariantMap StationModel::getParamsByGroup(const QString& group) const
{
    QVariantMap params;
    for (const auto& paramDef : m_paramDefs) {
        if (paramDef.group == group) {
            params[paramDef.name] = m_paramValues.value(paramDef.name, QVariant(paramDef.defaultValue));
        }
    }
    return params;
}

QVariantMap StationModel::getDynamicParams() const
{
    QVariantMap params;
    for (const auto& paramDef : m_paramDefs) {
        params[paramDef.name] = m_paramValues.value(paramDef.name, QVariant(paramDef.defaultValue));
    }
    return params;
}

QVariantMap StationModel::getStatusValues() const
{
    QVariantMap status;
    status["stationName"] = m_stationName;
    status["packMLState"] = static_cast<int>(m_currentState);
    status["axisReady"] = m_axisReady;
    status["enabled"] = m_enabled;
    status["alarmCode"] = m_alarmCode;
    status["currentStepIndex"] = m_currentStepIndex;
    status["currentStepName"] = m_currentStepName;
    status["flowName"] = m_flowName;
    status["params"] = getDynamicParams();
    return status;
}
