#ifndef STATIONGROUPEXECUTOR_H
#define STATIONGROUPEXECUTOR_H

#include <QObject>
#include <QMap>
#include <QMutex>
#include <QList>
#include <memory>
#include <atomic>
#include "core/StationDef.h"
#include "core/AtomicChannelTable.h"
#include "core/PackMLStateMachine.h"
#include "core/AlarmDefs.h"

class FlowExecutor;
class AlarmManager;
class RecipeManager;
class CompiledFlow;
class SystemStateManager;

class StationGroupExecutor : public QObject {
    Q_OBJECT
public:
    explicit StationGroupExecutor(QObject* parent = nullptr);
    explicit StationGroupExecutor(const QString& stationName, QObject* parent = nullptr);
    ~StationGroupExecutor();

    bool configure(const StationGroupDef& groupDef);
    bool initialize();
    void shutdown();

    // PackML 状态机直接访问
    PackMLStateMachine& stateMachine() { return m_stateMachine; }
    PackMLState getState() const { return m_stateMachine.getState(); }
    bool sendCommand(PackMLCommand cmd) { return m_stateMachine.transition(cmd); }
    bool isExecuting() const { return m_stateMachine.isRunning(); }
    bool isInSuspendMode() const { return m_stateMachine.isSuspended(); }

    // 工位属性
    QString stationName() const { return m_stationName; }
    void setAxisReady(bool ready) { m_axisReady.store(ready); }
    bool isAxisReady() const { return m_axisReady.load(); }
    void setEnabled(bool enabled) { m_enabled.store(enabled); }
    bool isEnabled() const { return m_enabled.load(); }
    void setExecutingNodeIndex(int index) { m_executingNodeIndex.store(index); }
    int executingNodeIndex() const { return m_executingNodeIndex.load(); }
    void setCurrentFlowName(const QString& name) { m_currentFlowName = name; }
    QString currentFlowName() const { return m_currentFlowName; }
    void setAlarmCode(int code) { m_alarmCode.store(code); }
    int alarmCode() const { return m_alarmCode.load(); }

    // 子执行器（组合模式）
    void addChildExecutor(StationGroupExecutor* child);
    void removeChildExecutor(StationGroupExecutor* child);
    QList<StationGroupExecutor*> children() const { return m_children; }

    void startAll();      // 递归启动所有子Executor
    void stopAll();       // 递归停止所有子Executor
    void abortAll();      // 递归中止所有子Executor
    void resetAll();      // 递归复位所有子Executor

    // 原有接口（向后兼容）
    FlowExecutor* flowExecutor(const QString& name);
    RecipeManager* recipeManager(const QString& name);
    AlarmManager* alarmManager() { return m_alarmMgr; }

    bool loadFlowForStation(const QString& stationName, const CompiledFlow& flow);
    bool startStation(const QString& stationName);
    void stopStation(const QString& stationName);

    bool writeChannel(const QString& stationName, const QString& outputName,
                      double val0, double val1 = 0, double val2 = 0);
    bool readChannel(const QString& srcStation, const QString& outputName,
                     double& val0, double& val1, double& val2);
    ChannelSlot* findChannel(const QString& stationName, const QString& outputName);
    AtomicChannelTable& channelTable() { return m_channelTable; }
    QList<QString> stationNames() const;
    StationGroupDef groupDef() const { return m_groupDef; }

    // 报警恢复机制
    bool clearAlarm(int code);
    bool handleAlarmRecovery(AlarmLevel level);
    bool requiresResetting() const { return m_requiresResetting.load(); }
    void setRequiresResetting(bool required) { m_requiresResetting.store(required); }

    // 系统状态管理器引用（用于报警传播）
    void setSystemStateManager(SystemStateManager* mgr) { m_systemStateMgr = mgr; }

signals:
    void initialized();
    void stateChanged(PackMLState oldState, PackMLState newState);
    void stationStateChanged(const QString& stationName, int oldState, int newState);
    void axisReadyChanged(bool ready);
    void enabledChanged(bool enabled);
    void stepStarted(const QString& stationName, int stepIndex, const QString& stepName);
    void stepCompleted(const QString& stationName, int stepIndex, const QString& stepName);
    void flowCompleted(const QString& stationName, bool success, const QString& error);
    void alarmRaised(const QString& stationName, int code, const QString& message, AlarmLevel level);
    void alarmCleared(const QString& stationName, int code);
    void alarmPropagationToSystem(const QString& stationName, int code, const QString& message, AlarmLevel level);
    void recoveryStateChanged(const QString& stationName, AlarmRecoveryStrategy strategy);

private:
    void handleStationAlarm(const QString& stationName, int code, const QString& message, AlarmLevel level);
    void clearStationAlarm(const QString& stationName, int code);
    void propagateAlarmToSystem(const QString& stationName, int code, const QString& message, AlarmLevel level);
    bool executeRecoveryStrategy(AlarmRecoveryStrategy strategy);

    QString m_stationName;
    PackMLStateMachine m_stateMachine;  // 直接包含状态机实例
    std::atomic<bool> m_axisReady{false};
    std::atomic<bool> m_enabled{false};
    std::atomic<int> m_executingNodeIndex{-1};
    std::atomic<int> m_alarmCode{0};
    std::atomic<bool> m_requiresResetting{false};
    QString m_currentFlowName;
    QList<StationGroupExecutor*> m_children;  // 子执行器（组合模式）
    SystemStateManager* m_systemStateMgr = nullptr;  // 系统状态管理器引用

    // 原有成员（向后兼容）
    StationGroupDef m_groupDef;
    QMap<QString, FlowExecutor*> m_flowExecutors;
    QMap<QString, RecipeManager*> m_recipeManagers;
    QMap<QString, QMap<QString, ChannelSlot*>> m_outputChannels;
    AtomicChannelTable m_channelTable;
    AlarmManager* m_alarmMgr;
    QMutex m_mutex;
};

#endif