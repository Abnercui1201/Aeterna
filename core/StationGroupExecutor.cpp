#include "core/StationGroupExecutor.h"
#include "core/StationStateManager.h"
#include "core/FlowExecutor.h"
#include "core/AlarmManager.h"
#include "core/RecipeManager.h"

StationGroupExecutor::StationGroupExecutor(QObject* parent)
    : QObject(parent)
    , m_alarmMgr(new AlarmManager(this))
{
}

StationGroupExecutor::~StationGroupExecutor()
{
    shutdown();
}

bool StationGroupExecutor::configure(const StationGroupDef& groupDef)
{
    QMutexLocker locker(&m_mutex);
    m_groupDef = groupDef;
    return true;
}

bool StationGroupExecutor::initialize()
{
    QMutexLocker locker(&m_mutex);

    for (const auto& stationDef : m_groupDef.stations) {
        auto* mgr = new StationStateManager(stationDef.name, stationDef.axes, this);
        connect(mgr, &StationStateManager::stateChanged, this, [this, name = stationDef.name](PackMLState oldS, PackMLState newS) {
            emit stationStateChanged(name, (int)oldS, (int)newS);
        });

        mgr->initialize();
        m_stationManagers[stationDef.name] = mgr;

        auto* executor = new FlowExecutor(this);
        executor->setStationManager(mgr);
        connect(executor, &FlowExecutor::stepStarted, this, [this, name = stationDef.name](int idx, const QString& step) {
            emit stepStarted(name, idx, step);
        });
        connect(executor, &FlowExecutor::stepCompleted, this, [this, name = stationDef.name](int idx, const QString& step) {
            emit stepCompleted(name, idx, step);
        });
        connect(executor, &FlowExecutor::flowCompleted, this, [this, name = stationDef.name](bool ok, const QString& err) {
            emit flowCompleted(name, ok, err);
        });

        m_flowExecutors[stationDef.name] = executor;

        auto* recipeMgr = new RecipeManager(this);
        recipeMgr->setStationName(stationDef.name);
        for (const auto& recipe : stationDef.recipes) {
            recipeMgr->addRecipe(recipe);
        }
        if (!stationDef.activeRecipe.isEmpty()) {
            recipeMgr->activateRecipe(stationDef.activeRecipe);
        }
        m_recipeManagers[stationDef.name] = recipeMgr;

        for (const auto& outputDef : stationDef.statusOutputs) {
            ChannelSlot* slot = m_channelTable.allocate(
                qPrintable(stationDef.name + "." + outputDef.name),
                ChannelMode::Passthrough, 0);
            if (slot) {
                m_outputChannels[stationDef.name][outputDef.name] = slot;
            }
        }
    }

    locker.unlock();
    emit initialized();
    return true;
}

void StationGroupExecutor::shutdown()
{
    for (auto* executor : m_flowExecutors) {
        executor->stop();
        delete executor;
    }
    m_flowExecutors.clear();

    for (auto* mgr : m_stationManagers) {
        mgr->shutdown();
        delete mgr;
    }
    m_stationManagers.clear();

    m_recipeManagers.clear();
    m_outputChannels.clear();
}

StationStateManager* StationGroupExecutor::stationManager(const QString& name)
{
    auto it = m_stationManagers.find(name);
    if (it != m_stationManagers.end()) return it.value();
    return nullptr;
}

FlowExecutor* StationGroupExecutor::flowExecutor(const QString& name)
{
    auto it = m_flowExecutors.find(name);
    if (it != m_flowExecutors.end()) return it.value();
    return nullptr;
}

RecipeManager* StationGroupExecutor::recipeManager(const QString& name)
{
    auto it = m_recipeManagers.find(name);
    if (it != m_recipeManagers.end()) return it.value();
    return nullptr;
}

bool StationGroupExecutor::loadFlowForStation(const QString& stationName, const CompiledFlow& flow)
{
    FlowExecutor* executor = flowExecutor(stationName);
    if (!executor) return false;
    return executor->loadFlow(flow);
}

bool StationGroupExecutor::startStation(const QString& stationName)
{
    FlowExecutor* executor = flowExecutor(stationName);
    if (!executor) return false;
    return executor->start();
}

void StationGroupExecutor::startAll()
{
    for (auto it = m_flowExecutors.begin(); it != m_flowExecutors.end(); ++it) {
        it.value()->start();
    }
}

void StationGroupExecutor::stopStation(const QString& stationName)
{
    FlowExecutor* executor = flowExecutor(stationName);
    if (executor) executor->requestStop();
}

void StationGroupExecutor::stopAll()
{
    for (auto* executor : m_flowExecutors) {
        executor->requestStop();
    }
}

void StationGroupExecutor::abortAll()
{
    for (auto* executor : m_flowExecutors) {
        executor->requestAbort();
    }
}

bool StationGroupExecutor::writeChannel(const QString& stationName, const QString& outputName,
                  double val0, double val1, double val2)
{
    ChannelSlot* slot = findChannel(stationName, outputName);
    if (!slot) return false;
    slot->data[0] = val0;
    slot->data[1] = val1;
    slot->data[2] = val2;
    slot->sequence.fetch_add(1);
    return true;
}

bool StationGroupExecutor::readChannel(const QString& srcStation, const QString& outputName,
                 double& val0, double& val1, double& val2)
{
    ChannelSlot* slot = findChannel(srcStation, outputName);
    if (!slot) return false;
    val0 = slot->data[0];
    val1 = slot->data[1];
    val2 = slot->data[2];
    return true;
}

ChannelSlot* StationGroupExecutor::findChannel(const QString& stationName, const QString& outputName)
{
    auto stationIt = m_outputChannels.find(stationName);
    if (stationIt == m_outputChannels.end()) return nullptr;
    auto outputIt = stationIt.value().find(outputName);
    if (outputIt == stationIt.value().end()) return nullptr;
    return outputIt.value();
}

QList<QString> StationGroupExecutor::stationNames() const
{
    return m_stationManagers.keys();
}