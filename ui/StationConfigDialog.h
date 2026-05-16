#ifndef STATIONCONFIGDIALOG_H
#define STATIONCONFIGDIALOG_H

#include <QDialog>
#include <QTableWidget>
#include <QHeaderView>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLineEdit>
#include <QLabel>
#include <QSpinBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QTabWidget>
#include <QMessageBox>
#include "core/StationDef.h"

class StationConfigDialog : public QDialog {
    Q_OBJECT
public:
    explicit StationConfigDialog(const StationDef& def, QWidget* parent = nullptr)
        : QDialog(parent), m_stationDef(def) {
        setWindowTitle("工位配置 - " + def.name);
        setMinimumSize(600, 500);
        setupUI();
        loadData();
    }

    StationDef result() const { return m_stationDef; }

private:
    void setupUI() {
        QVBoxLayout* mainLayout = new QVBoxLayout(this);

        QFormLayout* formLayout = new QFormLayout();
        m_editName = new QLineEdit(m_stationDef.name);
        formLayout->addRow("工位名称:", m_editName);
        mainLayout->addLayout(formLayout);

        QTabWidget* tabs = new QTabWidget();

        QWidget* paramTab = new QWidget();
        QVBoxLayout* paramLayout = new QVBoxLayout(paramTab);

        QHBoxLayout* btnLayout = new QHBoxLayout();
        QPushButton* btnAddParam = new QPushButton("添加参数");
        QPushButton* btnDelParam = new QPushButton("删除参数");
        btnLayout->addWidget(btnAddParam);
        btnLayout->addWidget(btnDelParam);
        btnLayout->addStretch();
        paramLayout->addLayout(btnLayout);

        m_paramTable = new QTableWidget(0, 4);
        m_paramTable->setHorizontalHeaderLabels({"参数名", "数据类型", "默认值", "单位"});
        m_paramTable->horizontalHeader()->setStretchLastSection(true);
        m_paramTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
        m_paramTable->setSelectionBehavior(QAbstractItemView::SelectRows);
        m_paramTable->verticalHeader()->setVisible(false);
        paramLayout->addWidget(m_paramTable);
        tabs->addTab(paramTab, "参数");

        connect(btnAddParam, &QPushButton::clicked, this, [this]() {
            int row = m_paramTable->rowCount();
            m_paramTable->insertRow(row);
            m_paramTable->setItem(row, 0, new QTableWidgetItem("newParam"));
            m_paramTable->setItem(row, 1, new QTableWidgetItem("double"));
            m_paramTable->setItem(row, 2, new QTableWidgetItem("0"));
            m_paramTable->setItem(row, 3, new QTableWidgetItem(""));
        });

        connect(btnDelParam, &QPushButton::clicked, this, [this]() {
            int row = m_paramTable->currentRow();
            if (row >= 0) m_paramTable->removeRow(row);
        });

        QWidget* inputTab = new QWidget();
        QVBoxLayout* inputLayout = new QVBoxLayout(inputTab);

        QHBoxLayout* inputBtnLayout = new QHBoxLayout();
        QPushButton* btnAddInput = new QPushButton("添加输入");
        QPushButton* btnDelInput = new QPushButton("删除输入");
        inputBtnLayout->addWidget(btnAddInput);
        inputBtnLayout->addWidget(btnDelInput);
        inputBtnLayout->addStretch();
        inputLayout->addLayout(inputBtnLayout);

        m_inputTable = new QTableWidget(0, 3);
        m_inputTable->setHorizontalHeaderLabels({"名称", "来源工位", "来源输出"});
        m_inputTable->horizontalHeader()->setStretchLastSection(true);
        m_inputTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
        m_inputTable->setSelectionBehavior(QAbstractItemView::SelectRows);
        m_inputTable->verticalHeader()->setVisible(false);
        inputLayout->addWidget(m_inputTable);
        tabs->addTab(inputTab, "输入");

        connect(btnAddInput, &QPushButton::clicked, this, [this]() {
            int row = m_inputTable->rowCount();
            m_inputTable->insertRow(row);
            m_inputTable->setItem(row, 0, new QTableWidgetItem("newInput"));
            m_inputTable->setItem(row, 1, new QTableWidgetItem(""));
            m_inputTable->setItem(row, 2, new QTableWidgetItem(""));
        });
        connect(btnDelInput, &QPushButton::clicked, this, [this]() {
            int row = m_inputTable->currentRow();
            if (row >= 0) m_inputTable->removeRow(row);
        });

        QWidget* outputTab = new QWidget();
        QVBoxLayout* outputLayout = new QVBoxLayout(outputTab);

        QHBoxLayout* outputBtnLayout = new QHBoxLayout();
        QPushButton* btnAddOutput = new QPushButton("添加输出");
        QPushButton* btnDelOutput = new QPushButton("删除输出");
        outputBtnLayout->addWidget(btnAddOutput);
        outputBtnLayout->addWidget(btnDelOutput);
        outputBtnLayout->addStretch();
        outputLayout->addLayout(outputBtnLayout);

        m_outputTable = new QTableWidget(0, 2);
        m_outputTable->setHorizontalHeaderLabels({"名称", "数据类型"});
        m_outputTable->horizontalHeader()->setStretchLastSection(true);
        m_outputTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
        m_outputTable->setSelectionBehavior(QAbstractItemView::SelectRows);
        m_outputTable->verticalHeader()->setVisible(false);
        outputLayout->addWidget(m_outputTable);
        tabs->addTab(outputTab, "输出");

        connect(btnAddOutput, &QPushButton::clicked, this, [this]() {
            int row = m_outputTable->rowCount();
            m_outputTable->insertRow(row);
            m_outputTable->setItem(row, 0, new QTableWidgetItem("newOutput"));
            m_outputTable->setItem(row, 1, new QTableWidgetItem("double"));
        });
        connect(btnDelOutput, &QPushButton::clicked, this, [this]() {
            int row = m_outputTable->currentRow();
            if (row >= 0) m_outputTable->removeRow(row);
        });

        QWidget* axisTab = new QWidget();
        QVBoxLayout* axisLayout = new QVBoxLayout(axisTab);
        QFormLayout* axisForm = new QFormLayout();
        m_spinAxes = new QSpinBox();
        m_spinAxes->setRange(0, 16);
        m_spinAxes->setValue(m_stationDef.axes.size());
        m_spinAxes->setPrefix("轴数: ");
        axisForm->addRow("轴数量:", m_spinAxes);
        axisLayout->addLayout(axisForm);
        axisLayout->addStretch();
        tabs->addTab(axisTab, "轴配置");

        mainLayout->addWidget(tabs);

        QDialogButtonBox* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        connect(buttonBox, &QDialogButtonBox::accepted, this, &StationConfigDialog::onAccept);
        connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
        mainLayout->addWidget(buttonBox);
    }

    void loadData() {
        m_paramTable->setRowCount(0);
        for (const auto& param : m_stationDef.parameters) {
            int row = m_paramTable->rowCount();
            m_paramTable->insertRow(row);
            m_paramTable->setItem(row, 0, new QTableWidgetItem(param.name));
            m_paramTable->setItem(row, 1, new QTableWidgetItem(param.dataType));
            m_paramTable->setItem(row, 2, new QTableWidgetItem(param.defaultValue));
            m_paramTable->setItem(row, 3, new QTableWidgetItem(param.unit));
        }

        m_inputTable->setRowCount(0);
        for (const auto& input : m_stationDef.statusInputs) {
            int row = m_inputTable->rowCount();
            m_inputTable->insertRow(row);
            m_inputTable->setItem(row, 0, new QTableWidgetItem(input.name));
            m_inputTable->setItem(row, 1, new QTableWidgetItem(input.sourceStation));
            m_inputTable->setItem(row, 2, new QTableWidgetItem(input.sourceOutput));
        }

        m_outputTable->setRowCount(0);
        for (const auto& output : m_stationDef.statusOutputs) {
            int row = m_outputTable->rowCount();
            m_outputTable->insertRow(row);
            m_outputTable->setItem(row, 0, new QTableWidgetItem(output.name));
            m_outputTable->setItem(row, 1, new QTableWidgetItem(output.dataType));
        }
    }

    void onAccept() {
        m_stationDef.name = m_editName->text().trimmed();
        if (m_stationDef.name.isEmpty()) {
            QMessageBox::warning(this, "错误", "工位名称不能为空");
            return;
        }

        m_stationDef.parameters.clear();
        for (int row = 0; row < m_paramTable->rowCount(); row++) {
            StationParamDef param;
            param.name = cellText(m_paramTable, row, 0);
            param.dataType = cellText(m_paramTable, row, 1);
            param.defaultValue = cellText(m_paramTable, row, 2);
            param.unit = cellText(m_paramTable, row, 3);
            if (!param.name.isEmpty()) m_stationDef.parameters.append(param);
        }

        m_stationDef.statusInputs.clear();
        for (int row = 0; row < m_inputTable->rowCount(); row++) {
            StationInputDef input;
            input.name = cellText(m_inputTable, row, 0);
            input.sourceStation = cellText(m_inputTable, row, 1);
            input.sourceOutput = cellText(m_inputTable, row, 2);
            if (!input.name.isEmpty()) m_stationDef.statusInputs.append(input);
        }

        m_stationDef.statusOutputs.clear();
        for (int row = 0; row < m_outputTable->rowCount(); row++) {
            StationOutputDef output;
            output.name = cellText(m_outputTable, row, 0);
            output.dataType = cellText(m_outputTable, row, 1);
            if (!output.name.isEmpty()) m_stationDef.statusOutputs.append(output);
        }

        m_stationDef.axes.clear();
        int numAxes = m_spinAxes->value();
        for (int i = 0; i < numAxes; i++) {
            m_stationDef.axes.append(i);
        }

        accept();
    }

    QString cellText(QTableWidget* table, int row, int col) const {
        QTableWidgetItem* item = table->item(row, col);
        return item ? item->text().trimmed() : QString();
    }

    StationDef m_stationDef;
    QLineEdit* m_editName;
    QTableWidget* m_paramTable;
    QTableWidget* m_inputTable;
    QTableWidget* m_outputTable;
    QSpinBox* m_spinAxes;
};

#endif