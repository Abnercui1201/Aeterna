#include "core/CommandRouter.h"
#include "core/SystemStateManager.h"
#include "core/StationGroupExecutor.h"
#include "core/AlarmManager.h"
#include <QDebug>

CommandRouter::CommandRouter(QObject* parent)
    : QObject(parent)
{
}

void CommandRouter::routeCommand(const QString& source, const QString& command, const QVariantMap& params)
{
    qDebug() << "CommandRouter::routeCommand - Source:" << source << "Command:" << command;

    if (!checkMode(command)) {
        QString reason = QString("Command '%1' not allowed in current mode").arg(command);
        qWarning() << reason;
        emit commandRejected(source, command, reason);
        return;
    }

    if (!checkState(command)) {
        QString reason = QString("Command '%1' not allowed in current state").arg(command);
        qWarning() << reason;
        emit commandRejected(source, command, reason);
        return;
    }

    bool success = executeCommand(command, params);
    emit commandRouted(source, command, success);
}

bool CommandRouter::checkMode(const QString& command) const
{
    if (!m_systemStateMgr) return false;

    SystemMode mode = m_systemStateMgr->currentMode();

    if (command == "Start" || command == "Reset") {
        return mode == SystemMode::Auto;
    }

    if (command == "Jog" || command == "PTP" || command == "Home") {
        return mode == SystemMode::Manual;
    }

    if (command == "ClearAlarm") {
        return true;
    }

    return true;
}

bool CommandRouter::checkState(const QString& command) const
{
    if (!m_systemStateMgr) return false;

    SystemState state = m_systemStateMgr->currentState();

    if (command == "Start") {
        return state == SystemState::Idle || state == SystemState::Stopped;
    }

    if (command == "Reset") {
        return state == SystemState::Stopped || state == SystemState::Aborted;
    }

    if (command == "Stop" || command == "Abort") {
        return state != SystemState::Stopped && state != SystemState::Aborted;
    }

    if (command == "ClearAlarm") {
        return true;
    }

    return true;
}

bool CommandRouter::executeCommand(const QString& command, const QVariantMap& params)
{
    if (command == "Start") {
        if (m_systemStateMgr) m_systemStateMgr->start();
        if (m_executor) m_executor->startAll();
        return true;
    }

    if (command == "Stop") {
        if (m_systemStateMgr) m_systemStateMgr->stop();
        if (m_executor) m_executor->stopAll();
        return true;
    }

    if (command == "Abort") {
        if (m_systemStateMgr) m_systemStateMgr->abort();
        if (m_executor) m_executor->abortAll();
        return true;
    }

    if (command == "Reset") {
        if (m_systemStateMgr) m_systemStateMgr->reset();
        if (m_executor) m_executor->resetAll();
        return true;
    }

    if (command == "ClearAlarm") {
        if (m_executor) {
            m_executor->clearAlarm(0);
        }
        return true;
    }

    if (command == "ClearAlarmCode") {
        int code = params.value("code", 0).toInt();
        if (m_executor) {
            m_executor->clearAlarm(code);
        }
        return true;
    }

    qWarning() << "Unknown command:" << command;
    return false;
}
