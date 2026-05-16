#ifndef STATUSMANAGERWIDGET_H
#define STATUSMANAGERWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QListWidget>
#include "../core/SystemStateManager.h"

/**
 * @brief 系统状态管理与监控界面
 */
class StatusManagerWidget : public QWidget {
    Q_OBJECT
public:
    explicit StatusManagerWidget(QWidget* parent = nullptr);

private slots:
    void onStateChanged(SystemState newState, SystemState oldState);
    void onModeChanged(SystemMode newMode, SystemMode oldMode);
    void onCommandReceived(const QString& cmd);
    
    // UI Commands
    void onBtnReset();
    void onBtnStart();
    void onBtnStop();
    void onBtnAbort();
    void onModeComboChanged(int index);

private:
    void setupUI();
    void updateStateDisplay(SystemState state);
    
    QLabel* m_lblStateValue;
    QLabel* m_lblModeValue;
    QComboBox* m_comboMode;
    
    QPushButton* m_btnReset;
    QPushButton* m_btnStart;
    QPushButton* m_btnStop;
    QPushButton* m_btnAbort;
    
    QListWidget* m_logList;
    
    SystemStateManager& m_stateManager;
};

#endif // STATUSMANAGERWIDGET_H
