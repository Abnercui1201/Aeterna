#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QMap>
#include <QComboBox>
#include <QLabel>
#include <QToolBar>
#include <QString>
#include <QVector>

class TrajectoryResult;

class ConfigManager;
class OscilloscopeWidget;
class OscilloscopeManager;
class StepQueueWidget;
class StatusManagerWidget;
class SimulationEngine;
class DebugTerminal;

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    bool isInitialized() const { return m_initialized; }

private slots:
    void on_btnEnable_clicked();
    void on_btnDisable_clicked();
    void on_comboAxis_currentIndexChanged(int index);
    void on_btnClearAlarm_clicked();
    void on_btnJogP_pressed();
    void on_btnJogP_released();
    void on_btnJogN_pressed();
    void on_btnJogN_released();
    void on_btnStop_clicked();
    void on_btnAbs_clicked();
    void on_btnRel_clicked();
    void on_btnHome_clicked();
    void on_btnSave_clicked();
    void on_pushButton_PTP_clicked();
    void on_refreshTimer_timeout();
    void on_btnRecipStart_clicked();
    void on_btnRecipStop_clicked();
    void on_btnSetPulseEquiv_clicked();
    void on_btnGetPulseEquiv_clicked();

private:
    void loadParamsToUi();
    void saveParamsFromUi();
    void executeReciprocatingMove();
    void executeSimulatedMotion(int axis, const QString& moveType,
                                double targetPos, double vel, double accel, double jerk);
    void drawTrajectoryOnScope(const TrajectoryResult& result);
    bool isSimulationMode() const;
    bool isManualControlAllowed() const;

    void initEngineSelector();
    void switchEngine(const QString& engineName);
    void registerDefaultEngines();
    void updateEngineStatus();

    Ui::MainWindow *ui;
    ConfigManager *m_config;
    
    StatusManagerWidget* m_statusManagerWidget;
    OscilloscopeWidget *m_scopeWidget;
    OscilloscopeManager *m_scopeManager;
    StepQueueWidget* m_stepQueueWidget;
    QWidget* m_flowEditorWidget;
    DebugTerminal* m_debugTerminal;
    QTimer* m_uiRefreshTimer;
    QTimer* m_recipTimer;
    bool m_recipRunning;
    bool m_recipAtPos1;
    int m_recipCycles;
    int m_recipMaxCycles;

    // Simulation state members (opaque to avoid heavy includes in header)
    void* m_lastTrajectoryPtr = nullptr;
    QVector<double> m_simTrajPointsTime;
    QVector<double> m_simTrajPointsPos;
    QVector<double> m_simTrajPointsVel;
    QVector<double> m_simTrajPointsAcc;
    QMap<int, double> m_simPositions;
    double m_simCurrentVel = 0;
    double m_simCurrentAcc = 0;
    bool m_simMotionActive = false;
    QString m_lastTrajectoryInfo;

    SimulationEngine* m_simEngine = nullptr;
    QComboBox* m_engineCombo = nullptr;
    QLabel* m_engineStatusLabel = nullptr;
    QString m_currentEngineName;
    bool m_initialized = false;
};
#endif // MAINWINDOW_H
