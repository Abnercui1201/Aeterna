#include "core/StationGroupExecutor.h"
#include "core/FlowExecutor.h"
#include "core/AlarmManager.h"
#include "core/RecipeManager.h"
#include "core/SystemStateManager.h"

StationGroupExecutor::StationGroupExecutor(QObject* parent)
    : QObject(parent)
    , m_alarmMgr(new AlarmManager(this))
{
    m_stateMachine.setStateChangeCallback([this](PackMLState oldState, PackMLState newState) {
        emit stateChanged(oldState, newState);
    });
}

StationGroupExecutor::StationGroupExecutor(const QString& stationName, QObject* parent)
    : QObject(parent)
    , m_stationName(stationName)
    , m_alarmMgr(new AlarmManager(this))
{
    m_stateMachine.setStateChangeCallback([this](PackMLState oldState, PackMLState newState) {
        emit stateChanged(oldState, newState);
    });
}

StationGroupExecutor::~StationGroupExecutor()
{
    shutdown();
}

void StationGroupExecutor::addChildExecutor(StationGroupExecutor* child)
{
    if (!child || m_children.contains(child)) return;
    m_children.append(child);
    connect(child, &StationGroupExecutor::stateChanged, this, [this](PackMLState, PackMLState) {
    });
}

void StationGroupExecutor::removeChildExecutor(StationGroupExecutor* child)
{
    if (!child) return;
    m_children.removeAll(child);
}

void StationGroupExecutor::startAll()
{
    for (auto* child : m_children) {
        child->startAll();
    }
    m_stateMachine.transition(PackMLCommand::Start);
}

void StationGroupExecutor::stopAll()
{
    for (auto* child : m_children) {
        child->stopAll();
    }
    m_stateMachine.transition(PackMLCommand::Stop);
}

void StationGroupExecutor::abortAll()
{
    for (auto* child : m_children) {
        child->abortAll();
    }
    m_stateMachine.transition(PackMLCommand::Abort);
}

void StationGroupExecutor::resetAll()
{
    for (auto* child : m_children) {
        child->resetAll();
    }
    m_stateMachine.transition(PackMLCommand::Reset);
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
        auto* executor = new FlowExecutor(this);
        executor->setStationName(stationDef.name);
        
        connect(executor, &FlowExecutor::stepStarted, this, [this, name = stationDef.name](int idx, const QString& step) {
            emit stepStarted(name, idx, step);
        });
        connect(executor, &FlowExecutor::stepCompleted, this, [this, name = stationDef.name](int idx, const QString& step) {
            emit stepCompleted(name, idx, step);
        });
        connect(executor, &FlowExecutor::flowCompleted, this, [this, name = stationDef.name](bool ok, const QString& err) {
            emit flowCompleted(name, ok, err);
        });
        connect(executor, &FlowExecutor::alarmRaised, this, [this, name = stationDef.name](int code, const QString& station, const QString& message, int level) {
            handleStationAlarm(name, code, message, static_cast<AlarmLevel>(level));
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

    m_recipeManagers.clear();
    m_outputChannels.clear();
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

void StationGroupExecutor::stopStation(const QString& stationName)
{
    FlowExecutor* executor = flowExecutor(stationName);
    if (executor) executor->requestStop();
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
    return m_flowExecutors.keys();
}

void StationGroupExecutor::handleStationAlarm(const QString& stationName, int code, const QString& message, AlarmLevel level)
{
    m_alarmCode.store(code);
    
    emit alarmRaised(stationName, code, message, level);
    
    AlarmRecoveryStrategy strategy = getRecoveryStrategyForLevel(level);
    emit recoveryStateChanged(stationName, strategy);
    
    if (level == AlarmLevel::AlarmStop) {
        m_stateMachine.transition(PackMLCommand::Abort);
        m_requiresResetting.store(true);
        propagateAlarmToSystem(stationName, code, message, level);
    } else if (level == AlarmLevel::AlarmNoStop) {
        m_stateMachine.transition(PackMLCommand::Stop);
        m_requiresResetting.store(true);
        propagateAlarmToSystem(stationName, code, message, level);
    } else if (level == AlarmLevel::Warning) {
        propagateAlarmToSystem(stationName, code, message, level);
    }
    
    if (m_alarmMgr) {
        m_alarmMgr->raiseAlarm(code, stationName, message);
    }
}

bool StationGroupExecutor::clearAlarm(int code)
{
    if (m_alarmCode.load() == code || code == 0) {
        clearStationAlarm(m_stationName, code);
        
        if (m_alarmMgr) {
            m_alarmMgr->clearAlarm(code);
        }
        
        if (code == 0 || m_alarmCode.load() == 0) {
            m_requiresResetting.store(false);
        }
        return true;
    }
    return false;
}

bool StationGroupExecutor::handleAlarmRecovery(AlarmLevel level)
{
    AlarmRecoveryStrategy strategy = getRecoveryStrategyForLevel(level);
    return executeRecoveryStrategy(strategy);
}

bool StationGroupExecutor::executeRecoveryStrategy(AlarmRecoveryStrategy strategy)
{
    switch (strategy) {
        case AlarmRecoveryStrategy::AutoClear:
            clearAlarm(0);
            return true;
            
        case AlarmRecoveryStrategy::ManualClear:
            emit recoveryStateChanged(m_stationName, strategy);
            return false;
            
        case AlarmRecoveryStrategy::Resetting:
            if (m_stateMachine.getState() == PackMLState::Stopped || 
                m_stateMachine.getState() == PackMLState::Aborted) {
                m_stateMachine.transition(PackMLCommand::Reset);
                m_requiresResetting.store(false);
                emit recoveryStateChanged(m_stationName, strategy);
                return true;
            }
            return false;
            
        case AlarmRecoveryStrategy::SystemReset:
            if (m_systemStateMgr) {
                m_systemStateMgr->transition(PackMLCommand::Reset);
            }
            m_requiresResetting.store(true);
            emit recoveryStateChanged(m_stationName, strategy);
            return false;
            
        default:
            return false;
    }
}

void StationGroupExecutor::propagateAlarmToSystem(const QString& stationName, int code, const QString& message, AlarmLevel level)
{
    emit alarmPropagationToSystem(stationName, code, message, level);
    
    if (m_systemStateMgr) {
        m_systemStateMgr->handleStationAlarm(stationName, code, message, level);
    }
}

void StationGroupExecutor::clearStationAlarm(const QString& stationName, int code)
{
    emit alarmCleared(stationName, code);
    
    if (m_alarmCode.load() == code) {
        m_alarmCode.store(0);
    }
}
