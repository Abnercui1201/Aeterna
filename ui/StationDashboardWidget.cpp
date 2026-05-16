#include "ui/StationDashboardWidget.h"
#include <QMessageBox>

StationDashboardWidget::StationDashboardWidget(QWidget* parent)
    : BaseView(parent)
{
    setupUI();
}

StationDashboardWidget::~StationDashboardWidget()
{
}

void StationDashboardWidget::setStationModel(StationModel* model)
{
    m_model = model;
    if (m_model) {
        connect(m_model, &StationModel::stationStateChanged, this, [this]() { updateView(); });
        connect(m_model, &StationModel::packMLStateChanged, this, [this]() { updateView(); });
        connect(m_model, &StationModel::alarmChanged, this, [this]() { updateView(); });
        connect(m_model, &StationModel::stepChanged, this, [this]() { updateView(); });
        connect(m_model, &StationModel::paramValueChanged, this, [this](const QString& name, const QVariant&) {
            updateView();
        });
        updateView();
    }
}

void StationDashboardWidget::updateView()
{
    updateControlButtons();
    updateStatusDisplay();
    updateParamsDisplay();
    updateAlarmDisplay();
}

void StationDashboardWidget::setupUI()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(5, 5, 5, 5);
    mainLayout->setSpacing(10);

    setupControlPanel();
    setupStatusPanel();
    setupParamsPanel();
    setupAlarmPanel();

    QScrollArea* scrollArea = new QScrollArea(this);
    QWidget* contentWidget = new QWidget();
    QVBoxLayout* contentLayout = new QVBoxLayout(contentWidget);
    contentLayout->addWidget(m_controlGroup);
    contentLayout->addWidget(m_statusGroup);
    contentLayout->addWidget(m_paramsGroup);
    contentLayout->addWidget(m_alarmGroup);
    contentLayout->addStretch();
    
    scrollArea->setWidget(contentWidget);
    scrollArea->setWidgetResizable(true);
    
    mainLayout->addWidget(scrollArea);
}

void StationDashboardWidget::setupControlPanel()
{
    m_controlGroup = new QGroupBox("Control", this);
    QHBoxLayout* layout = new QHBoxLayout(m_controlGroup);
    
    m_btnStart = new QPushButton("▶ Start");
    m_btnStart->setStyleSheet("background-color: #4CAF50; color: white; padding: 10px;");
    connect(m_btnStart, &QPushButton::clicked, this, &StationDashboardWidget::onStartClicked);
    layout->addWidget(m_btnStart);
    
    m_btnStop = new QPushButton("⏹ Stop");
    m_btnStop->setStyleSheet("background-color: #FF9800; color: white; padding: 10px;");
    connect(m_btnStop, &QPushButton::clicked, this, &StationDashboardWidget::onStopClicked);
    layout->addWidget(m_btnStop);
    
    m_btnAbort = new QPushButton("⛔ Abort");
    m_btnAbort->setStyleSheet("background-color: #F44336; color: white; padding: 10px;");
    connect(m_btnAbort, &QPushButton::clicked, this, &StationDashboardWidget::onAbortClicked);
    layout->addWidget(m_btnAbort);
    
    m_btnReset = new QPushButton("🔄 Reset");
    m_btnReset->setStyleSheet("background-color: #2196F3; color: white; padding: 10px;");
    connect(m_btnReset, &QPushButton::clicked, this, &StationDashboardWidget::onResetClicked);
    layout->addWidget(m_btnReset);
}

void StationDashboardWidget::setupStatusPanel()
{
    m_statusGroup = new QGroupBox("Status", this);
    QGridLayout* layout = new QGridLayout(m_statusGroup);
    
    layout->addWidget(new QLabel("Station:"), 0, 0);
    m_lblStationName = new QLabel("-");
    layout->addWidget(m_lblStationName, 0, 1);
    
    layout->addWidget(new QLabel("State:"), 1, 0);
    m_lblState = new QLabel("Idle");
    layout->addWidget(m_lblState, 1, 1);
    
    layout->addWidget(new QLabel("Axis Ready:"), 2, 0);
    m_lblAxisReady = new QLabel("No");
    layout->addWidget(m_lblAxisReady, 2, 1);
    
    layout->addWidget(new QLabel("Enabled:"), 3, 0);
    m_lblEnabled = new QLabel("No");
    layout->addWidget(m_lblEnabled, 3, 1);
    
    layout->addWidget(new QLabel("Current Step:"), 4, 0);
    m_lblCurrentStep = new QLabel("-");
    layout->addWidget(m_lblCurrentStep, 4, 1);
    
    layout->addWidget(new QLabel("Flow:"), 5, 0);
    m_lblFlowName = new QLabel("-");
    layout->addWidget(m_lblFlowName, 5, 1);
}

void StationDashboardWidget::setupParamsPanel()
{
    m_paramsGroup = new QGroupBox("Parameters", this);
    QVBoxLayout* mainLayout = new QVBoxLayout(m_paramsGroup);
    mainLayout->setContentsMargins(5, 5, 5, 5);
    
    m_paramsTabs = new QTabWidget(this);
    mainLayout->addWidget(m_paramsTabs);
}

void StationDashboardWidget::setupAlarmPanel()
{
    m_alarmGroup = new QGroupBox("Alarm", this);
    QVBoxLayout* layout = new QVBoxLayout(m_alarmGroup);
    
    QHBoxLayout* codeLayout = new QHBoxLayout();
    codeLayout->addWidget(new QLabel("Code:"));
    m_lblAlarmCode = new QLabel("0");
    codeLayout->addWidget(m_lblAlarmCode);
    layout->addLayout(codeLayout);
    
    QHBoxLayout* msgLayout = new QHBoxLayout();
    msgLayout->addWidget(new QLabel("Message:"));
    m_lblAlarmMessage = new QLabel("No Alarm");
    msgLayout->addWidget(m_lblAlarmMessage);
    layout->addLayout(msgLayout);
    
    QHBoxLayout* levelLayout = new QHBoxLayout();
    levelLayout->addWidget(new QLabel("Level:"));
    m_lblAlarmLevel = new QLabel("-");
    levelLayout->addWidget(m_lblAlarmLevel);
    layout->addLayout(levelLayout);
    
    QHBoxLayout* recoveryLayout = new QHBoxLayout();
    recoveryLayout->addWidget(new QLabel("Recovery:"));
    m_lblRecoveryStrategy = new QLabel("-");
    recoveryLayout->addWidget(m_lblRecoveryStrategy);
    layout->addLayout(recoveryLayout);
    
    layout->addWidget(new QLabel("Severity:"));
    m_alarmSeverityBar = new QProgressBar();
    m_alarmSeverityBar->setRange(0, 3);
    m_alarmSeverityBar->setValue(0);
    layout->addWidget(m_alarmSeverityBar);
    
    QHBoxLayout* btnLayout = new QHBoxLayout();
    m_btnClearAlarm = new QPushButton("Clear Alarm");
    m_btnClearAlarm->setStyleSheet("background-color: #9C27B0; color: white; padding: 8px;");
    connect(m_btnClearAlarm, &QPushButton::clicked, this, &StationDashboardWidget::onClearAlarmClicked);
    btnLayout->addWidget(m_btnClearAlarm);
    
    m_btnResetStation = new QPushButton("Reset Station");
    m_btnResetStation->setStyleSheet("background-color: #FF5722; color: white; padding: 8px;");
    connect(m_btnResetStation, &QPushButton::clicked, this, &StationDashboardWidget::onResetClicked);
    btnLayout->addWidget(m_btnResetStation);
    
    layout->addLayout(btnLayout);
}

void StationDashboardWidget::updateControlButtons()
{
    if (!m_model) return;
    
    PackMLState state = m_model->packMLState();
    int alarmCode = m_model->alarmCode();
    
    m_btnStart->setEnabled(state == PackMLState::Idle || state == PackMLState::Stopped);
    m_btnStop->setEnabled(state == PackMLState::Execute || state == PackMLState::Starting);
    m_btnAbort->setEnabled(state != PackMLState::Aborted && state != PackMLState::Idle);
    m_btnReset->setEnabled(state == PackMLState::Aborted);
    m_btnClearAlarm->setEnabled(alarmCode > 0);
    m_btnResetStation->setEnabled(state == PackMLState::Aborted || state == PackMLState::Stopped);
}

void StationDashboardWidget::updateStatusDisplay()
{
    if (!m_model) return;
    
    m_lblStationName->setText(m_model->stationName());
    
    QString stateText;
    switch (m_model->packMLState()) {
        case PackMLState::Idle: stateText = "Idle"; break;
        case PackMLState::Starting: stateText = "Starting"; break;
        case PackMLState::Execute: stateText = "Execute"; break;
        case PackMLState::Stopped: stateText = "Stopped"; break;
        case PackMLState::Aborted: stateText = "Aborted"; break;
        default: stateText = "Unknown"; break;
    }
    m_lblState->setText(stateText);
    
    m_lblAxisReady->setText(m_model->isAxisReady() ? "Yes" : "No");
    m_lblAxisReady->setStyleSheet(m_model->isAxisReady() ? "color: green;" : "color: red;");
    
    m_lblEnabled->setText(m_model->isEnabled() ? "Yes" : "No");
    m_lblEnabled->setStyleSheet(m_model->isEnabled() ? "color: green;" : "color: red;");
    
    if (m_model->currentStepIndex() >= 0) {
        m_lblCurrentStep->setText(QString("[%1] %2").arg(m_model->currentStepIndex()).arg(m_model->currentStepName()));
    } else {
        m_lblCurrentStep->setText("-");
    }
    
    m_lblFlowName->setText(m_model->flowName());
}

void StationDashboardWidget::updateParamsDisplay()
{
    if (!m_model) return;
    
    m_paramsTabs->clear();
    m_paramEditorsByGroup.clear();
    m_paramsLayouts.clear();
    
    QStringList groups = m_model->paramGroups();
    
    if (groups.isEmpty()) {
        QWidget* emptyWidget = new QWidget();
        QVBoxLayout* layout = new QVBoxLayout(emptyWidget);
        layout->addWidget(new QLabel("No parameters registered"));
        m_paramsTabs->addTab(emptyWidget, "General");
        return;
    }
    
    for (const QString& group : groups) {
        QWidget* groupWidget = new QWidget();
        QScrollArea* scrollArea = new QScrollArea();
        scrollArea->setWidgetResizable(true);
        scrollArea->setWidget(groupWidget);
        
        QGridLayout* layout = new QGridLayout(groupWidget);
        m_paramsLayouts[group] = layout;
        
        int row = 0;
        for (const auto& paramDef : m_model->paramsByGroup(group)) {
            QString labelText = paramDef.description.isEmpty() ? paramDef.name : paramDef.description;
            if (!paramDef.unit.isEmpty()) {
                labelText += " (" + paramDef.unit + ")";
            }
            labelText += ":";
            
            QLabel* label = new QLabel(labelText);
            QLineEdit* editor = new QLineEdit();
            editor->setText(m_model->paramValue(paramDef.name).toString());
            
            connect(editor, &QLineEdit::editingFinished, this, [this, paramDef, editor]() {
                emit paramValueChanged(paramDef.name, editor->text());
            });
            
            m_paramEditorsByGroup[group][paramDef.name] = editor;
            layout->addWidget(label, row, 0);
            layout->addWidget(editor, row, 1);
            row++;
        }
        
        layout->setRowStretch(row, 1);
        m_paramsTabs->addTab(scrollArea, group);
    }
}

void StationDashboardWidget::updateAlarmDisplay()
{
    if (!m_model) return;
    
    int alarmCode = m_model->alarmCode();
    m_lblAlarmCode->setText(QString::number(alarmCode));
    
    if (alarmCode > 0) {
        m_lblAlarmMessage->setText("Alarm Active");
        m_lblAlarmMessage->setStyleSheet("color: red;");
        
        AlarmLevel level = AlarmLevel::Notice;
        if (alarmCode > 3000) {
            level = AlarmLevel::AlarmStop;
        } else if (alarmCode > 2000) {
            level = AlarmLevel::AlarmNoStop;
        } else if (alarmCode > 1000) {
            level = AlarmLevel::Warning;
        }
        
        QString levelText;
        switch (level) {
            case AlarmLevel::Notice: levelText = "Notice"; break;
            case AlarmLevel::Warning: levelText = "Warning"; break;
            case AlarmLevel::AlarmNoStop: levelText = "Serious"; break;
            case AlarmLevel::AlarmStop: levelText = "Fatal"; break;
        }
        m_lblAlarmLevel->setText(levelText);
        
        AlarmRecoveryStrategy strategy = getRecoveryStrategyForLevel(level);
        QString strategyText;
        switch (strategy) {
            case AlarmRecoveryStrategy::AutoClear: strategyText = "Auto Clear"; break;
            case AlarmRecoveryStrategy::ManualClear: strategyText = "Manual Clear"; break;
            case AlarmRecoveryStrategy::Resetting: strategyText = "Station Reset"; break;
            case AlarmRecoveryStrategy::SystemReset: strategyText = "System Reset"; break;
        }
        m_lblRecoveryStrategy->setText(strategyText);
        
        m_alarmSeverityBar->setValue(static_cast<int>(level));
        
        if (level == AlarmLevel::AlarmStop) {
            m_alarmSeverityBar->setStyleSheet("QProgressBar::chunk { background: #F44336; }");
        } else if (level == AlarmLevel::AlarmNoStop) {
            m_alarmSeverityBar->setStyleSheet("QProgressBar::chunk { background: #FF9800; }");
        } else if (level == AlarmLevel::Warning) {
            m_alarmSeverityBar->setStyleSheet("QProgressBar::chunk { background: #FFC107; }");
        } else {
            m_alarmSeverityBar->setStyleSheet("QProgressBar::chunk { background: #2196F3; }");
        }
    } else {
        m_lblAlarmMessage->setText("No Alarm");
        m_lblAlarmMessage->setStyleSheet("color: green;");
        m_lblAlarmLevel->setText("-");
        m_lblRecoveryStrategy->setText("-");
        m_alarmSeverityBar->setValue(0);
        m_alarmSeverityBar->setStyleSheet("");
    }
}

void StationDashboardWidget::onStartClicked()
{
    emit startRequested();
}

void StationDashboardWidget::onStopClicked()
{
    emit stopRequested();
}

void StationDashboardWidget::onAbortClicked()
{
    emit abortRequested();
}

void StationDashboardWidget::onResetClicked()
{
    emit resetRequested();
}

void StationDashboardWidget::onClearAlarmClicked()
{
    emit clearAlarmRequested();
}

void StationDashboardWidget::onParamValueChanged(const QString& paramName, const QString& value)
{
    Q_UNUSED(paramName);
    Q_UNUSED(value);
}
