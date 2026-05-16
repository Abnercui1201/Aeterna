#include "StepQueueWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QFileDialog>
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QStackedWidget>
#include <QFormLayout>
#include <QGroupBox>

StepQueueWidget::StepQueueWidget(QWidget* parent)
    : QWidget(parent)
{
    m_manager = new StepSequenceManager(this);
    
    setupUI();
    
    connect(m_btnAdd, &QPushButton::clicked, this, &StepQueueWidget::onAddClicked);
    connect(m_btnRun, &QPushButton::clicked, this, &StepQueueWidget::onRunClicked);
    connect(m_btnStop, &QPushButton::clicked, this, &StepQueueWidget::onStopClicked);
    connect(m_btnSave, &QPushButton::clicked, this, &StepQueueWidget::onSaveClicked);
    connect(m_btnLoad, &QPushButton::clicked, this, &StepQueueWidget::onLoadClicked);
    
    connect(m_comboType, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &StepQueueWidget::updateInputFields);
    
    connect(m_manager, &StepSequenceManager::stepStarted, this, &StepQueueWidget::onStepStarted);
    connect(m_manager, &StepSequenceManager::stepFinished, this, &StepQueueWidget::onStepFinished);
    connect(m_manager, &StepSequenceManager::sequenceFinished, this, &StepQueueWidget::onSequenceFinished);
    
    updateInputFields();
}

void StepQueueWidget::setupUI()
{
    auto mainLayout = new QVBoxLayout(this);
    
    m_table = new QTableWidget(this);
    m_table->setColumnCount(8);
    m_table->setHorizontalHeaderLabels({"ID", "Type", "Coord/Axis", "Targets", "Velocity", "Delay(ms)", "ArcDir", "Radius"});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    mainLayout->addWidget(m_table);
    
    m_comboType = new QComboBox(this);
    m_comboType->addItem("Absolute Move", (int)StepType::AbsoluteMove);
    m_comboType->addItem("Relative Move", (int)StepType::RelativeMove);
    m_comboType->addItem("Line Interpolation", (int)StepType::LineInterpolation);
    m_comboType->addItem("Arc Interpolation", (int)StepType::ArcInterpolation);
    m_comboType->addItem("Wait", (int)StepType::Wait);
    
    m_comboAxis = new QComboBox(this);
    for(int i=0; i<8; ++i) m_comboAxis->addItem(QString("Axis %1").arg(i), i);
    
    m_comboCoord = new QComboBox(this);
    for(int i=0; i<4; ++i) m_comboCoord->addItem(QString("Coord %1").arg(i), i);
    
    m_editTarget = new QLineEdit("1000", this);
    m_editVel = new QLineEdit("5000", this);
    m_editDelay = new QLineEdit("0", this);
    m_editMultiAxis = new QLineEdit("0,1,2", this);
    m_editMultiTarget = new QLineEdit("1000,2000,3000", this);
    m_editArcRadius = new QLineEdit("500", this);
    
    m_comboArcDir = new QComboBox(this);
    m_comboArcDir->addItem("CW", 0);
    m_comboArcDir->addItem("CCW", 1);
    
    m_btnAdd = new QPushButton("Add Step", this);
    
    m_singleAxisWidget = new QWidget(this);
    auto singleLayout = new QFormLayout(m_singleAxisWidget);
    singleLayout->setContentsMargins(0, 0, 0, 0);
    singleLayout->addRow("Type:", m_comboType);
    singleLayout->addRow("Axis:", m_comboAxis);
    singleLayout->addRow("Target:", m_editTarget);
    singleLayout->addRow("Vel:", m_editVel);
    singleLayout->addRow("Delay:", m_editDelay);
    
    m_multiAxisWidget = new QWidget(this);
    auto multiLayout = new QFormLayout(m_multiAxisWidget);
    multiLayout->setContentsMargins(0, 0, 0, 0);
    multiLayout->addRow("Type:", m_comboType);
    multiLayout->addRow("Coord:", m_comboCoord);
    multiLayout->addRow("Axes (comma):", m_editMultiAxis);
    multiLayout->addRow("Targets (comma):", m_editMultiTarget);
    multiLayout->addRow("Vel:", m_editVel);
    multiLayout->addRow("Delay:", m_editDelay);
    
    m_arcWidget = new QWidget(this);
    auto arcLayout = new QFormLayout(m_arcWidget);
    arcLayout->setContentsMargins(0, 0, 0, 0);
    arcLayout->addRow("Type:", m_comboType);
    arcLayout->addRow("Coord:", m_comboCoord);
    arcLayout->addRow("Axes (comma):", m_editMultiAxis);
    arcLayout->addRow("Targets (comma):", m_editMultiTarget);
    arcLayout->addRow("Radius:", m_editArcRadius);
    arcLayout->addRow("Direction:", m_comboArcDir);
    arcLayout->addRow("Vel:", m_editVel);
    arcLayout->addRow("Delay:", m_editDelay);
    
    m_stackedWidget = new QStackedWidget(this);
    m_stackedWidget->addWidget(m_singleAxisWidget);
    m_stackedWidget->addWidget(m_multiAxisWidget);
    m_stackedWidget->addWidget(m_arcWidget);
    m_stackedWidget->addWidget(m_singleAxisWidget);
    m_stackedWidget->addWidget(m_singleAxisWidget);
    
    mainLayout->addWidget(m_stackedWidget);
    
    auto addLayout = new QHBoxLayout();
    addLayout->addStretch();
    addLayout->addWidget(m_btnAdd);
    mainLayout->addLayout(addLayout);
    
    auto controlLayout = new QHBoxLayout();
    m_btnRun = new QPushButton("Run Sequence", this);
    m_btnStop = new QPushButton("Stop", this);
    m_btnSave = new QPushButton("Save JSON", this);
    m_btnLoad = new QPushButton("Load JSON", this);
    m_btnRun->setStyleSheet("background-color: #4CAF50; color: white; font-weight: bold;");
    m_btnStop->setStyleSheet("background-color: #f44336; color: white; font-weight: bold;");
    
    m_lblStatus = new QLabel("Status: Idle", this);
    
    auto btnDelete = new QPushButton("Delete Selected", this);
    auto btnClear = new QPushButton("Clear All", this);
    
    connect(btnDelete, &QPushButton::clicked, this, &StepQueueWidget::onDeleteClicked);
    connect(btnClear, &QPushButton::clicked, this, &StepQueueWidget::onClearClicked);
    
    controlLayout->addWidget(m_btnRun);
    controlLayout->addWidget(m_btnStop);
    controlLayout->addWidget(btnDelete);
    controlLayout->addWidget(btnClear);
    controlLayout->addWidget(m_btnSave);
    controlLayout->addWidget(m_btnLoad);
    controlLayout->addStretch();
    controlLayout->addWidget(m_lblStatus);
    
    mainLayout->addLayout(controlLayout);
}

void StepQueueWidget::updateInputFields()
{
    int type = m_comboType->currentData().toInt();
    switch (type) {
        case (int)StepType::AbsoluteMove:
        case (int)StepType::RelativeMove:
            m_stackedWidget->setCurrentIndex(0);
            break;
        case (int)StepType::LineInterpolation:
            m_stackedWidget->setCurrentIndex(1);
            break;
        case (int)StepType::ArcInterpolation:
            m_stackedWidget->setCurrentIndex(2);
            break;
        case (int)StepType::Wait:
            m_stackedWidget->setCurrentIndex(3);
            break;
        default:
            m_stackedWidget->setCurrentIndex(0);
            break;
    }
}

void StepQueueWidget::onAddClicked()
{
    StepAction step;
    step.type = (StepType)m_comboType->currentData().toInt();
    
    if (step.type == StepType::AbsoluteMove || step.type == StepType::RelativeMove) {
        step.axis = m_comboAxis->currentData().toInt();
        step.target = m_editTarget->text().toDouble();
        step.velocity = m_editVel->text().toDouble();
        step.delayMs = m_editDelay->text().toInt();
    } else if (step.type == StepType::LineInterpolation) {
        step.coordSystem = m_comboCoord->currentData().toInt();
        step.velocity = m_editVel->text().toDouble();
        step.delayMs = m_editDelay->text().toInt();
        
        QString axisStr = m_editMultiAxis->text();
        QString targetStr = m_editMultiTarget->text();
        for (const QString& a : axisStr.split(',')) {
            step.multiAxis.append(a.trimmed().toInt());
        }
        for (const QString& t : targetStr.split(',')) {
            step.multiTarget.append(t.trimmed().toDouble());
        }
    } else if (step.type == StepType::ArcInterpolation) {
        step.coordSystem = m_comboCoord->currentData().toInt();
        step.velocity = m_editVel->text().toDouble();
        step.delayMs = m_editDelay->text().toInt();
        step.arcRadius = m_editArcRadius->text().toDouble();
        step.arcDir = m_comboArcDir->currentData().toInt();
        
        QString axisStr = m_editMultiAxis->text();
        QString targetStr = m_editMultiTarget->text();
        for (const QString& a : axisStr.split(',')) {
            step.multiAxis.append(a.trimmed().toInt());
        }
        for (const QString& t : targetStr.split(',')) {
            step.multiTarget.append(t.trimmed().toDouble());
        }
    } else if (step.type == StepType::Wait) {
        step.delayMs = m_editDelay->text().toInt();
    }
    
    int row = m_table->rowCount();
    m_table->insertRow(row);
    m_table->setItem(row, 0, new QTableWidgetItem(QString::number(row + 1)));
    m_table->setItem(row, 1, new QTableWidgetItem(m_comboType->currentText()));
    
    if (step.type == StepType::LineInterpolation || step.type == StepType::ArcInterpolation) {
        m_table->setItem(row, 2, new QTableWidgetItem(QString::number(step.coordSystem)));
        QStringList targets;
        for (double t : step.multiTarget) targets << QString::number(t);
        m_table->setItem(row, 3, new QTableWidgetItem(targets.join(", ")));
        m_table->setItem(row, 4, new QTableWidgetItem(QString::number(step.velocity)));
        m_table->setItem(row, 5, new QTableWidgetItem(QString::number(step.delayMs)));
        m_table->setItem(row, 6, new QTableWidgetItem(step.arcDir == 0 ? "CW" : "CCW"));
        m_table->setItem(row, 7, new QTableWidgetItem(QString::number(step.arcRadius)));
    } else {
        m_table->setItem(row, 2, new QTableWidgetItem(QString::number(step.axis)));
        m_table->setItem(row, 3, new QTableWidgetItem(QString::number(step.target)));
        m_table->setItem(row, 4, new QTableWidgetItem(QString::number(step.velocity)));
        m_table->setItem(row, 5, new QTableWidgetItem(QString::number(step.delayMs)));
        m_table->setItem(row, 6, new QTableWidgetItem(""));
        m_table->setItem(row, 7, new QTableWidgetItem(""));
    }
    
    m_manager->addStep(step);
}

void StepQueueWidget::onDeleteClicked()
{
    int row = m_table->currentRow();
    if (row >= 0) {
        m_table->removeRow(row);
    }
}

void StepQueueWidget::onClearClicked()
{
    m_table->setRowCount(0);
    m_manager->clearSteps();
}

void StepQueueWidget::onRunClicked()
{
    m_lblStatus->setText("Status: Running...");
    m_manager->start();
}

void StepQueueWidget::onStopClicked()
{
    m_manager->stop();
    m_lblStatus->setText("Status: Stopped");
    for(int i=0; i<m_table->rowCount(); ++i) {
        for(int j=0; j<m_table->columnCount(); ++j) {
            m_table->item(i, j)->setBackground(Qt::white);
        }
    }
}

void StepQueueWidget::onSaveClicked()
{
    QString filePath = QFileDialog::getSaveFileName(this, "Save Step Queue", "", "JSON Files (*.json)");
    if (filePath.isEmpty()) return;
    
    QJsonArray stepsArray;
    for (int i = 0; i < m_manager->currentStepIndex() >= 0 ? m_manager->currentStepIndex() + 1 : m_table->rowCount(); ++i) {
        if (i < m_table->rowCount()) {
            QTableWidgetItem* typeItem = m_table->item(i, 1);
            if (!typeItem) continue;
            
            StepAction step;
            QString typeText = typeItem->text();
            if (typeText == "Absolute Move") step.type = StepType::AbsoluteMove;
            else if (typeText == "Relative Move") step.type = StepType::RelativeMove;
            else if (typeText == "Line Interpolation") step.type = StepType::LineInterpolation;
            else if (typeText == "Arc Interpolation") step.type = StepType::ArcInterpolation;
            else if (typeText == "Wait") step.type = StepType::Wait;
            
            if (step.type == StepType::AbsoluteMove || step.type == StepType::RelativeMove) {
                step.axis = m_table->item(i, 2)->text().toInt();
                step.target = m_table->item(i, 3)->text().toDouble();
                step.velocity = m_table->item(i, 4)->text().toDouble();
                step.delayMs = m_table->item(i, 5)->text().toInt();
            } else if (step.type == StepType::LineInterpolation || step.type == StepType::ArcInterpolation) {
                step.coordSystem = m_table->item(i, 2)->text().toInt();
                step.velocity = m_table->item(i, 4)->text().toDouble();
                step.delayMs = m_table->item(i, 5)->text().toInt();
                step.arcDir = (m_table->item(i, 6)->text() == "CCW") ? 1 : 0;
                step.arcRadius = m_table->item(i, 7)->text().toDouble();
                
                QString targetsStr = m_table->item(i, 3)->text();
                for (const QString& t : targetsStr.split(',')) {
                    step.multiTarget.append(t.trimmed().toDouble());
                }
                for (int j = 0; j < step.multiTarget.size(); ++j) {
                    step.multiAxis.append(j);
                }
            } else if (step.type == StepType::Wait) {
                step.delayMs = m_table->item(i, 5)->text().toInt();
            }
            
            stepsArray.append(step.toJson());
        }
    }
    
    QJsonDocument doc(stepsArray);
    QFile file(filePath);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(doc.toJson());
        file.close();
        m_lblStatus->setText("Status: Saved");
    }
}

void StepQueueWidget::onLoadClicked()
{
    QString filePath = QFileDialog::getOpenFileName(this, "Load Step Queue", "", "JSON Files (*.json)");
    if (filePath.isEmpty()) return;
    
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) return;
    
    QByteArray data = file.readAll();
    file.close();
    
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isArray()) return;
    
    m_table->setRowCount(0);
    m_manager->clearSteps();
    
    QJsonArray stepsArray = doc.array();
    for (const QJsonValue& val : stepsArray) {
        StepAction step = StepAction::fromJson(val.toObject());
        
        int row = m_table->rowCount();
        m_table->insertRow(row);
        m_table->setItem(row, 0, new QTableWidgetItem(QString::number(row + 1)));
        
        QString typeText;
        switch (step.type) {
            case StepType::AbsoluteMove: typeText = "Absolute Move"; break;
            case StepType::RelativeMove: typeText = "Relative Move"; break;
            case StepType::LineInterpolation: typeText = "Line Interpolation"; break;
            case StepType::ArcInterpolation: typeText = "Arc Interpolation"; break;
            case StepType::Wait: typeText = "Wait"; break;
            default: typeText = "Unknown"; break;
        }
        m_table->setItem(row, 1, new QTableWidgetItem(typeText));
        
        if (step.type == StepType::LineInterpolation || step.type == StepType::ArcInterpolation) {
            m_table->setItem(row, 2, new QTableWidgetItem(QString::number(step.coordSystem)));
            QStringList targets;
            for (double t : step.multiTarget) targets << QString::number(t);
            m_table->setItem(row, 3, new QTableWidgetItem(targets.join(", ")));
            m_table->setItem(row, 4, new QTableWidgetItem(QString::number(step.velocity)));
            m_table->setItem(row, 5, new QTableWidgetItem(QString::number(step.delayMs)));
            m_table->setItem(row, 6, new QTableWidgetItem(step.arcDir == 0 ? "CW" : "CCW"));
            m_table->setItem(row, 7, new QTableWidgetItem(QString::number(step.arcRadius)));
        } else {
            m_table->setItem(row, 2, new QTableWidgetItem(QString::number(step.axis)));
            m_table->setItem(row, 3, new QTableWidgetItem(QString::number(step.target)));
            m_table->setItem(row, 4, new QTableWidgetItem(QString::number(step.velocity)));
            m_table->setItem(row, 5, new QTableWidgetItem(QString::number(step.delayMs)));
            m_table->setItem(row, 6, new QTableWidgetItem(""));
            m_table->setItem(row, 7, new QTableWidgetItem(""));
        }
        
        m_manager->addStep(step);
    }
    
    m_lblStatus->setText("Status: Loaded");
}

void StepQueueWidget::onStepStarted(int index, const StepAction& step)
{
    Q_UNUSED(step);
    if (index < m_table->rowCount()) {
        for(int j=0; j<m_table->columnCount(); ++j) {
            m_table->item(index, j)->setBackground(Qt::yellow);
        }
    }
}

void StepQueueWidget::onStepFinished(int index, const StepAction& step)
{
    Q_UNUSED(step);
    if (index < m_table->rowCount()) {
        for(int j=0; j<m_table->columnCount(); ++j) {
            m_table->item(index, j)->setBackground(Qt::green);
        }
    }
}

void StepQueueWidget::onSequenceFinished()
{
    m_lblStatus->setText("Status: Finished");
    QMessageBox::information(this, "Sequence", "All steps completed successfully.");
}
