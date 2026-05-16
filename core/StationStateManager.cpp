#include "StationStateManager.h"
#include <mutex>

StationStateManager::StationStateManager(
    const QString& stationName,
    const QList<int>& assignedAxes,
    QObject* parent)
    : QObject(parent)
    , m_stationName(stationName)
    , m_assignedAxes(assignedAxes) {
}

bool StationStateManager::initialize() {
    m_stateMachine.setStateChangeCallback([this](PackMLState oldState, PackMLState newState) {
        emit stateChanged(oldState, newState);
    });
    m_stateMachine.transition(PackMLCommand::Enable);
    return true;
}

void StationStateManager::shutdown() {
}

bool StationStateManager::sendCommand(PackMLCommand cmd) {
    if (!m_stateMachine.canTransition(cmd)) {
        return false;
    }

    bool result = m_stateMachine.transition(cmd);

    if (cmd == PackMLCommand::Enable) {
        m_enabled.store(true);
    } else if (cmd == PackMLCommand::Disable) {
        m_enabled.store(false);
    }

    return result;
}

void StationStateManager::setAxisReady(bool ready) {
    bool oldReady = m_axisReady.load();
    m_axisReady.store(ready);
    if (oldReady != ready) {
        emit axisReadyChanged(ready);
    }
}

void StationStateManager::setEnabled(bool enabled) {
    bool oldEnabled = m_enabled.load();
    m_enabled.store(enabled);
    if (oldEnabled != enabled) {
        emit enabledChanged(enabled);
    }
}

void StationStateManager::setCurrentFlowName(const QString& name) {
    std::lock_guard<std::mutex> lock(m_flowNameMutex);
    m_currentFlowName = name;
}

QString StationStateManager::currentFlowName() const {
    std::lock_guard<std::mutex> lock(m_flowNameMutex);
    return m_currentFlowName;
}

StationStatus StationStateManager::status() const {
    StationStatus s;
    s.name = m_stationName;
    s.state = m_stateMachine.getState();
    s.alarmCode = m_alarmCode.load();
    s.executingNodeIndex = m_executingNodeIndex.load();
    s.currentFlowName = currentFlowName();
    s.enabled = m_enabled.load();
    s.axisReady = m_axisReady.load();
    return s;
}