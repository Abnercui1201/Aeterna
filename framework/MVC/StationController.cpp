#include "framework/MVC/StationController.h"
#include "core/AlarmManager.h"

StationController::StationController(StationModel* model, QObject* parent)
    : BaseController(parent)
{
    m_model = model;
    m_updateTimer = new QTimer(this);
    m_updateTimer->setInterval(100);
    connect(m_updateTimer, &QTimer::timeout, this, [this]() {
        updateModelFromExecutor();
    });
}

StationController::~StationController()
{
}

void StationController::setStationGroupExecutor(StationGroupExecutor* executor)
{
    m_executor = executor;
    connectExecutorSignals();
    m_updateTimer->start();
}

void StationController::setStationName(const QString& stationName)
{
    m_stationName = stationName;
}

void StationController::onStart()
{
    if (m_executor) {
        m_executor->startAll();
        emit commandSent("Start");
    }
}

void StationController::onStop()
{
    if (m_executor) {
        m_executor->stopAll();
        emit commandSent("Stop");
    }
}

void StationController::onAbort()
{
    if (m_executor) {
        m_executor->abortAll();
        emit commandSent("Abort");
    }
}

void StationController::onReset()
{
    if (m_executor) {
        m_executor->resetAll();
        emit commandSent("Reset");
    }
}

void StationController::onClearAlarm()
{
    if (m_executor) {
        auto* alarmMgr = m_executor->alarmManager();
        if (alarmMgr) {
            auto activeAlarms = alarmMgr->activeAlarms();
            for (const auto& record : activeAlarms) {
                alarmMgr->clearAlarm(record.id);
            }
        }
        emit commandSent("ClearAlarm");
    }
}

void StationController::setParamValue(const QString& paramName, const QVariant& value)
{
    StationModel* model = qobject_cast<StationModel*>(m_model);
    if (model) {
        model->setParamValue(paramName, value);
        emit paramChanged(paramName, value);
    }
}

QVariant StationController::getParamValue(const QString& paramName) const
{
    StationModel* model = qobject_cast<StationModel*>(m_model);
    if (model) {
        return model->paramValue(paramName);
    }
    return QVariant();
}

void StationController::onStationAlarm(const QString& stationName, int code, const QString& message, AlarmLevel level)
{
    Q_UNUSED(message);
    Q_UNUSED(level);
    if (stationName == m_stationName) {
        StationModel* model = qobject_cast<StationModel*>(m_model);
        if (model) {
            model->setAlarmCode(code);
        }
    }
}

void StationController::onStationAlarmCleared(const QString& stationName, int code)
{
    if (stationName == m_stationName && code == 0) {
        StationModel* model = qobject_cast<StationModel*>(m_model);
        if (model) {
            model->setAlarmCode(0);
        }
    }
}

void StationController::onRecoveryStateChanged(const QString& stationName, AlarmRecoveryStrategy strategy)
{
    if (stationName == m_stationName) {
        if (strategy == AlarmRecoveryStrategy::AutoClear) {
            onClearAlarm();
        }
    }
}

void StationController::onExecutorStateChanged(PackMLState oldState, PackMLState newState)
{
    Q_UNUSED(oldState);
    StationModel* model = qobject_cast<StationModel*>(m_model);
    if (model) {
        model->setPackMLState(newState);
    }
}

void StationController::onExecutorStepStarted(const QString& stationName, int stepIndex, const QString& stepName)
{
    if (stationName == m_stationName) {
        StationModel* model = qobject_cast<StationModel*>(m_model);
        if (model) {
            model->setCurrentStep(stepIndex, stepName);
        }
    }
}

void StationController::onExecutorStepCompleted(const QString& stationName, int stepIndex, const QString& stepName)
{
    Q_UNUSED(stepIndex);
    Q_UNUSED(stepName);
    if (stationName == m_stationName) {
        StationModel* model = qobject_cast<StationModel*>(m_model);
        if (model) {
            model->setCurrentStep(-1, "");
        }
    }
}

void StationController::connectExecutorSignals()
{
    if (!m_executor) return;

    connect(m_executor, &StationGroupExecutor::alarmRaised,
            this, &StationController::onStationAlarm);
    connect(m_executor, &StationGroupExecutor::alarmCleared,
            this, &StationController::onStationAlarmCleared);
    connect(m_executor, &StationGroupExecutor::stateChanged,
            this, &StationController::onExecutorStateChanged);
    connect(m_executor, &StationGroupExecutor::stepStarted,
            this, &StationController::onExecutorStepStarted);
    connect(m_executor, &StationGroupExecutor::stepCompleted,
            this, &StationController::onExecutorStepCompleted);
    connect(m_executor, &StationGroupExecutor::recoveryStateChanged,
            this, &StationController::onRecoveryStateChanged);
}

void StationController::updateModelFromExecutor()
{
    if (!m_executor) return;

    StationModel* model = qobject_cast<StationModel*>(m_model);
    if (!model) return;

    model->setAxisReady(m_executor->isAxisReady());
    model->setEnabled(m_executor->isEnabled());
    model->setAlarmCode(m_executor->alarmCode());
    model->setPackMLState(m_executor->getState());
}
