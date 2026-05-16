#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "framework/Core/Application.h"
#include "configmanager.h"
#include "ui/OscilloscopeWidget.h"
#include "ui/StepQueueWidget.h"
#include "ui/StatusManagerWidget.h"
#include "ui/FlowEditorWidget.h"
#include "ui/DebugTerminal.h"
#include "core/OscilloscopeManager.h"
#include "core/PluginManager.h"
#include "core/SimulationEngine.h"
#include "core/ServiceBus.h"
#include "core/SystemStateManager.h"
#include "util/LogHandler.h"
#include "shared/IMotionEngine.h"
#include <QMessageBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTabWidget>
#include <QCoreApplication>
#include <QTimer>
#include <QDebug>
#include <QLabel>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_initialized(false)
{
    ui->setupUi(this);

    // 1. Initialize Application (Service Provider)
    Application* app = Application::getInstance(qApp);
    if (!app->init("config.json")) {
        qCritical() << "Application initialization failed";
        return;
    }

    // 2. Get services from ServiceBus
    auto& bus = ServiceBus::instance();
    m_simEngine = bus.getService<SimulationEngine>("SimulationEngine");
    
    // 3. Create Widgets
    m_scopeManager = new OscilloscopeManager(this);
    m_scopeWidget = new OscilloscopeWidget(this);
    m_scopeWidget->setManager(m_scopeManager);
    m_stepQueueWidget = new StepQueueWidget(this);
    m_statusManagerWidget = new StatusManagerWidget(this);
    m_flowEditorWidget = new FlowEditorWidget(this);
    m_debugTerminal = new DebugTerminal(this);

    // 4. Create Engine Selector UI
    auto tabWidget = new QTabWidget(this);
    
    auto engineBar = new QWidget(this);
    auto engineLayout = new QHBoxLayout(engineBar);
    engineLayout->addWidget(new QLabel("Engine:", this));
    
    m_engineCombo = new QComboBox(this);
    m_engineCombo->addItems({"Simulation", "Leadshine", "Inovance"});
    engineLayout->addWidget(m_engineCombo);
    
    m_engineStatusLabel = new QLabel("Status: -", this);
    engineLayout->addWidget(m_engineStatusLabel);
    engineLayout->addStretch();
    
    connect(m_engineCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int index) {
        QStringList engines = {"SimulationEngine", "LeadshineEthercat", "InovanceEthercat"};
        if (index >= 0 && index < engines.size()) {
            switchEngine(engines[index]);
        }
    });
    
    // Add engine bar to tab widget
    auto mainLayout = new QVBoxLayout();
    mainLayout->addWidget(engineBar);
    mainLayout->addWidget(tabWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    
    QWidget* centralWidget = new QWidget(this);
    centralWidget->setLayout(mainLayout);
    setCentralWidget(centralWidget);

    tabWidget->addTab(m_statusManagerWidget, "System Status");
    
    QWidget* manualTab = new QWidget();
    manualTab->setLayout(ui->verticalLayout); 
    
    tabWidget->addTab(manualTab, "Manual Control");
    tabWidget->addTab(m_scopeWidget, "Oscilloscope");
    tabWidget->addTab(m_flowEditorWidget, "Flow Editor");
    tabWidget->addTab(m_debugTerminal, "Debug Terminal");
    tabWidget->addTab(m_stepQueueWidget, "Step Queue");

    // 5. Initialize Engine Selector
    initEngineSelector();

    // 6. Load hardware plugin or fallback to simulation
    QString pluginPath = QCoreApplication::applicationDirPath() + "/plugins/LeadshineEthercat.dll";
    IMotionEngine* pluginEngine = PluginManager::instance().loadEngine(pluginPath);
    if (pluginEngine) {
        QVariantMap config;
        config["cardNo"] = 0;
        config["numAxes"] = 4;
        if (pluginEngine->initialize(config)) {
            ServiceBus::instance().registerService("MotionEngine", dynamic_cast<QObject*>(pluginEngine));
            m_currentEngineName = "LeadshineEthercat";
            qInfo() << "Leadshine EtherCAT engine initialized.";
        } else {
            qWarning() << "Leadshine board init failed, falling back to Simulation.";
            switchEngine("SimulationEngine");
        }
    } else {
        qInfo() << "No hardware plugin found, using Simulation engine.";
        switchEngine("SimulationEngine");
    }

    // 7. Initialize Managers
    m_config = new ConfigManager(this);

    // 8. Setup UI Refresh Timer
    m_uiRefreshTimer = new QTimer(this);
    connect(m_uiRefreshTimer, &QTimer::timeout, this, &MainWindow::on_refreshTimer_timeout);
    m_uiRefreshTimer->start(100);

    m_recipTimer = new QTimer(this);
    connect(m_recipTimer, &QTimer::timeout, this, &MainWindow::executeReciprocatingMove);
    m_recipRunning = false;
    m_recipAtPos1 = true;
    m_recipCycles = 0;
    m_recipMaxCycles = 0;

    // Initial load
    if (m_config->load()) {
        loadParamsToUi();
    }

    initEngineSelector();
    registerDefaultEngines();
    updateEngineStatus();

    // Mark as initialized
    m_initialized = true;
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_btnEnable_clicked()
{
    if (!isManualControlAllowed()) return;
    IMotionEngine* engine = ServiceBus::instance().getService<IMotionEngine>("MotionEngine");
    if (engine) {
        engine->setServo(ui->comboAxis->currentIndex(), true);
    }
}

void MainWindow::on_btnDisable_clicked()
{
    if (!isManualControlAllowed()) return;
    IMotionEngine* engine = ServiceBus::instance().getService<IMotionEngine>("MotionEngine");
    if (engine) {
        engine->setServo(ui->comboAxis->currentIndex(), false);
    }
}

void MainWindow::on_comboAxis_currentIndexChanged(int index) {
    Q_UNUSED(index);
}

void MainWindow::on_btnClearAlarm_clicked()
{
    if (!isManualControlAllowed()) return;
    IMotionEngine* engine = ServiceBus::instance().getService<IMotionEngine>("MotionEngine");
    if (engine) {
        engine->clearAlarm(ui->comboAxis->currentIndex());
    }
}

void MainWindow::on_btnJogP_pressed()
{
    if (!isManualControlAllowed()) return;
    IMotionEngine* engine = ServiceBus::instance().getService<IMotionEngine>("MotionEngine");
    if (engine) engine->moveJog(ui->comboAxis->currentIndex(), 1, ui->editVel->text().toDouble());
}

void MainWindow::on_btnJogP_released()
{
    IMotionEngine* engine = ServiceBus::instance().getService<IMotionEngine>("MotionEngine");
    if (engine) engine->stop(ui->comboAxis->currentIndex());
}

void MainWindow::on_btnJogN_pressed()
{
    if (!isManualControlAllowed()) return;
    IMotionEngine* engine = ServiceBus::instance().getService<IMotionEngine>("MotionEngine");
    if (engine) engine->moveJog(ui->comboAxis->currentIndex(), 0, ui->editVel->text().toDouble());
}

void MainWindow::on_btnJogN_released()
{
    IMotionEngine* engine = ServiceBus::instance().getService<IMotionEngine>("MotionEngine");
    if (engine) engine->stop(ui->comboAxis->currentIndex());
}

void MainWindow::on_btnStop_clicked()
{
    IMotionEngine* engine = ServiceBus::instance().getService<IMotionEngine>("MotionEngine");
    if (engine) engine->stop(ui->comboAxis->currentIndex());
}

void MainWindow::loadParamsToUi()
{
    ui->comboAxis->setCurrentIndex(m_config->motion.axis);
    ui->editTarget->setText(QString::number(m_config->motion.target));
    ui->editVel->setText(QString::number(m_config->motion.velocity));
    ui->editAccDec->setText(QString::number(m_config->motion.accel));
    
    ui->editHomeLow->setText(QString::number(m_config->home.lowVel));
    ui->editHomeMode->setText(QString::number(m_config->home.mode));
}

void MainWindow::saveParamsFromUi()
{
    m_config->motion.axis = ui->comboAxis->currentIndex();
    m_config->motion.target = ui->editTarget->text().toDouble();
    m_config->motion.velocity = ui->editVel->text().toDouble();
    m_config->motion.accel = ui->editAccDec->text().toDouble();

    m_config->home.lowVel = ui->editHomeLow->text().toDouble();
    m_config->home.mode = ui->editHomeMode->text().toInt();
}

void MainWindow::on_btnSave_clicked()
{
    saveParamsFromUi();
    if (m_config->save()) {
        QMessageBox::information(this, "Config Saved", "Parameters saved successfully.");
    } else {
        QMessageBox::critical(this, "Save Failed", "Could not save configuration.");
    }
}

void MainWindow::on_pushButton_PTP_clicked() {
    if (!isManualControlAllowed()) return;
    IMotionEngine* engine = ServiceBus::instance().getService<IMotionEngine>("MotionEngine");
    if (!engine) return;
    int axis = ui->comboAxis->currentIndex();
    double target = ui->editTarget->text().toDouble();
    double vel = ui->editVel->text().toDouble();
    engine->moveAbs(axis, target, vel);
    m_scopeWidget->start(axis);
}

void MainWindow::on_btnAbs_clicked()
{
    if (!isManualControlAllowed()) return;
    IMotionEngine* engine = ServiceBus::instance().getService<IMotionEngine>("MotionEngine");
    if (!engine) return;
    int axis = ui->comboAxis->currentIndex();
    double target = ui->editTarget->text().toDouble();
    double vel = ui->editVel->text().toDouble();
    engine->moveAbs(axis, target, vel);
    m_scopeWidget->start(axis);
}

void MainWindow::on_btnRel_clicked()
{
    if (!isManualControlAllowed()) return;
    IMotionEngine* engine = ServiceBus::instance().getService<IMotionEngine>("MotionEngine");
    if (!engine) return;
    int axis = ui->comboAxis->currentIndex();
    double dist = ui->editTarget->text().toDouble();
    double vel = ui->editVel->text().toDouble();
    engine->moveRel(axis, dist, vel);
    m_scopeWidget->start(axis);
}

void MainWindow::on_btnHome_clicked()
{
    if (!isManualControlAllowed()) return;
    IMotionEngine* engine = ServiceBus::instance().getService<IMotionEngine>("MotionEngine");
    if (engine) {
        QVariantMap homeParams;
        homeParams["mode"] = ui->editHomeMode->text().toInt();
        homeParams["lowSpeed"] = ui->editHomeLow->text().toDouble();
        homeParams["highSpeed"] = ui->editHomeLow->text().toDouble() * 2;
        homeParams["acc"] = ui->editAccDec->text().toDouble();
        engine->setHomingParams(ui->comboAxis->currentIndex(), homeParams);
        engine->home(ui->comboAxis->currentIndex());
    }
}

void MainWindow::on_refreshTimer_timeout()
{
    IMotionEngine* engine = ServiceBus::instance().getService<IMotionEngine>("MotionEngine");
    if (!engine) {
        ui->labelPos->setText("No Engine");
        return;
    }

    int axis = ui->comboAxis->currentIndex();
    auto state = engine->getAxisState(axis);

    ui->labelPos->setText(QString("Pos: %1  Vel: %2")
        .arg(state.position, 0, 'f', 1)
        .arg(state.velocity, 0, 'f', 1));
    
    QString statusText;
    statusText += state.isMoving ? "Moving" : "Stop";
    statusText += state.isServoOn ? " | ServoOn" : " | ServoOff";
    statusText += state.isAlarm ? " | ALARM" : "";
    ui->labelState->setText(statusText);

    if (state.isAlarm) {
        ui->labelState->setStyleSheet("color: red; font-weight: bold;");
    } else {
        ui->labelState->setStyleSheet("");
    }
}

void MainWindow::on_btnRecipStart_clicked()
{
    if (!m_recipRunning) {
        m_recipRunning = true;
        m_recipCycles = 0;
        m_recipAtPos1 = true;
        m_recipTimer->start(1000);
        ui->btnRecipStart->setText("Stop");
        executeReciprocatingMove();
    } else {
        m_recipRunning = false;
        m_recipTimer->stop();
        ui->btnRecipStart->setText("Start");
        IMotionEngine* engine = ServiceBus::instance().getService<IMotionEngine>("MotionEngine");
        if (engine) engine->stop(ui->comboAxis->currentIndex());
    }
}

void MainWindow::on_btnRecipStop_clicked()
{
    m_recipRunning = false;
    m_recipTimer->stop();
    ui->btnRecipStart->setText("Start");
    IMotionEngine* engine = ServiceBus::instance().getService<IMotionEngine>("MotionEngine");
    if (engine) engine->stop(ui->comboAxis->currentIndex());
}

void MainWindow::on_btnSetPulseEquiv_clicked()
{
    IMotionEngine* engine = ServiceBus::instance().getService<IMotionEngine>("MotionEngine");
    if (engine) {
        double equiv = 1000.0;
        engine->setPulseEquiv(ui->comboAxis->currentIndex(), equiv);
    }
}

void MainWindow::on_btnGetPulseEquiv_clicked()
{
    IMotionEngine* engine = ServiceBus::instance().getService<IMotionEngine>("MotionEngine");
    if (engine) {
        double equiv = engine->getPulseEquiv(ui->comboAxis->currentIndex());
        ui->editTarget->setText(QString::number(equiv));
    }
}

void MainWindow::initEngineSelector()
{
    // 引擎选择器已在构造函数中创建
    // 此函数保留用于后续扩展
}

void MainWindow::switchEngine(const QString& engineName)
{
    // 获取或创建目标引擎
    IMotionEngine* newEngine = ServiceBus::instance().getService<IMotionEngine>(engineName);
    if (!newEngine) {
        // 尝试动态创建引擎
        if (engineName == "SimulationEngine" && !m_simEngine) {
            m_simEngine = new SimulationEngine(this);
            ServiceBus::instance().registerService("SimulationEngine", m_simEngine);
            newEngine = m_simEngine;
        }
    }
    
    if (!newEngine) {
        qWarning() << "Engine not found and cannot be created:" << engineName;
        return;
    }
    
    // 停止当前引擎
    IMotionEngine* currentEngine = ServiceBus::instance().getService<IMotionEngine>("MotionEngine");
    if (currentEngine && currentEngine != newEngine) {
        for (int i = 0; i < 8; ++i) {
            currentEngine->stop(i);
        }
    }
    
    // 注册新引擎为活跃引擎
    ServiceBus::instance().registerService("MotionEngine", dynamic_cast<QObject*>(newEngine));
    m_currentEngineName = engineName;
    
    // 更新UI状态
    updateEngineStatus();
    
    // 同步下拉框选择
    if (m_engineCombo) {
        QStringList engines = {"SimulationEngine", "LeadshineEthercat", "InovanceEthercat"};
        int index = engines.indexOf(engineName);
        if (index >= 0 && m_engineCombo->currentIndex() != index) {
            m_engineCombo->blockSignals(true);
            m_engineCombo->setCurrentIndex(index);
            m_engineCombo->blockSignals(false);
        }
    }
    
    qInfo() << "Switched to engine:" << engineName;
}

void MainWindow::registerDefaultEngines()
{
    // 注册模拟引擎（已在构造函数中注册）
    if (m_simEngine) {
        ServiceBus::instance().registerService("SimulationEngine", m_simEngine);
    }
}

void MainWindow::updateEngineStatus()
{
    if (m_engineStatusLabel) {
        m_engineStatusLabel->setText("Current: " + m_currentEngineName);
    }
}

bool MainWindow::isManualControlAllowed() const
{
    SystemState sysState = SystemStateManager::instance().currentState();
    return (sysState != SystemState::Execute);
}

void MainWindow::executeReciprocatingMove()
{
    IMotionEngine* engine = ServiceBus::instance().getService<IMotionEngine>("MotionEngine");
    if (!engine || !m_recipRunning) return;
    
    int axis = ui->comboAxis->currentIndex();
    double vel = ui->editVel->text().toDouble();
    
    if (m_recipAtPos1) {
        engine->moveAbs(axis, 0.0, vel);
    } else {
        engine->moveAbs(axis, ui->editTarget->text().toDouble(), vel);
    }
    
    m_recipAtPos1 = !m_recipAtPos1;
    m_recipCycles++;
    
    if (m_recipMaxCycles > 0 && m_recipCycles >= m_recipMaxCycles) {
        m_recipRunning = false;
        m_recipTimer->stop();
        ui->btnRecipStart->setText("Start");
    }
}
