#ifndef DEBUGTERMINAL_H
#define DEBUGTERMINAL_H

#include <QWidget>
#include <QTextEdit>
#include <QLineEdit>
#include <QVBoxLayout>
#include <QLabel>
#include <QCompleter>
#include <QStringListModel>
#include <QKeyEvent>
#include <QTimer>
#include <QMap>
#include <QVariant>

class IMotionEngine;

class DebugTerminal : public QWidget
{
    Q_OBJECT

public:
    explicit DebugTerminal(QWidget* parent = nullptr);

    void setEngine(IMotionEngine* engine);

    enum class CmdType {
        Action, Info, Config
    };

    struct CommandDef {
        QString name;
        QString syntax;
        QString desc;
        CmdType type;
    };

private slots:
    void onCommandEntered();
    void onPollTimer();
    void refreshAxisDisplay();

private:
    void setupUI();
    void setupCommands();
    void setupCompleter();
    void processCommand(const QString& input);
    void print(const QString& text, const QString& color = "#ccc");
    void printError(const QString& text);
    void printSuccess(const QString& text);
    void printInfo(const QString& text);
    void printSeparator();
    void printHelp();
    void printHelpForCommand(const QString& cmdName);
    void showSuggestions(const QString& prefix);

    // Command handlers
    void cmdHelp(const QStringList& args);
    void cmdList(const QStringList& args);
    void cmdStatus(const QStringList& args);
    void cmdEnable(const QStringList& args);
    void cmdDisable(const QStringList& args);
    void cmdStop(const QStringList& args);
    void cmdMoveAbs(const QStringList& args);
    void cmdMoveRel(const QStringList& args);
    void cmdJog(const QStringList& args);
    void cmdHome(const QStringList& args);
    void cmdSetPos(const QStringList& args);
    void cmdSetVel(const QStringList& args);
    void cmdSetAccel(const QStringList& args);
    void cmdSetJerk(const QStringList& args);
    void cmdPulseEquiv(const QStringList& args);
    void cmdClear(const QStringList& args);
    void cmdHistory(const QStringList& args);
    void cmdQuit(const QStringList& args);

    struct HandlerEntry {
        QString name;
        void (DebugTerminal::*handler)(const QStringList&);
    };

    QTextEdit* m_output;
    QLineEdit* m_input;
    QLabel* m_statusLabel;

    QCompleter* m_completer;
    QStringListModel* m_completerModel;
    QStringList m_commandNames;
    QMap<QString, HandlerEntry> m_handlers;
    QList<CommandDef> m_commands;

    IMotionEngine* m_engine = nullptr;
    QTimer m_pollTimer;

    QStringList m_history;
    int m_historyIndex = -1;

    double m_defaultVel = 100.0;
    double m_defaultAccel = 500.0;
    double m_defaultJerk = 1000.0;

    int m_currentAxis = 0;
    int m_numAxes = 4;

    bool m_eventFilterInstalled = false;
};

#endif // DEBUGTERMINAL_H
