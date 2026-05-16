#ifndef SYSTEMSTATEMANAGER_H
#define SYSTEMSTATEMANAGER_H

#include <QObject>
#include <QMutex>
#include <QString>
#include <atomic>
#include "SystemState.h"
#include "core/PackMLStateMachine.h"
#include "core/AlarmDefs.h"

class SystemStateManager : public QObject {
    Q_OBJECT
public:
    static SystemStateManager& instance() {
        static SystemStateManager _instance;
        return _instance;
    }

    SystemState currentState() const { return convertState(m_stateMachine.getState()); }
    SystemMode currentMode() const { return m_currentMode; }

    void reset() { m_stateMachine.transition(PackMLCommand::Reset); }
    void start() { m_stateMachine.transition(PackMLCommand::Start); }
    void stop() { m_stateMachine.transition(PackMLCommand::Stop); }
    void abort() { m_stateMachine.transition(PackMLCommand::Abort); }
    void hold() { m_stateMachine.transition(PackMLCommand::Hold); }
    void unhold() { m_stateMachine.transition(PackMLCommand::Unhold); }
    void suspend() { m_stateMachine.transition(PackMLCommand::Suspend); }
    void unsuspend() { m_stateMachine.transition(PackMLCommand::Unsuspend); }
    bool transition(PackMLCommand cmd) { return m_stateMachine.transition(cmd); }

    void setMode(SystemMode mode);
    bool canTransition(SystemState target) const;

    const char* stateName() const {
        return m_stateMachine.stateToString(m_stateMachine.getState());
    }

    bool isRunning() const { return m_stateMachine.isRunning(); }
    bool isSuspended() const { return m_stateMachine.isSuspended(); }

    void handleStationAlarm(const QString& stationName, int code, const QString& message, AlarmLevel level);
    void handleStationAlarmCleared(const QString& stationName, int code);

signals:
    void stateChanged(SystemState newState, SystemState oldState);
    void modeChanged(SystemMode newMode, SystemMode oldMode);
    void commandReceived(const QString& command);
    void systemAlarmRaised(const QString& stationName, int code, const QString& message, AlarmLevel level);
    void systemAlarmCleared(const QString& stationName, int code);
    void alarmPropagationReceived(const QString& stationName, int code, const QString& message, AlarmLevel level);

public slots:
    void onStationAlarm(const QString& stationName, int code, const QString& message, AlarmLevel level);
    void onStationAlarmCleared(const QString& stationName, int code);

private:
    SystemStateManager(QObject* parent = nullptr);
    void transitionTo(SystemState nextState);

    static SystemState convertState(PackMLState s);
    static PackMLState convertState(SystemState s);

    PackMLStateMachine m_stateMachine;
    SystemMode m_currentMode = SystemMode::Manual;
    mutable QMutex m_mutex;
};

#endif