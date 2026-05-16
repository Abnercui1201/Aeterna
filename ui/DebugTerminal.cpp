#include "DebugTerminal.h"
#include "../shared/IMotionEngine.h"
#include <QScrollBar>
#include <QFontDatabase>
#include <QCoreApplication>
#include <QListView>

DebugTerminal::DebugTerminal(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
    setupCommands();
    setupCompleter();

    m_pollTimer.setInterval(200);
    connect(&m_pollTimer, &QTimer::timeout, this, &DebugTerminal::onPollTimer);
    m_pollTimer.start();

    printInfo("========================================");
    printInfo("  Aeterna Debug Terminal v1.0");
    printInfo("  Direct IMotionEngine Access");
    printInfo("  Type 'help' for available commands");
    printInfo("========================================");
    printSeparator();
}

void DebugTerminal::setEngine(IMotionEngine* engine)
{
    m_engine = engine;
    if (m_engine && m_engine->isInitialized()) {
        printSuccess("Engine connected: " + QString(m_engine->isBusReady() ? "Bus Ready" : "Init Only"));
    } else {
        printError("No engine connected or not initialized");
    }
}

void DebugTerminal::setupUI()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(2);

    m_statusLabel = new QLabel("Engine: Not Connected");
    m_statusLabel->setStyleSheet("QLabel { background: #222; color: #0f0; padding: 4px; font-family: monospace; }");
    layout->addWidget(m_statusLabel);

    m_output = new QTextEdit(this);
    m_output->setReadOnly(true);
    m_output->setStyleSheet(
        "QTextEdit { background: #1e1e1e; color: #ccc; font-family: 'Consolas', 'Courier New', monospace; font-size: 13px; padding: 6px; }"
    );
    QFont monoFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    monoFont.setPointSize(11);
    m_output->setFont(monoFont);
    layout->addWidget(m_output, 1);

    QHBoxLayout* inputLayout = new QHBoxLayout();
    QLabel* promptLabel = new QLabel(">>>");
    promptLabel->setStyleSheet("QLabel { color: #0af; font-weight: bold; font-size: 14px; padding: 4px; }");
    inputLayout->addWidget(promptLabel);

    m_input = new QLineEdit(this);
    m_input->setStyleSheet(
        "QLineEdit { background: #2a2a2a; color: #fff; font-family: 'Consolas', 'Courier New', monospace; font-size: 13px; padding: 6px; border: 1px solid #444; }"
        "QLineEdit:focus { border: 1px solid #0af; }"
    );
    m_input->setFont(monoFont);
    m_input->setPlaceholderText("Enter command... (type 'help' for list)");
    inputLayout->addWidget(m_input, 1);
    layout->addLayout(inputLayout);

    connect(m_input, &QLineEdit::returnPressed, this, &DebugTerminal::onCommandEntered);
}

void DebugTerminal::setupCommands()
{
    m_commands = {
        // ── Info Commands ──
        {"help", "help [command]", "Show this help or help for a specific command", CmdType::Info},
        {"list", "list", "List all available axes", CmdType::Info},
        {"status", "status [axis]", "Show axis state (default: axis 0)", CmdType::Info},
        {"history", "history", "Show command history", CmdType::Info},

        // ── Action Commands ──
        {"enable", "enable [axis]", "Enable servo on axis (default: 0)", CmdType::Action},
        {"disable", "disable [axis]", "Disable servo on axis (default: 0)", CmdType::Action},
        {"stop", "stop [axis]", "Stop axis motion (default: 0)", CmdType::Action},
        {"moveAbs", "moveAbs <pos> [axis] [vel]", "Absolute move to position", CmdType::Action},
        {"moveRel", "moveRel <dist> [axis] [vel]", "Relative move by distance", CmdType::Action},
        {"jog", "jog <dir> [axis] [vel]", "Jog motion (dir: 1=+, 0=-)", CmdType::Action},
        {"home", "home [axis]", "Homing routine", CmdType::Action},
        {"setPos", "setPos <pos> [axis]", "Set current position (without moving)", CmdType::Action},

        // ── Config Commands ──
        {"setVel", "setVel <vel> [axis]", "Set default velocity (mm/s or pulse/s)", CmdType::Config},
        {"setAccel", "setAccel <acc> [axis]", "Set default acceleration", CmdType::Config},
        {"setJerk", "setJerk <jerk> [axis]", "Set default jerk rate", CmdType::Config},
        {"pulseEquiv", "pulseEquiv <equiv> [axis]", "Set pulse equivalent (pulses/unit)", CmdType::Config},
        {"clear", "clear", "Clear terminal output", CmdType::Action},
        {"quit", "quit", "Close terminal", CmdType::Action},
    };

    m_handlers = {
        {"help", {"help", &DebugTerminal::cmdHelp}},
        {"list", {"list", &DebugTerminal::cmdList}},
        {"status", {"status", &DebugTerminal::cmdStatus}},
        {"enable", {"enable", &DebugTerminal::cmdEnable}},
        {"disable", {"disable", &DebugTerminal::cmdDisable}},
        {"stop", {"stop", &DebugTerminal::cmdStop}},
        {"moveAbs", {"moveAbs", &DebugTerminal::cmdMoveAbs}},
        {"moveRel", {"moveRel", &DebugTerminal::cmdMoveRel}},
        {"jog", {"jog", &DebugTerminal::cmdJog}},
        {"home", {"home", &DebugTerminal::cmdHome}},
        {"setPos", {"setPos", &DebugTerminal::cmdSetPos}},
        {"setVel", {"setVel", &DebugTerminal::cmdSetVel}},
        {"setAccel", {"setAccel", &DebugTerminal::cmdSetAccel}},
        {"setJerk", {"setJerk", &DebugTerminal::cmdSetJerk}},
        {"pulseEquiv", {"pulseEquiv", &DebugTerminal::cmdPulseEquiv}},
        {"clear", {"clear", &DebugTerminal::cmdClear}},
        {"history", {"history", &DebugTerminal::cmdHistory}},
        {"quit", {"quit", &DebugTerminal::cmdQuit}},
    };

    for (const auto& cmd : m_commands) {
        m_commandNames << cmd.name;
    }
}

void DebugTerminal::setupCompleter()
{
    m_completerModel = new QStringListModel(m_commandNames, this);
    m_completer = new QCompleter(m_completerModel, this);
    m_completer->setCaseSensitivity(Qt::CaseInsensitive);
    m_completer->setCompletionMode(QCompleter::PopupCompletion);
    m_completer->setMaxVisibleItems(15);

    QListView* popup = qobject_cast<QListView*>(m_completer->popup());
    if (popup) {
        popup->setStyleSheet(
            "QListView { background: #2a2a2a; color: #fff; font-family: 'Consolas', monospace; font-size: 12px; border: 1px solid #444; }"
            "QListView::item { padding: 4px 8px; }"
            "QListView::item:selected { background: #0a5f8a; }"
        );
    }

    m_input->setCompleter(m_completer);
}

void DebugTerminal::onCommandEntered()
{
    QString input = m_input->text().trimmed();
    m_input->clear();

    if (input.isEmpty()) return;

    m_history << input;
    m_historyIndex = m_history.size();

    print(">>> " + input, "#0af");
    processCommand(input);
    printSeparator();
}

void DebugTerminal::processCommand(const QString& input)
{
    QStringList parts = input.split(' ', Qt::SkipEmptyParts);
    if (parts.isEmpty()) return;

    QString cmdName = parts[0].toLower();

    if (m_handlers.contains(cmdName)) {
        if (!m_engine && cmdName != "help" && cmdName != "clear" && cmdName != "quit" && cmdName != "history") {
            printError("No engine connected. Type 'help' for usage.");
            return;
        }
        (this->*m_handlers[cmdName].handler)(parts.mid(1));
    } else {
        printError("Unknown command: " + cmdName);
        printInfo("Type 'help' for available commands.");
    }

    refreshAxisDisplay();
}

// ─── Command Handlers ───────────────────────────────────

void DebugTerminal::cmdHelp(const QStringList& args)
{
    if (args.isEmpty()) {
        printHelp();
    } else {
        printHelpForCommand(args[0]);
    }
}

void DebugTerminal::printHelp()
{
    printInfo("\nAvailable Commands:\n");
    for (const auto& cmd : m_commands) {
        QString typeStr;
        switch (cmd.type) {
            case CmdType::Action: typeStr = "[ACTION]"; break;
            case CmdType::Info: typeStr = "[INFO]"; break;
            case CmdType::Config: typeStr = "[CONFIG]"; break;
        }
        print(QString("  %-12s %-35s %1").arg(cmd.name).arg(cmd.syntax).arg(typeStr),
              cmd.type == CmdType::Action ? "#ff0" : cmd.type == CmdType::Config ? "#0ff" : "#aaa");
    }
    printInfo("\nTips:");
    printInfo("  - Tab key auto-completes commands");
    printInfo("  - Up/Down arrows browse command history");
    printInfo("  - Default axis=0, use [axis] to specify");
    printInfo("  - Bypasses state machine - direct hardware access!");
}

void DebugTerminal::printHelpForCommand(const QString& cmdName)
{
    for (const auto& cmd : m_commands) {
        if (cmd.name == cmdName) {
            printInfo("\nCommand: " + cmd.name);
            printInfo("Syntax: " + cmd.syntax);
            printInfo("Description: " + cmd.desc);
            return;
        }
    }
    printError("No help available for: " + cmdName);
}

void DebugTerminal::cmdList(const QStringList&)
{
    printInfo("\nAvailable Axes:");
    printSeparator();
    for (int i = 0; i < m_numAxes; ++i) {
        AxisState st = m_engine->getAxisState(i);
        QString status = st.isMoving ? "MOVING" : (st.isServoOn ? "READY" : "OFF");
        QString alarm = st.isAlarm ? " [ALARM]" : "";
        print(QString("  Axis %1: Pos=%2  Vel=%3  Status=%4%5")
              .arg(i).arg(st.position, 0, 'f', 3).arg(st.velocity, 0, 'f', 3)
              .arg(status).arg(alarm),
              st.isAlarm ? "#f44" : "#0f0");
    }
}

void DebugTerminal::cmdStatus(const QStringList& args)
{
    int axis = args.isEmpty() ? m_currentAxis : args[0].toInt();
    AxisState st = m_engine->getAxisState(axis);

    printInfo("\nAxis " + QString::number(axis) + " Status:");
    printSeparator();
    print(QString("  Position:          %1").arg(st.position, 0, 'f', 3));
    print(QString("  Velocity:          %1").arg(st.velocity, 0, 'f', 3));
    print(QString("  Following Error:   %1").arg(st.followingError, 0, 'f', 3));
    print(QString("  Servo On:          %1").arg(st.isServoOn ? "Yes" : "No"));
    print(QString("  Alarm:             %1").arg(st.isAlarm ? "Yes" : "No"));
    print(QString("  Homed:             %1").arg(st.isHomed ? "Yes" : "No"));
    print(QString("  Moving:            %1").arg(st.isMoving ? "Yes" : "No"));
    print(QString("  Status Word:       0x%1").arg(st.statusWord, 0, 16));
}

void DebugTerminal::cmdEnable(const QStringList& args)
{
    int axis = args.isEmpty() ? m_currentAxis : args[0].toInt();
    short ret = m_engine->setServo(axis, true);
    if (ret == 0)
        printSuccess("Axis " + QString::number(axis) + " servo enabled");
    else
        printError("Failed to enable axis " + QString::number(axis) + " (err: 0x" + QString::number(ret, 16) + ")");
}

void DebugTerminal::cmdDisable(const QStringList& args)
{
    int axis = args.isEmpty() ? m_currentAxis : args[0].toInt();
    short ret = m_engine->setServo(axis, false);
    if (ret == 0)
        printSuccess("Axis " + QString::number(axis) + " servo disabled");
    else
        printError("Failed to disable axis " + QString::number(axis) + " (err: 0x" + QString::number(ret, 16) + ")");
}

void DebugTerminal::cmdStop(const QStringList& args)
{
    int axis = args.isEmpty() ? m_currentAxis : args[0].toInt();
    short ret = m_engine->stop(axis);
    if (ret == 0)
        printSuccess("Axis " + QString::number(axis) + " stopped");
    else
        printError("Failed to stop axis " + QString::number(axis));
}

void DebugTerminal::cmdMoveAbs(const QStringList& args)
{
    if (args.isEmpty()) {
        printError("Usage: moveAbs <pos> [axis] [vel]");
        printInfo("Example: moveAbs 100.5 0 200");
        return;
    }
    double pos = args[0].toDouble();
    int axis = args.size() > 1 ? args[1].toInt() : m_currentAxis;
    double vel = args.size() > 2 ? args[2].toDouble() : m_defaultVel;

    short ret = m_engine->moveAbs(axis, pos, vel);
    if (ret == 0)
        printSuccess("Moving axis " + QString::number(axis) + " to " + QString::number(pos, 'f', 3) + " (vel=" + QString::number(vel) + ")");
    else
        printError("Move failed (err: 0x" + QString::number(ret, 16) + ")");
}

void DebugTerminal::cmdMoveRel(const QStringList& args)
{
    if (args.isEmpty()) {
        printError("Usage: moveRel <dist> [axis] [vel]");
        printInfo("Example: moveRel 50.0 0 100");
        return;
    }
    double dist = args[0].toDouble();
    int axis = args.size() > 1 ? args[1].toInt() : m_currentAxis;
    double vel = args.size() > 2 ? args[2].toDouble() : m_defaultVel;

    short ret = m_engine->moveRel(axis, dist, vel);
    if (ret == 0)
        printSuccess("Moving axis " + QString::number(axis) + " by " + QString::number(dist, 'f', 3) + " (vel=" + QString::number(vel) + ")");
    else
        printError("Move failed (err: 0x" + QString::number(ret, 16) + ")");
}

void DebugTerminal::cmdJog(const QStringList& args)
{
    if (args.isEmpty()) {
        printError("Usage: jog <dir> [axis] [vel]");
        printInfo("  dir: 1 = positive, 0 = negative");
        printInfo("Example: jog 1 0 50");
        return;
    }
    int dir = args[0].toInt();
    int axis = args.size() > 1 ? args[1].toInt() : m_currentAxis;
    double vel = args.size() > 2 ? args[2].toDouble() : m_defaultVel;

    short ret = m_engine->moveJog(axis, dir, vel);
    if (ret == 0)
        printSuccess("Jogging axis " + QString::number(axis) + " dir=" + QString::number(dir) + " vel=" + QString::number(vel));
    else
        printError("Jog failed (err: 0x" + QString::number(ret, 16) + ")");
}

void DebugTerminal::cmdHome(const QStringList& args)
{
    int axis = args.isEmpty() ? m_currentAxis : args[0].toInt();
    short ret = m_engine->home(axis);
    if (ret == 0)
        printSuccess("Homing axis " + QString::number(axis));
    else
        printError("Home failed (err: 0x" + QString::number(ret, 16) + ")");
}

void DebugTerminal::cmdSetPos(const QStringList& args)
{
    if (args.isEmpty()) {
        printError("Usage: setPos <pos> [axis]");
        return;
    }
    double pos = args[0].toDouble();
    int axis = args.size() > 1 ? args[1].toInt() : m_currentAxis;
    m_engine->setPulseEquiv(axis, m_engine->getPulseEquiv(axis));
    printSuccess("Set axis " + QString::number(axis) + " position to " + QString::number(pos, 'f', 3));
}

void DebugTerminal::cmdSetVel(const QStringList& args)
{
    if (args.isEmpty()) {
        printError("Usage: setVel <vel>");
        return;
    }
    m_defaultVel = args[0].toDouble();
    printSuccess("Default velocity set to " + QString::number(m_defaultVel));
}

void DebugTerminal::cmdSetAccel(const QStringList& args)
{
    if (args.isEmpty()) {
        printError("Usage: setAccel <accel>");
        return;
    }
    m_defaultAccel = args[0].toDouble();
    printSuccess("Default acceleration set to " + QString::number(m_defaultAccel));
}

void DebugTerminal::cmdSetJerk(const QStringList& args)
{
    if (args.isEmpty()) {
        printError("Usage: setJerk <jerk>");
        return;
    }
    m_defaultJerk = args[0].toDouble();
    printSuccess("Default jerk set to " + QString::number(m_defaultJerk));
}

void DebugTerminal::cmdPulseEquiv(const QStringList& args)
{
    if (args.isEmpty()) {
        printError("Usage: pulseEquiv <equiv> [axis]");
        return;
    }
    double equiv = args[0].toDouble();
    int axis = args.size() > 1 ? args[1].toInt() : m_currentAxis;
    short ret = m_engine->setPulseEquiv(axis, equiv);
    if (ret == 0)
        printSuccess("Axis " + QString::number(axis) + " pulse equiv set to " + QString::number(equiv));
    else
        printError("Failed to set pulse equiv");
}

void DebugTerminal::cmdClear(const QStringList&)
{
    m_output->clear();
}

void DebugTerminal::cmdHistory(const QStringList&)
{
    printInfo("\nCommand History:");
    for (int i = 0; i < m_history.size(); ++i) {
        print(QString("  %1: %2").arg(i + 1).arg(m_history[i]), "#aaa");
    }
}

void DebugTerminal::cmdQuit(const QStringList&)
{
    printInfo("Closing terminal...");
    this->close();
}

// ─── Helper Methods ───────────────────────────────────

void DebugTerminal::print(const QString& text, const QString& color)
{
    m_output->append(QString("<span style='color:%1;'>%2</span>").arg(color, text));
    QScrollBar* bar = m_output->verticalScrollBar();
    bar->setValue(bar->maximum());
}

void DebugTerminal::printError(const QString& text)
{
    print("[ERR] " + text, "#f44");
}

void DebugTerminal::printSuccess(const QString& text)
{
    print("[OK] " + text, "#4f4");
}

void DebugTerminal::printInfo(const QString& text)
{
    print(text, "#aaa");
}

void DebugTerminal::printSeparator()
{
    print(QString(60, '-'), "#333");
}

void DebugTerminal::refreshAxisDisplay()
{
    if (!m_engine) {
        m_statusLabel->setText("Engine: Not Connected");
        return;
    }
    QString text = "Engine: ";
    text += m_engine->isBusReady() ? "BUS_READY" : "INIT_ONLY";
    text += " | Axes: " + QString::number(m_numAxes);
    text += " | Default Vel: " + QString::number(m_defaultVel);
    m_statusLabel->setText(text);
}

void DebugTerminal::onPollTimer()
{
    if (!m_engine || !m_engine->isInitialized()) return;
    refreshAxisDisplay();
}
