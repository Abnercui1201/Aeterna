#pragma once

#include "framework/MVC/BaseController.h"
#include "framework/MVC/StationModel.h"
#include "core/StationGroupExecutor.h"
#include <QTimer>

class StationController : public BaseController
{
    Q_OBJECT
public:
    explicit StationController(StationModel* model, QObject* parent = nullptr);
    ~StationController() override;

    void setStationGroupExecutor(StationGroupExecutor* executor);
    void setStationName(const QString& stationName);

public slots:
    void onStart();
    void onStop();
    void onAbort();
    void onReset();
    void onClearAlarm();

    void setParamValue(const QString& paramName, const QVariant& value);
    QVariant getParamValue(const QString& paramName) const;

signals:
    void commandSent(const QString& command);
    void paramChanged(const QString& paramName, const QVariant& value);

private slots:
    void onStationAlarm(const QString& stationName, int code, const QString& message, AlarmLevel level);
    void onStationAlarmCleared(const QString& stationName, int code);
    void onExecutorStateChanged(PackMLState oldState, PackMLState newState);
    void onExecutorStepStarted(const QString& stationName, int stepIndex, const QString& stepName);
    void onExecutorStepCompleted(const QString& stationName, int stepIndex, const QString& stepName);
    void onRecoveryStateChanged(const QString& stationName, AlarmRecoveryStrategy strategy);

private:
    void connectExecutorSignals();
    void updateModelFromExecutor();

    StationGroupExecutor* m_executor = nullptr;
    QString m_stationName;
    QTimer* m_updateTimer = nullptr;
};
