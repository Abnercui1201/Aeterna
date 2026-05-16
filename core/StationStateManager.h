#ifndef STATIONSTATEMANAGER_H
#define STATIONSTATEMANAGER_H

#include <QObject>
#include <QString>
#include <QMap>
#include <atomic>
#include <mutex>
#include "core/PackMLStateMachine.h"

struct StationStatus {
    QString name;
    PackMLState state = PackMLState::NotStarted;
    int alarmCode = 0;
    int executingNodeIndex = -1;
    QString currentFlowName;
    bool enabled = false;
    bool axisReady = false;
};

class StationStateManager : public QObject {
    Q_OBJECT
public:
    explicit StationStateManager(
        const QString& stationName,
        const QList<int>& assignedAxes,
        QObject* parent = nullptr);

    bool initialize();
    void shutdown();

    QString stationName() const { return m_stationName; }
    QList<int> assignedAxes() const { return m_assignedAxes; }

    PackMLState getState() const { return m_stateMachine.getState(); }
    bool sendCommand(PackMLCommand cmd);

    bool isExecuting() const { return m_stateMachine.isRunning(); }
    bool isInSuspendMode() const { return m_stateMachine.isSuspended(); }

    void setAxisReady(bool ready);
    bool isAxisReady() const { return m_axisReady.load(); }

    void setEnabled(bool enabled);
    bool isEnabled() const { return m_enabled.load(); }

    void setExecutingNodeIndex(int index) { m_executingNodeIndex.store(index); }
    int executingNodeIndex() const { return m_executingNodeIndex.load(); }

    void setCurrentFlowName(const QString& name);
    QString currentFlowName() const;

    void setAlarmCode(int code) { m_alarmCode.store(code); }
    int alarmCode() const { return m_alarmCode.load(); }

    StationStatus status() const;

    const char* currentStateName() const {
        return m_stateMachine.stateToString(m_stateMachine.getState());
    }

signals:
    void stateChanged(PackMLState oldState, PackMLState newState);
    void axisReadyChanged(bool ready);
    void enabledChanged(bool enabled);

private:
    QString m_stationName;
    QList<int> m_assignedAxes;
    PackMLStateMachine m_stateMachine;
    std::atomic<bool> m_axisReady{false};
    std::atomic<bool> m_enabled{false};
    std::atomic<int> m_executingNodeIndex{-1};
    std::atomic<int> m_alarmCode{0};
    mutable std::mutex m_flowNameMutex;
    QString m_currentFlowName;
};

#endif