#include "CylinderCtrlNodeModel.h"

QWidget *CylinderCtrlNodeModel::embeddedWidget()
{
    auto *widget = new QWidget;
    auto *layout = new QFormLayout(widget);

    _editPort = new QSpinBox;
    _editPort->setRange(0, 255);
    layout->addRow(QStringLiteral("Port"), _editPort);

    _editAction = new QComboBox;
    _editAction->addItem(QStringLiteral("Extend"));
    _editAction->addItem(QStringLiteral("Retract"));
    _editAction->addItem(QStringLiteral("Stop"));
    layout->addRow(QStringLiteral("Action"), _editAction);

    connect(_editPort, QOverload<int>::of(&QSpinBox::valueChanged), this, [this]() { emit dataUpdated(0); });
    connect(_editAction, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() { emit dataUpdated(0); });

    return widget;
}

QJsonObject CylinderCtrlNodeModel::save() const
{
    QJsonObject p;
    p["port"] = _editPort->value();
    p["action"] = _editAction->currentIndex();
    return p;
}

void CylinderCtrlNodeModel::restore(QJsonObject const &p)
{
    _editPort->setValue(p.value("port").toInt(0));
    _editAction->setCurrentIndex(p.value("action").toInt(0));
}
