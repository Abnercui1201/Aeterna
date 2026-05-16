#ifndef RUNCONTROLPANEL_H
#define RUNCONTROLPANEL_H

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QProgressBar>
#include <QComboBox>
#include <QTimer>
#include <QGroupBox>
#include "core/StationGroupExecutor.h"
#include "core/FlowExecutor.h"
#include "core/FlowCompiler.h"
#include "core/AlarmManager.h"

class RunControlPanel : public QWidget {
    Q_OBJECT
public:
    explicit RunControlPanel(StationGroupExecutor* executor, QWidget* parent = nullptr)
        : QWidget(parent), m_executor(executor) {
        setupUI();

        m_refreshTimer = new QTimer(this);
        m_refreshTimer->setInterval(100);
        connect(m_refreshTimer, &QTimer::timeout, this, &RunControlPanel::refresh);
        m_refreshTimer->start();
    }

    void setFlowGraph(const QString& stationName, const FlowGraphData& graph) {
        CompiledFlow flow = FlowCompiler::compile(graph);
        m_executor->loadFlowForStation(stationName, flow);
        m_currentStation = stationName;
        m_progressBar->setMaximum(flow.steps.size());
        m_labelFlowName->setText(graph.name);
    }

signals:
    void runStarted(const QString& station);
    void runStopped(const QString& station);
    void recipeChanged(const QString& station, const QString& recipeName);

private:
    void setupUI() {
        QVBoxLayout* mainLayout = new QVBoxLayout(this);
        mainLayout->setContentsMargins(4, 4, 4, 4);

        QGroupBox* flowGroup = new QGroupBox("流程控制");
        QVBoxLayout* flowLayout = new QVBoxLayout(flowGroup);

        QHBoxLayout* topRow = new QHBoxLayout();
        topRow->addWidget(new QLabel("工位:"));
        m_comboStation = new QComboBox();
        m_comboStation->setMinimumWidth(120);
        topRow->addWidget(m_comboStation);

        m_labelFlowName = new QLabel("未加载流程");
        m_labelFlowName->setStyleSheet("font-weight:bold; color:#80c0ff;");
        topRow->addWidget(m_labelFlowName);
        topRow->addStretch();
        flowLayout->addLayout(topRow);

        m_progressBar = new QProgressBar();
        m_progressBar->setTextVisible(true);
        m_progressBar->setFormat("步骤 %v / %m");
        flowLayout->addWidget(m_progressBar);

        QHBoxLayout* btnRow = new QHBoxLayout();
        m_btnStart = new QPushButton("▶ 启动");
        m_btnStart->setStyleSheet("QPushButton{background:#308030; color:white; font-weight:bold; padding:6px 16px;}");
        m_btnPause = new QPushButton("⏸ 暂停");
        m_btnPause->setStyleSheet("QPushButton{background:#808030; color:white; font-weight:bold; padding:6px 16px;}");
        m_btnStop = new QPushButton("⏹ 停止");
        m_btnStop->setStyleSheet("QPushButton{background:#a04030; color:white; font-weight:bold; padding:6px 16px;}");
        m_btnAbort = new QPushButton("紧急停止");
        m_btnAbort->setStyleSheet("QPushButton{background:#c82020; color:white; font-weight:bold; padding:6px 16px;}");

        btnRow->addWidget(m_btnStart);
        btnRow->addWidget(m_btnPause);
        btnRow->addWidget(m_btnStop);
        btnRow->addWidget(m_btnAbort);
        btnRow->addStretch();
        flowLayout->addLayout(btnRow);

        mainLayout->addWidget(flowGroup);

        QGroupBox* statusGroup = new QGroupBox("运行状态");
        QVBoxLayout* statusLayout = new QVBoxLayout(statusGroup);
        m_labelStatus = new QLabel("就绪");
        m_labelStatus->setStyleSheet("font-size:14px; font-weight:bold; padding:4px;");
        statusLayout->addWidget(m_labelStatus);

        m_labelStepInfo = new QLabel("");
        statusLayout->addWidget(m_labelStepInfo);
        mainLayout->addWidget(statusGroup);

        mainLayout->addStretch();

        connect(m_btnStart, &QPushButton::clicked, this, [this]() {
            QString station = m_comboStation->currentText();
            if (!station.isEmpty()) {
                m_executor->startStation(station);
                emit runStarted(station);
            }
        });

        connect(m_btnPause, &QPushButton::clicked, this, [this]() {
            QString station = m_comboStation->currentText();
            FlowExecutor* fe = m_executor->flowExecutor(station);
            if (fe) {
                if (fe->isPaused()) fe->requestResume();
                else fe->requestPause();
            }
        });

        connect(m_btnStop, &QPushButton::clicked, this, [this]() {
            QString station = m_comboStation->currentText();
            m_executor->stopStation(station);
            emit runStopped(station);
        });

        connect(m_btnAbort, &QPushButton::clicked, this, [this]() {
            m_executor->abortAll();
        });

        connect(m_executor, &StationGroupExecutor::stepStarted, this,
                [this](const QString& name, int idx, const QString& step) {
            if (name == m_comboStation->currentText()) {
                m_progressBar->setValue(idx + 1);
                m_labelStepInfo->setText(QString("执行: %1").arg(step));
            }
        });

        connect(m_executor, &StationGroupExecutor::flowCompleted, this,
                [this](const QString& name, bool ok, const QString& err) {
            if (name == m_comboStation->currentText()) {
                m_labelStatus->setText(ok ? "完成" : "失败");
                m_labelStatus->setStyleSheet(
                    ok ? "font-size:14px; font-weight:bold; padding:4px; background:#308030; color:white;"
                       : "font-size:14px; font-weight:bold; padding:4px; background:#c83030; color:white;");
                m_progressBar->setValue(ok ? m_progressBar->maximum() : 0);
                if (!ok) m_labelStepInfo->setText(QString("错误: %1").arg(err));
            }
        });

        connect(m_executor, &StationGroupExecutor::initialized, this, [this]() {
            m_comboStation->clear();
            m_comboStation->addItems(m_executor->stationNames());
        });
    }

    void refresh() {
        if (m_comboStation->currentText().isEmpty()) return;
        QString station = m_comboStation->currentText();

        StationStateManager* mgr = m_executor->stationManager(station);
        if (!mgr) return;

        PackMLStateMachine sm;
        QString stateStr = sm.stateToString(mgr->getState());

        if (mgr->isExecuting()) {
            m_labelStatus->setText(QString("运行中 - %1").arg(stateStr));
            m_labelStatus->setStyleSheet("font-size:14px; font-weight:bold; padding:4px; background:#2068a0; color:white;");
            m_btnPause->setText("⏸ 暂停");
        } else if (mgr->isInSuspendMode()) {
            m_labelStatus->setText(QString("暂停 - %1").arg(stateStr));
            m_labelStatus->setStyleSheet("font-size:14px; font-weight:bold; padding:4px; background:#a08030; color:white;");
            m_btnPause->setText("▶ 继续");
        } else {
            m_labelStatus->setText(QString("就绪 - %1").arg(stateStr));
            m_labelStatus->setStyleSheet("font-size:14px; font-weight:bold; padding:4px; background:#505050; color:white;");
            m_btnPause->setText("⏸ 暂停");
        }
    }

    StationGroupExecutor* m_executor;
    QComboBox* m_comboStation;
    QLabel* m_labelFlowName;
    QLabel* m_labelStatus;
    QLabel* m_labelStepInfo;
    QProgressBar* m_progressBar;
    QPushButton* m_btnStart;
    QPushButton* m_btnPause;
    QPushButton* m_btnStop;
    QPushButton* m_btnAbort;
    QTimer* m_refreshTimer;
    QString m_currentStation;
};

#endif