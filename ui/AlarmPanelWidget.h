#ifndef ALARMPANELWIDGET_H
#define ALARMPANELWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QTimer>
#include <QDateTime>
#include "core/AlarmDefs.h"
#include "core/AlarmManager.h"

class AlarmPanelWidget : public QWidget {
    Q_OBJECT
public:
    explicit AlarmPanelWidget(AlarmManager* alarmMgr, QWidget* parent = nullptr)
        : QWidget(parent), m_alarmMgr(alarmMgr) {
        setupUI();

        m_refreshTimer = new QTimer(this);
        m_refreshTimer->setInterval(200);
        connect(m_refreshTimer, &QTimer::timeout, this, &AlarmPanelWidget::refresh);
        m_refreshTimer->start();

        connect(m_alarmMgr, &AlarmManager::alarmRaised, this, [this]() { refresh(); });
        connect(m_alarmMgr, &AlarmManager::alarmCleared, this, [this]() { refresh(); });
    }

private:
    void setupUI() {
        QVBoxLayout* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);

        QHBoxLayout* headerLayout = new QHBoxLayout();
        m_statusLabel = new QLabel("告警: 0 活跃");
        m_statusLabel->setStyleSheet("font-weight:bold; font-size:12px; padding:4px;");
        headerLayout->addWidget(m_statusLabel);
        headerLayout->addStretch();

        QPushButton* btnAck = new QPushButton("确认选中");
        QPushButton* btnClear = new QPushButton("清除选中");
        headerLayout->addWidget(btnAck);
        headerLayout->addWidget(btnClear);
        layout->addLayout(headerLayout);

        m_table = new QTableWidget(0, 7, this);
        m_table->setHorizontalHeaderLabels({"ID", "等级", "代码", "工位", "消息", "状态", "时间"});
        m_table->horizontalHeader()->setStretchLastSection(true);
        m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
        m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
        m_table->setSelectionMode(QAbstractItemView::SingleSelection);
        m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        m_table->setAlternatingRowColors(true);
        m_table->verticalHeader()->setVisible(false);
        m_table->setColumnWidth(0, 60);
        m_table->setColumnWidth(1, 60);
        m_table->setColumnWidth(2, 50);
        m_table->setColumnWidth(3, 80);
        m_table->setColumnWidth(5, 80);
        m_table->setColumnWidth(6, 160);
        layout->addWidget(m_table);

        connect(btnAck, &QPushButton::clicked, this, [this]() {
            int row = m_table->currentRow();
            if (row >= 0) {
                QTableWidgetItem* idItem = m_table->item(row, 0);
                if (idItem) {
                    int64_t id = idItem->text().toLongLong();
                    m_alarmMgr->acknowledge(id, "Operator");
                    refresh();
                }
            }
        });

        connect(btnClear, &QPushButton::clicked, this, [this]() {
            int row = m_table->currentRow();
            if (row >= 0) {
                QTableWidgetItem* idItem = m_table->item(row, 0);
                if (idItem) {
                    int64_t id = idItem->text().toLongLong();
                    m_alarmMgr->clearAlarm(id);
                    refresh();
                }
            }
        });
    }

    void refresh() {
        QList<AlarmRecord> active = m_alarmMgr->activeAlarms();
        m_table->setRowCount(0);

        int activeCount = 0;
        for (const auto& record : active) {
            int row = m_table->rowCount();
            m_table->insertRow(row);

            m_table->setItem(row, 0, new QTableWidgetItem(QString::number(record.id)));
            m_table->setItem(row, 1, new QTableWidgetItem(levelString(record.level)));
            m_table->setItem(row, 2, new QTableWidgetItem(QString::number(record.code)));
            m_table->setItem(row, 3, new QTableWidgetItem(record.station));
            m_table->setItem(row, 4, new QTableWidgetItem(record.message));

            QString stateStr;
            QColor bgColor;
            if (record.state == AlarmState::Active) {
                stateStr = "活跃";
                bgColor = QColor(200, 80, 80);
                activeCount++;
            } else if (record.state == AlarmState::Acknowledged) {
                stateStr = "已确认";
                bgColor = QColor(200, 150, 50);
                activeCount++;
            } else {
                stateStr = "已清除";
                bgColor = QColor(100, 100, 100);
            }

            QTableWidgetItem* stateItem = new QTableWidgetItem(stateStr);
            stateItem->setBackground(bgColor);
            m_table->setItem(row, 5, stateItem);

            m_table->setItem(row, 6, new QTableWidgetItem(
                QDateTime::fromMSecsSinceEpoch(record.raisedAt).toString("MM-dd hh:mm:ss")));

            if (record.level == AlarmLevel::AlarmStop) {
                for (int col = 0; col < 7; col++) {
                    if (m_table->item(row, col)) {
                        m_table->item(row, col)->setBackground(QColor(220, 50, 50));
                        m_table->item(row, col)->setForeground(QColor(255, 255, 255));
                    }
                }
            }
        }

        m_statusLabel->setText(QString("告警: %1 活跃").arg(activeCount));
        if (activeCount > 0 && m_alarmMgr->hasActiveStopAlarm()) {
            m_statusLabel->setStyleSheet("font-weight:bold; font-size:12px; padding:4px; background:#c83030; color:white;");
        } else if (activeCount > 0) {
            m_statusLabel->setStyleSheet("font-weight:bold; font-size:12px; padding:4px; background:#c88030;");
        } else {
            m_statusLabel->setStyleSheet("font-weight:bold; font-size:12px; padding:4px; background:#308040; color:white;");
        }
    }

    QString levelString(AlarmLevel level) {
        switch (level) {
            case AlarmLevel::Notice: return "通知";
            case AlarmLevel::Warning: return "警告";
            case AlarmLevel::AlarmNoStop: return "报警";
            case AlarmLevel::AlarmStop: return "停机";
            default: return "未知";
        }
    }

    AlarmManager* m_alarmMgr;
    QTableWidget* m_table;
    QLabel* m_statusLabel;
    QTimer* m_refreshTimer;
};

#endif