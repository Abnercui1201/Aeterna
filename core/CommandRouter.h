#ifndef COMMANDROUTER_H
#define COMMANDROUTER_H

#include <QObject>
#include <QString>
#include <QVariantMap>
#include "core/PackMLStateMachine.h"
#include "core/SystemState.h"

class SystemStateManager;
class StationGroupExecutor;

class CommandRouter : public QObject
{
    Q_OBJECT
public:
    explicit CommandRouter(QObject* parent = nullptr);

    void setSystemStateManager(SystemStateManager* mgr) { m_systemStateMgr = mgr; }
    void setStationGroupExecutor(StationGroupExecutor* executor) { m_executor = executor; }

    void routeCommand(const QString& source, const QString& command, const QVariantMap& params = QVariantMap());

signals:
    void commandRouted(const QString& source, const QString& command, bool success);
    void commandRejected(const QString& source, const QString& command, const QString& reason);

private:
    bool checkMode(const QString& command) const;
    bool checkState(const QString& command) const;
    bool executeCommand(const QString& command, const QVariantMap& params);

    SystemStateManager* m_systemStateMgr = nullptr;
    StationGroupExecutor* m_executor = nullptr;
};

#endif
