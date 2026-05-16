#ifndef STATIONDASHBOARDWIDGET_H
#define STATIONDASHBOARDWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QTimer>
#include "core/StationGroupExecutor.h"
#include "core/StationStateManager.h"
#include "core/PackMLStateMachine.h"
#include "core/FlowExecutor.h"

class StationDashboardWidget : public QWidget {
    Q_OBJECT
public:
    explicit StationDashboardWidget(StationGroupExecutor* executor, QWidget* parent = nullptr)
        : QWidget(parent), m_executor(executor) {
        setupUI();

        m_refreshTimer = new QTimer(this);
        m_refreshTimer->setInterval(200);
        connect(m_refreshTimer, &QTimer::timeout, this, &StationDashboardWidget::refresh);
        m_refreshTimer->start();

        connect(m_executor, &StationGroupExecutor::stationStateChanged,
                this, [this](const QString&, int, int) { refresh(); });
    }

private:
    void setupUI() {
        QVBoxLayout* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);

        QHBoxLayout* btnLayout = new QHBoxLayout();
        QPushButton* btnStartAll = new QPushButton("全部启动");
        QPushButton* btnStopAll = new QPushButton("全部停止");
        QPushButton* btnAbortAll = new QPushButton("紧急停止");
        btnAbortAll->setStyleSheet("QPushButton{background:#c83030;color:white;font-weight:bold;}");
        btnLayout->addWidget(btnStartAll);
        btnLayout->addWidget(btnStopAll);
        btnLayout->addWidget(btnAbortAll);
        btnLayout->addStretch();
        layout->addLayout(btnLayout);

        m_table = new QTableWidget(0, 7, this);
        m_table->setHorizontalHeaderLabels({"工位", "状态", "当前流程", "当前步骤", "轴就绪", "使能", "告警"});
        m_table->horizontalHeader()->setStretchLastSection(true);
        m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
        m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
        m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
        m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
        m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        m_table->setAlternatingRowColors(true);
        m_table->verticalHeader()->setVisible(false);
        layout->addWidget(m_table);

        connect(btnStartAll, &QPushButton::clicked, m_executor, &StationGroupExecutor::startAll);
        connect(btnStopAll, &QPushButton::clicked, m_executor, &StationGroupExecutor::stopAll);
        connect(btnAbortAll, &QPushButton::clicked, m_executor, &StationGroupExecutor::abortAll);

        connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int row, int) {
            if (row >= 0 && row < m_stationNames.size()) {
                QString name = m_stationNames[row];
                StationStateManager* mgr = m_executor->stationManager(name);
                if (mgr) {
                    if (mgr->getState() == PackMLState::Idle) {
                        FlowExecutor* fe = m_executor->flowExecutor(name);
                        if (fe) fe->start();
                    } else if (mgr->isExecuting()) {
                        FlowExecutor* fe = m_executor->flowExecutor(name);
                        if (fe) fe->requestStop();
                    }
                }
            }
        });
    }

    void refresh() {
        m_stationNames = m_executor->stationNames();
        m_table->setRowCount(m_stationNames.size());

        for (int i = 0; i < m_stationNames.size(); i++) {
            const QString& name = m_stationNames[i];
            StationStateManager* mgr = m_executor->stationManager(name);
            if (!mgr) continue;

            StationStatus status = mgr->status();

            m_table->setItem(i, 0, new QTableWidgetItem(name));

            PackMLStateMachine sm;
            QTableWidgetItem* stateItem = new QTableWidgetItem(sm.stateToString(status.state));
            QColor bgColor;
            switch (status.state) {
                case PackMLState::Execute: bgColor = QColor(40, 140, 40); break;
                case PackMLState::Starting:
                case PackMLState::Completing: bgColor = QColor(140, 140, 40); break;
                case PackMLState::Stopped: bgColor = QColor(140, 80, 40); break;
                case PackMLState::Aborted: bgColor = QColor(180, 40, 40); break;
                case PackMLState::Suspended: bgColor = QColor(60, 60, 160); break;
                default: bgColor = QColor(80, 80, 80); break;
            }
            stateItem->setBackground(bgColor);
            stateItem->setForeground(QColor(255, 255, 255));
            m_table->setItem(i, 1, stateItem);

            m_table->setItem(i, 2, new QTableWidgetItem(status.currentFlowName));

            QString stepStr = status.executingNodeIndex >= 0
                ? QString("步骤 %1").arg(status.executingNodeIndex + 1) : "-";
            m_table->setItem(i, 3, new QTableWidgetItem(stepStr));

            QTableWidgetItem* axisItem = new QTableWidgetItem(status.axisReady ? "✓" : "✗");
            axisItem->setForeground(status.axisReady ? QColor(80, 200, 80) : QColor(200, 80, 80));
            m_table->setItem(i, 4, axisItem);

            QTableWidgetItem* enableItem = new QTableWidgetItem(status.enabled ? "✓" : "✗");
            enableItem->setForeground(status.enabled ? QColor(80, 200, 80) : QColor(200, 80, 80));
            m_table->setItem(i, 5, enableItem);

            QString alarmStr = status.alarmCode != 0 ? QString("E%1").arg(status.alarmCode) : "-";
            QTableWidgetItem* alarmItem = new QTableWidgetItem(alarmStr);
            if (status.alarmCode != 0) {
                alarmItem->setBackground(QColor(200, 50, 50));
                alarmItem->setForeground(QColor(255, 255, 255));
            }
            m_table->setItem(i, 6, alarmItem);
        }
    }

    StationGroupExecutor* m_executor;
    QTableWidget* m_table;
    QTimer* m_refreshTimer;
    QStringList m_stationNames;
};

#endif