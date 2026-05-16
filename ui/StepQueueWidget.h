#ifndef STEPQUEUEWIDGET_H
#define STEPQUEUEWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QComboBox>
#include <QLabel>
#include <QTextEdit>
#include <QStackedWidget>
#include "../core/StepSequenceManager.h"

class StepQueueWidget : public QWidget {
    Q_OBJECT
public:
    explicit StepQueueWidget(QWidget* parent = nullptr);
    
private slots:
    void onAddClicked();
    void onDeleteClicked();
    void onClearClicked();
    void onRunClicked();
    void onStopClicked();
    void onSaveClicked();
    void onLoadClicked();
    
    void onStepStarted(int index, const StepAction& step);
    void onStepFinished(int index, const StepAction& step);
    void onSequenceFinished();

private:
    void setupUI();
    void updateTable();
    void updateInputFields();
    
    QTableWidget* m_table;
    StepSequenceManager* m_manager;
    
    QComboBox* m_comboType;
    QComboBox* m_comboAxis;
    QComboBox* m_comboCoord;
    QLineEdit* m_editTarget;
    QLineEdit* m_editVel;
    QLineEdit* m_editDelay;
    QLineEdit* m_editMultiAxis;
    QLineEdit* m_editMultiTarget;
    QLineEdit* m_editArcRadius;
    QComboBox* m_comboArcDir;
    
    QPushButton* m_btnAdd;
    QPushButton* m_btnRun;
    QPushButton* m_btnStop;
    QPushButton* m_btnSave;
    QPushButton* m_btnLoad;
    QLabel* m_lblStatus;
    
    QWidget* m_singleAxisWidget;
    QWidget* m_multiAxisWidget;
    QWidget* m_arcWidget;
    QStackedWidget* m_stackedWidget;
};

#endif // STEPQUEUEWIDGET_H
