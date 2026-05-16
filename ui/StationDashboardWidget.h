#pragma once

#include "framework/MVC/BaseView.h"
#include "framework/MVC/StationModel.h"
#include "core/AlarmDefs.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QGroupBox>
#include <QProgressBar>
#include <QComboBox>
#include <QScrollArea>

class StationDashboardWidget : public BaseView
{
    Q_OBJECT
public:
    explicit StationDashboardWidget(QWidget* parent = nullptr);
    ~StationDashboardWidget() override;

    void setStationModel(StationModel* model);

public slots:
    void updateView();

signals:
    void startRequested();
    void stopRequested();
    void abortRequested();
    void resetRequested();
    void clearAlarmRequested();
    void paramValueChanged(const QString& paramName, const QVariant& value);

private slots:
    void onStartClicked();
    void onStopClicked();
    void onAbortClicked();
    void onResetClicked();
    void onClearAlarmClicked();
    void onParamValueChanged(const QString& paramName, const QString& value);

private:
    void setupUI();
    void setupControlPanel();
    void setupStatusPanel();
    void setupParamsPanel();
    void setupAlarmPanel();
    void updateControlButtons();
    void updateStatusDisplay();
    void updateParamsDisplay();
    void updateAlarmDisplay();

    StationModel* m_model = nullptr;

    // 控制面板
    QGroupBox* m_controlGroup;
    QPushButton* m_btnStart;
    QPushButton* m_btnStop;
    QPushButton* m_btnAbort;
    QPushButton* m_btnReset;

    // 状态面板
    QGroupBox* m_statusGroup;
    QLabel* m_lblStationName;
    QLabel* m_lblState;
    QLabel* m_lblAxisReady;
    QLabel* m_lblEnabled;
    QLabel* m_lblCurrentStep;
    QLabel* m_lblFlowName;

    // 参数面板
    QGroupBox* m_paramsGroup;
    QTabWidget* m_paramsTabs;
    QMap<QString, QGridLayout*> m_paramsLayouts;
    QMap<QString, QMap<QString, QLineEdit*>> m_paramEditorsByGroup;

    // 报警面板
    QGroupBox* m_alarmGroup;
    QLabel* m_lblAlarmCode;
    QLabel* m_lblAlarmMessage;
    QLabel* m_lblAlarmLevel;
    QLabel* m_lblRecoveryStrategy;
    QProgressBar* m_alarmSeverityBar;
    QPushButton* m_btnClearAlarm;
    QPushButton* m_btnResetStation;
};
