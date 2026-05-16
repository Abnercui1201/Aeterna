#include "StatusManagerWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QDateTime>

StatusManagerWidget::StatusManagerWidget(QWidget* parent)
    : QWidget(parent), m_stateManager(SystemStateManager::instance())
{
    setupUI();
    
    connect(&m_stateManager, &SystemStateManager::stateChanged, this, &StatusManagerWidget::onStateChanged);
    connect(&m_stateManager, &SystemStateManager::modeChanged, this, &StatusManagerWidget::onModeChanged);
    connect(&m_stateManager, &SystemStateManager::commandReceived, this, &StatusManagerWidget::onCommandReceived);
    
    // Initial display
    updateStateDisplay(m_stateManager.currentState());
}

void StatusManagerWidget::setupUI() {
    auto mainLayout = new QVBoxLayout(this);
    
    // 1. Top Section: Indicators
    auto indicatorLayout = new QHBoxLayout();
    
    auto stateGroup = new QGroupBox("System State", this);
    auto stateLayout = new QVBoxLayout(stateGroup);
    m_lblStateValue = new QLabel("ABORTED", this);
    m_lblStateValue->setAlignment(Qt::AlignCenter);
    m_lblStateValue->setStyleSheet("font-size: 24pt; font-weight: bold; color: white; background-color: red; border-radius: 10px; padding: 10px;");
    stateLayout->addWidget(m_lblStateValue);
    
    auto modeGroup = new QGroupBox("System Mode", this);
    auto modeLayout = new QVBoxLayout(modeGroup);
    m_lblModeValue = new QLabel("MANUAL", this);
    m_lblModeValue->setAlignment(Qt::AlignCenter);
    m_lblModeValue->setStyleSheet("font-size: 18pt; font-weight: bold; color: #333;");
    m_comboMode = new QComboBox(this);
    m_comboMode->addItem("Manual", (int)SystemMode::Manual);
    m_comboMode->addItem("Auto", (int)SystemMode::Auto);
    m_comboMode->addItem("Semi-Auto", (int)SystemMode::SemiAuto);
    connect(m_comboMode, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &StatusManagerWidget::onModeComboChanged);
    
    modeLayout->addWidget(m_lblModeValue);
    modeLayout->addWidget(m_comboMode);
    
    indicatorLayout->addWidget(stateGroup, 2);
    indicatorLayout->addWidget(modeGroup, 1);
    mainLayout->addLayout(indicatorLayout);
    
    // 2. Middle Section: Commands
    auto cmdGroup = new QGroupBox("Control Commands", this);
    auto cmdLayout = new QHBoxLayout(cmdGroup);
    
    m_btnReset = new QPushButton("RESET", this);
    m_btnStart = new QPushButton("START", this);
    m_btnStop = new QPushButton("STOP", this);
    m_btnAbort = new QPushButton("ABORT", this);
    
    QString btnStyle = "height: 50px; font-weight: bold; font-size: 12pt;";
    m_btnReset->setStyleSheet(btnStyle + "background-color: #2196F3; color: white;");
    m_btnStart->setStyleSheet(btnStyle + "background-color: #4CAF50; color: white;");
    m_btnStop->setStyleSheet(btnStyle + "background-color: #FF9800; color: white;");
    m_btnAbort->setStyleSheet(btnStyle + "background-color: #f44336; color: white;");
    
    connect(m_btnReset, &QPushButton::clicked, this, &StatusManagerWidget::onBtnReset);
    connect(m_btnStart, &QPushButton::clicked, this, &StatusManagerWidget::onBtnStart);
    connect(m_btnStop, &QPushButton::clicked, this, &StatusManagerWidget::onBtnStop);
    connect(m_btnAbort, &QPushButton::clicked, this, &StatusManagerWidget::onBtnAbort);
    
    cmdLayout->addWidget(m_btnReset);
    cmdLayout->addWidget(m_btnStart);
    cmdLayout->addWidget(m_btnStop);
    cmdLayout->addWidget(m_btnAbort);
    
    mainLayout->addWidget(cmdGroup);
    
    // 3. Bottom Section: Log
    auto logGroup = new QGroupBox("Transition Log", this);
    auto logLayout = new QVBoxLayout(logGroup);
    m_logList = new QListWidget(this);
    logLayout->addWidget(m_logList);
    mainLayout->addWidget(logGroup);
}

void StatusManagerWidget::onStateChanged(SystemState newState, SystemState oldState) {
    Q_UNUSED(oldState);
    updateStateDisplay(newState);
    QString time = QDateTime::currentDateTime().toString("hh:mm:ss.zzz");
    m_logList->insertItem(0, QString("[%1] State: %2 -> %3").arg(time, stateToString(oldState), stateToString(newState)));
}

void StatusManagerWidget::onModeChanged(SystemMode newMode, SystemMode oldMode) {
    Q_UNUSED(oldMode);
    QString modeNames[] = {"Manual", "Auto", "Semi-Auto", "Maintenance"};
    m_lblModeValue->setText(modeNames[(int)newMode].toUpper());
    m_comboMode->setCurrentIndex((int)newMode);
}

void StatusManagerWidget::onCommandReceived(const QString& cmd) {
    QString time = QDateTime::currentDateTime().toString("hh:mm:ss.zzz");
    m_logList->insertItem(0, QString("[%1] COMMAND: %2").arg(time, cmd));
}

void StatusManagerWidget::onBtnReset() { m_stateManager.reset(); }
void StatusManagerWidget::onBtnStart() { m_stateManager.start(); }
void StatusManagerWidget::onBtnStop() { m_stateManager.stop(); }
void StatusManagerWidget::onBtnAbort() { m_stateManager.abort(); }

void StatusManagerWidget::onModeComboChanged(int index) {
    m_stateManager.setMode((SystemMode)index);
}

void StatusManagerWidget::updateStateDisplay(SystemState state) {
    m_lblStateValue->setText(stateToString(state).toUpper());
    QString color = "gray";
    switch (state) {
        case SystemState::Execute: color = "#4CAF50"; break; // Green
        case SystemState::Aborted: color = "#f44336"; break; // Red
        case SystemState::Stopping: 
        case SystemState::Stopped:  color = "#FF9800"; break; // Orange
        case SystemState::Starting:
        case SystemState::Resetting: color = "#2196F3"; break; // Blue
        case SystemState::Idle:      color = "#9E9E9E"; break; // Gray
        default: color = "#607D8B"; break; // Blue Gray
    }
    m_lblStateValue->setStyleSheet(QString("font-size: 24pt; font-weight: bold; color: white; background-color: %1; border-radius: 10px; padding: 10px;").arg(color));
}
