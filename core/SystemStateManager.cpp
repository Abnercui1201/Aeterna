#include "core/SystemStateManager.h"

SystemStateManager::SystemStateManager(QObject* parent)
    : QObject(parent) {
    m_stateMachine.setStateChangeCallback([this](PackMLState oldState, PackMLState newState) {
        emit stateChanged(convertState(newState), convertState(oldState));
    });
    m_stateMachine.transition(PackMLCommand::Enable);
}

void SystemStateManager::onStationAlarm(const QString& stationName, int code, const QString& message, AlarmLevel level)
{
    handleStationAlarm(stationName, code, message, level);
}

void SystemStateManager::onStationAlarmCleared(const QString& stationName, int code)
{
    handleStationAlarmCleared(stationName, code);
}

void SystemStateManager::handleStationAlarm(const QString& stationName, int code, const QString& message, AlarmLevel level)
{
    emit alarmPropagationReceived(stationName, code, message, level);
    emit systemAlarmRaised(stationName, code, message, level);
    
    if (level == AlarmLevel::AlarmStop) {
        m_stateMachine.transition(PackMLCommand::Abort);
    } else if (level == AlarmLevel::AlarmNoStop) {
        m_stateMachine.transition(PackMLCommand::Stop);
    }
}

void SystemStateManager::handleStationAlarmCleared(const QString& stationName, int code)
{
    emit systemAlarmCleared(stationName, code);
}

void SystemStateManager::setMode(SystemMode mode) {
    QMutexLocker locker(&m_mutex);
    if (m_currentMode != mode) {
        SystemMode oldMode = m_currentMode;
        m_currentMode = mode;
        locker.unlock();
        emit modeChanged(mode, oldMode);
        emit commandReceived(QString("SetMode: %1").arg((int)mode));
    }
}

bool SystemStateManager::canTransition(SystemState target) const {
    PackMLState mlTarget = convertState(target);
    if (target == SystemState::Execute) {
        return true;
    }
    if (target == SystemState::Stopped) {
        return true;
    }
    return true;
}

void SystemStateManager::transitionTo(SystemState nextState) {
    PackMLState mlState = convertState(nextState);
    m_stateMachine.transition(PackMLCommand::Start);
}

SystemState SystemStateManager::convertState(PackMLState s) {
    switch (s) {
        case PackMLState::Idle: return SystemState::Idle;
        case PackMLState::Stopped: return SystemState::Stopped;
        case PackMLState::Starting: return SystemState::Starting;
        case PackMLState::Execute: return SystemState::Execute;
        case PackMLState::Completing: return SystemState::Completing;
        case PackMLState::Complete: return SystemState::Complete;
        case PackMLState::Holding: return SystemState::Holding;
        case PackMLState::Held: return SystemState::Held;
        case PackMLState::Unholding: return SystemState::Unholding;
        case PackMLState::Suspending: return SystemState::Suspending;
        case PackMLState::Suspended: return SystemState::Suspended;
        case PackMLState::Unsuspending: return SystemState::Unsuspending;
        case PackMLState::Stopping: return SystemState::Stopping;
        case PackMLState::Aborting: return SystemState::Aborting;
        case PackMLState::Aborted: return SystemState::Aborted;
        case PackMLState::Clearing: return SystemState::Clearing;
        case PackMLState::NotStarted: return SystemState::Idle;
        default: return SystemState::Idle;
    }
}

PackMLState SystemStateManager::convertState(SystemState s) {
    switch (s) {
        case SystemState::Idle: return PackMLState::Idle;
        case SystemState::Stopped: return PackMLState::Stopped;
        case SystemState::Starting: return PackMLState::Starting;
        case SystemState::Execute: return PackMLState::Execute;
        case SystemState::Completing: return PackMLState::Completing;
        case SystemState::Complete: return PackMLState::Complete;
        case SystemState::Holding: return PackMLState::Holding;
        case SystemState::Held: return PackMLState::Held;
        case SystemState::Unholding: return PackMLState::Unholding;
        case SystemState::Suspending: return PackMLState::Suspending;
        case SystemState::Suspended: return PackMLState::Suspended;
        case SystemState::Unsuspending: return PackMLState::Unsuspending;
        case SystemState::Stopping: return PackMLState::Stopping;
        case SystemState::Aborting: return PackMLState::Aborting;
        case SystemState::Aborted: return PackMLState::Aborted;
        case SystemState::Clearing: return PackMLState::Clearing;
        default: return PackMLState::Idle;
    }
}