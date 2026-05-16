#ifndef SYSTEMSTATEMANAGER_H
#define SYSTEMSTATEMANAGER_H

#include <QObject>
#include <QMutex>
#include <QString>
#include <atomic>
#include "SystemState.h"
#include "core/PackMLStateMachine.h"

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

    void setMode(SystemMode mode);
    bool canTransition(SystemState target) const;

    const char* stateName() const {
        return m_stateMachine.stateToString(m_stateMachine.getState());
    }

    bool isRunning() const { return m_stateMachine.isRunning(); }
    bool isSuspended() const { return m_stateMachine.isSuspended(); }

signals:
    void stateChanged(SystemState newState, SystemState oldState);
    void modeChanged(SystemMode newMode, SystemMode oldMode);
    void commandReceived(const QString& command);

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