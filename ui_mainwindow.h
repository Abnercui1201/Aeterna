/********************************************************************************
** Form generated from reading UI file 'mainwindow.ui'
**
** Created by: Qt User Interface Compiler version 5.14.0
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_MAINWINDOW_H
#define UI_MAINWINDOW_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_MainWindow
{
public:
    QWidget *centralwidget;
    QVBoxLayout *verticalLayout;
    QGroupBox *groupBoxStatus;
    QHBoxLayout *horizontalLayout;
    QLabel *labelPos;
    QLabel *labelVel;
    QLabel *labelState;
    QGroupBox *groupBoxManual;
    QHBoxLayout *horizontalLayout_2;
    QPushButton *btnEnable;
    QPushButton *btnDisable;
    QLabel *label_10;
    QComboBox *comboAxis;
    QPushButton *btnClearAlarm;
    QPushButton *btnJogP;
    QPushButton *btnJogN;
    QPushButton *btnStop;
    QHBoxLayout *horizontalLayout_3;
    QGroupBox *groupBoxMove;
    QGridLayout *gridLayout;
    QLabel *label_4;
    QLineEdit *editTarget;
    QLabel *label_5;
    QLineEdit *editVel;
    QLabel *label_6;
    QLineEdit *editAccDec;
    QPushButton *btnAbs;
    QPushButton *btnRel;
    QGroupBox *groupBoxHome;
    QGridLayout *gridLayout_2;
    QLabel *label_7;
    QLineEdit *editHomeHigh;
    QLabel *label_8;
    QLineEdit *editHomeLow;
    QLabel *label_9;
    QHBoxLayout *horizontalLayout_4;
    QLineEdit *editHomeMode;
    QLineEdit *editHomeDir;
    QPushButton *btnHome;
    QGroupBox *groupBoxReciprocating;
    QGridLayout *gridLayout_3;
    QLabel *label_11;
    QLineEdit *editRecipPos1;
    QLabel *label_12;
    QLineEdit *editRecipPos2;
    QLabel *label_13;
    QLineEdit *editRecipVel;
    QLabel *label_14;
    QLineEdit *editRecipCycles;
    QPushButton *btnRecipStart;
    QPushButton *btnRecipStop;
    QPushButton *btnSave;
    QSpacerItem *verticalSpacer;

    void setupUi(QMainWindow *MainWindow)
    {
        if (MainWindow->objectName().isEmpty())
            MainWindow->setObjectName(QString::fromUtf8("MainWindow"));
        MainWindow->resize(800, 600);
        centralwidget = new QWidget(MainWindow);
        centralwidget->setObjectName(QString::fromUtf8("centralwidget"));
        verticalLayout = new QVBoxLayout(centralwidget);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        groupBoxStatus = new QGroupBox(centralwidget);
        groupBoxStatus->setObjectName(QString::fromUtf8("groupBoxStatus"));
        horizontalLayout = new QHBoxLayout(groupBoxStatus);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        labelPos = new QLabel(groupBoxStatus);
        labelPos->setObjectName(QString::fromUtf8("labelPos"));

        horizontalLayout->addWidget(labelPos);

        labelVel = new QLabel(groupBoxStatus);
        labelVel->setObjectName(QString::fromUtf8("labelVel"));

        horizontalLayout->addWidget(labelVel);

        labelState = new QLabel(groupBoxStatus);
        labelState->setObjectName(QString::fromUtf8("labelState"));

        horizontalLayout->addWidget(labelState);


        verticalLayout->addWidget(groupBoxStatus);

        groupBoxManual = new QGroupBox(centralwidget);
        groupBoxManual->setObjectName(QString::fromUtf8("groupBoxManual"));
        horizontalLayout_2 = new QHBoxLayout(groupBoxManual);
        horizontalLayout_2->setObjectName(QString::fromUtf8("horizontalLayout_2"));
        btnEnable = new QPushButton(groupBoxManual);
        btnEnable->setObjectName(QString::fromUtf8("btnEnable"));

        horizontalLayout_2->addWidget(btnEnable);

        btnDisable = new QPushButton(groupBoxManual);
        btnDisable->setObjectName(QString::fromUtf8("btnDisable"));

        horizontalLayout_2->addWidget(btnDisable);

        label_10 = new QLabel(groupBoxManual);
        label_10->setObjectName(QString::fromUtf8("label_10"));

        horizontalLayout_2->addWidget(label_10);

        comboAxis = new QComboBox(groupBoxManual);
        comboAxis->addItem(QString());
        comboAxis->addItem(QString());
        comboAxis->addItem(QString());
        comboAxis->addItem(QString());
        comboAxis->addItem(QString());
        comboAxis->addItem(QString());
        comboAxis->addItem(QString());
        comboAxis->addItem(QString());
        comboAxis->setObjectName(QString::fromUtf8("comboAxis"));

        horizontalLayout_2->addWidget(comboAxis);

        btnClearAlarm = new QPushButton(groupBoxManual);
        btnClearAlarm->setObjectName(QString::fromUtf8("btnClearAlarm"));

        horizontalLayout_2->addWidget(btnClearAlarm);

        btnJogP = new QPushButton(groupBoxManual);
        btnJogP->setObjectName(QString::fromUtf8("btnJogP"));

        horizontalLayout_2->addWidget(btnJogP);

        btnJogN = new QPushButton(groupBoxManual);
        btnJogN->setObjectName(QString::fromUtf8("btnJogN"));

        horizontalLayout_2->addWidget(btnJogN);

        btnStop = new QPushButton(groupBoxManual);
        btnStop->setObjectName(QString::fromUtf8("btnStop"));
        btnStop->setStyleSheet(QString::fromUtf8("background-color: red; color: white; font-weight: bold;"));

        horizontalLayout_2->addWidget(btnStop);


        verticalLayout->addWidget(groupBoxManual);

        horizontalLayout_3 = new QHBoxLayout();
        horizontalLayout_3->setObjectName(QString::fromUtf8("horizontalLayout_3"));
        groupBoxMove = new QGroupBox(centralwidget);
        groupBoxMove->setObjectName(QString::fromUtf8("groupBoxMove"));
        gridLayout = new QGridLayout(groupBoxMove);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        label_4 = new QLabel(groupBoxMove);
        label_4->setObjectName(QString::fromUtf8("label_4"));

        gridLayout->addWidget(label_4, 0, 0, 1, 1);

        editTarget = new QLineEdit(groupBoxMove);
        editTarget->setObjectName(QString::fromUtf8("editTarget"));

        gridLayout->addWidget(editTarget, 0, 1, 1, 1);

        label_5 = new QLabel(groupBoxMove);
        label_5->setObjectName(QString::fromUtf8("label_5"));

        gridLayout->addWidget(label_5, 1, 0, 1, 1);

        editVel = new QLineEdit(groupBoxMove);
        editVel->setObjectName(QString::fromUtf8("editVel"));

        gridLayout->addWidget(editVel, 1, 1, 1, 1);

        label_6 = new QLabel(groupBoxMove);
        label_6->setObjectName(QString::fromUtf8("label_6"));

        gridLayout->addWidget(label_6, 2, 0, 1, 1);

        editAccDec = new QLineEdit(groupBoxMove);
        editAccDec->setObjectName(QString::fromUtf8("editAccDec"));

        gridLayout->addWidget(editAccDec, 2, 1, 1, 1);

        btnAbs = new QPushButton(groupBoxMove);
        btnAbs->setObjectName(QString::fromUtf8("btnAbs"));

        gridLayout->addWidget(btnAbs, 3, 0, 1, 1);

        btnRel = new QPushButton(groupBoxMove);
        btnRel->setObjectName(QString::fromUtf8("btnRel"));

        gridLayout->addWidget(btnRel, 3, 1, 1, 1);


        horizontalLayout_3->addWidget(groupBoxMove);

        groupBoxHome = new QGroupBox(centralwidget);
        groupBoxHome->setObjectName(QString::fromUtf8("groupBoxHome"));
        gridLayout_2 = new QGridLayout(groupBoxHome);
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        label_7 = new QLabel(groupBoxHome);
        label_7->setObjectName(QString::fromUtf8("label_7"));

        gridLayout_2->addWidget(label_7, 0, 0, 1, 1);

        editHomeHigh = new QLineEdit(groupBoxHome);
        editHomeHigh->setObjectName(QString::fromUtf8("editHomeHigh"));

        gridLayout_2->addWidget(editHomeHigh, 0, 1, 1, 1);

        label_8 = new QLabel(groupBoxHome);
        label_8->setObjectName(QString::fromUtf8("label_8"));

        gridLayout_2->addWidget(label_8, 1, 0, 1, 1);

        editHomeLow = new QLineEdit(groupBoxHome);
        editHomeLow->setObjectName(QString::fromUtf8("editHomeLow"));

        gridLayout_2->addWidget(editHomeLow, 1, 1, 1, 1);

        label_9 = new QLabel(groupBoxHome);
        label_9->setObjectName(QString::fromUtf8("label_9"));

        gridLayout_2->addWidget(label_9, 2, 0, 1, 1);

        horizontalLayout_4 = new QHBoxLayout();
        horizontalLayout_4->setObjectName(QString::fromUtf8("horizontalLayout_4"));
        editHomeMode = new QLineEdit(groupBoxHome);
        editHomeMode->setObjectName(QString::fromUtf8("editHomeMode"));

        horizontalLayout_4->addWidget(editHomeMode);

        editHomeDir = new QLineEdit(groupBoxHome);
        editHomeDir->setObjectName(QString::fromUtf8("editHomeDir"));

        horizontalLayout_4->addWidget(editHomeDir);


        gridLayout_2->addLayout(horizontalLayout_4, 2, 1, 1, 1);

        btnHome = new QPushButton(groupBoxHome);
        btnHome->setObjectName(QString::fromUtf8("btnHome"));

        gridLayout_2->addWidget(btnHome, 3, 0, 1, 2);


        horizontalLayout_3->addWidget(groupBoxHome);

        groupBoxReciprocating = new QGroupBox(centralwidget);
        groupBoxReciprocating->setObjectName(QString::fromUtf8("groupBoxReciprocating"));
        gridLayout_3 = new QGridLayout(groupBoxReciprocating);
        gridLayout_3->setObjectName(QString::fromUtf8("gridLayout_3"));
        label_11 = new QLabel(groupBoxReciprocating);
        label_11->setObjectName(QString::fromUtf8("label_11"));

        gridLayout_3->addWidget(label_11, 0, 0, 1, 1);

        editRecipPos1 = new QLineEdit(groupBoxReciprocating);
        editRecipPos1->setObjectName(QString::fromUtf8("editRecipPos1"));

        gridLayout_3->addWidget(editRecipPos1, 0, 1, 1, 1);

        label_12 = new QLabel(groupBoxReciprocating);
        label_12->setObjectName(QString::fromUtf8("label_12"));

        gridLayout_3->addWidget(label_12, 1, 0, 1, 1);

        editRecipPos2 = new QLineEdit(groupBoxReciprocating);
        editRecipPos2->setObjectName(QString::fromUtf8("editRecipPos2"));

        gridLayout_3->addWidget(editRecipPos2, 1, 1, 1, 1);

        label_13 = new QLabel(groupBoxReciprocating);
        label_13->setObjectName(QString::fromUtf8("label_13"));

        gridLayout_3->addWidget(label_13, 2, 0, 1, 1);

        editRecipVel = new QLineEdit(groupBoxReciprocating);
        editRecipVel->setObjectName(QString::fromUtf8("editRecipVel"));

        gridLayout_3->addWidget(editRecipVel, 2, 1, 1, 1);

        label_14 = new QLabel(groupBoxReciprocating);
        label_14->setObjectName(QString::fromUtf8("label_14"));

        gridLayout_3->addWidget(label_14, 3, 0, 1, 1);

        editRecipCycles = new QLineEdit(groupBoxReciprocating);
        editRecipCycles->setObjectName(QString::fromUtf8("editRecipCycles"));

        gridLayout_3->addWidget(editRecipCycles, 3, 1, 1, 1);

        btnRecipStart = new QPushButton(groupBoxReciprocating);
        btnRecipStart->setObjectName(QString::fromUtf8("btnRecipStart"));

        gridLayout_3->addWidget(btnRecipStart, 4, 0, 1, 1);

        btnRecipStop = new QPushButton(groupBoxReciprocating);
        btnRecipStop->setObjectName(QString::fromUtf8("btnRecipStop"));

        gridLayout_3->addWidget(btnRecipStop, 4, 1, 1, 1);


        horizontalLayout_3->addWidget(groupBoxReciprocating);


        verticalLayout->addLayout(horizontalLayout_3);

        btnSave = new QPushButton(centralwidget);
        btnSave->setObjectName(QString::fromUtf8("btnSave"));

        verticalLayout->addWidget(btnSave);

        verticalSpacer = new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding);

        verticalLayout->addItem(verticalSpacer);

        MainWindow->setCentralWidget(centralwidget);

        retranslateUi(MainWindow);

        QMetaObject::connectSlotsByName(MainWindow);
    } // setupUi

    void retranslateUi(QMainWindow *MainWindow)
    {
        MainWindow->setWindowTitle(QCoreApplication::translate("MainWindow", "Aeterna Motion Control", nullptr));
        groupBoxStatus->setTitle(QCoreApplication::translate("MainWindow", "Status", nullptr));
        labelPos->setText(QCoreApplication::translate("MainWindow", "Pos: 0.00", nullptr));
        labelVel->setText(QCoreApplication::translate("MainWindow", "Vel: 0.00", nullptr));
        labelState->setText(QCoreApplication::translate("MainWindow", "State: Offline", nullptr));
        groupBoxManual->setTitle(QCoreApplication::translate("MainWindow", "Manual Control", nullptr));
        btnEnable->setText(QCoreApplication::translate("MainWindow", "Enable", nullptr));
        btnDisable->setText(QCoreApplication::translate("MainWindow", "Disable", nullptr));
        label_10->setText(QCoreApplication::translate("MainWindow", "Axis:", nullptr));
        comboAxis->setItemText(0, QCoreApplication::translate("MainWindow", "Axis 0", nullptr));
        comboAxis->setItemText(1, QCoreApplication::translate("MainWindow", "Axis 1", nullptr));
        comboAxis->setItemText(2, QCoreApplication::translate("MainWindow", "Axis 2", nullptr));
        comboAxis->setItemText(3, QCoreApplication::translate("MainWindow", "Axis 3", nullptr));
        comboAxis->setItemText(4, QCoreApplication::translate("MainWindow", "Axis 4", nullptr));
        comboAxis->setItemText(5, QCoreApplication::translate("MainWindow", "Axis 5", nullptr));
        comboAxis->setItemText(6, QCoreApplication::translate("MainWindow", "Axis 6", nullptr));
        comboAxis->setItemText(7, QCoreApplication::translate("MainWindow", "Axis 7", nullptr));

        btnClearAlarm->setText(QCoreApplication::translate("MainWindow", "Clear Alarm", nullptr));
        btnJogP->setText(QCoreApplication::translate("MainWindow", "JOG +", nullptr));
        btnJogN->setText(QCoreApplication::translate("MainWindow", "JOG -", nullptr));
        btnStop->setText(QCoreApplication::translate("MainWindow", "STOP", nullptr));
        groupBoxMove->setTitle(QCoreApplication::translate("MainWindow", "Point to Point", nullptr));
        label_4->setText(QCoreApplication::translate("MainWindow", "Target/Dist", nullptr));
        label_5->setText(QCoreApplication::translate("MainWindow", "Velocity", nullptr));
        label_6->setText(QCoreApplication::translate("MainWindow", "Acc/Dec", nullptr));
        btnAbs->setText(QCoreApplication::translate("MainWindow", "Absolute", nullptr));
        btnRel->setText(QCoreApplication::translate("MainWindow", "Relative", nullptr));
        groupBoxHome->setTitle(QCoreApplication::translate("MainWindow", "Homing", nullptr));
        label_7->setText(QCoreApplication::translate("MainWindow", "High Vel", nullptr));
        label_8->setText(QCoreApplication::translate("MainWindow", "Low Vel", nullptr));
        label_9->setText(QCoreApplication::translate("MainWindow", "Mode/Dir", nullptr));
        btnHome->setText(QCoreApplication::translate("MainWindow", "Start Homing", nullptr));
        groupBoxReciprocating->setTitle(QCoreApplication::translate("MainWindow", "Reciprocating Motion", nullptr));
        label_11->setText(QCoreApplication::translate("MainWindow", "Target Pos 1", nullptr));
        editRecipPos1->setText(QCoreApplication::translate("MainWindow", "0", nullptr));
        label_12->setText(QCoreApplication::translate("MainWindow", "Target Pos 2", nullptr));
        editRecipPos2->setText(QCoreApplication::translate("MainWindow", "1000", nullptr));
        label_13->setText(QCoreApplication::translate("MainWindow", "Velocity", nullptr));
        editRecipVel->setText(QCoreApplication::translate("MainWindow", "5000", nullptr));
        label_14->setText(QCoreApplication::translate("MainWindow", "Cycles (0=inf)", nullptr));
        editRecipCycles->setText(QCoreApplication::translate("MainWindow", "0", nullptr));
        btnRecipStart->setText(QCoreApplication::translate("MainWindow", "Start", nullptr));
        btnRecipStop->setText(QCoreApplication::translate("MainWindow", "Stop", nullptr));
        btnSave->setText(QCoreApplication::translate("MainWindow", "Save Configuration", nullptr));
    } // retranslateUi

};

namespace Ui {
    class MainWindow: public Ui_MainWindow {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_MAINWINDOW_H
