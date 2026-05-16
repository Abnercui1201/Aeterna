#ifndef STATIONGROUPEXECUTOR_H
#define STATIONGROUPEXECUTOR_H

#include <QObject>
#include <QMap>
#include <QMutex>
#include <memory>
#include "core/StationDef.h"
#include "core/AtomicChannelTable.h"

class StationStateManager;
class FlowExecutor;
class AlarmManager;
class RecipeManager;
class CompiledFlow;

class StationGroupExecutor : public QObject {
    Q_OBJECT
public:
    explicit StationGroupExecutor(QObject* parent = nullptr);
    ~StationGroupExecutor();

    bool configure(const StationGroupDef& groupDef);
    bool initialize();
    void shutdown();

    StationStateManager* stationManager(const QString& name);
    FlowExecutor* flowExecutor(const QString& name);
    RecipeManager* recipeManager(const QString& name);
    AlarmManager* alarmManager() { return m_alarmMgr; }

    bool loadFlowForStation(const QString& stationName, const CompiledFlow& flow);
    bool startStation(const QString& stationName);
    void startAll();
    void stopStation(const QString& stationName);
    void stopAll();
    void abortAll();

    bool writeChannel(const QString& stationName, const QString& outputName,
                      double val0, double val1 = 0, double val2 = 0);
    bool readChannel(const QString& srcStation, const QString& outputName,
                     double& val0, double& val1, double& val2);
    ChannelSlot* findChannel(const QString& stationName, const QString& outputName);
    AtomicChannelTable& channelTable() { return m_channelTable; }
    QList<QString> stationNames() const;
    StationGroupDef groupDef() const { return m_groupDef; }

signals:
    void initialized();
    void stationStateChanged(const QString& stationName, int oldState, int newState);
    void stepStarted(const QString& stationName, int stepIndex, const QString& stepName);
    void stepCompleted(const QString& stationName, int stepIndex, const QString& stepName);
    void flowCompleted(const QString& stationName, bool success, const QString& error);

private:
    StationGroupDef m_groupDef;
    QMap<QString, StationStateManager*> m_stationManagers;
    QMap<QString, FlowExecutor*> m_flowExecutors;
    QMap<QString, RecipeManager*> m_recipeManagers;
    QMap<QString, QMap<QString, ChannelSlot*>> m_outputChannels;
    AtomicChannelTable m_channelTable;
    AlarmManager* m_alarmMgr;
    QMutex m_mutex;
};

#endif