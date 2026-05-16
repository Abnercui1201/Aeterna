#include "IOOutputNodeModel.h"

QWidget *IOOutputNodeModel::embeddedWidget()
{
    auto *widget = new QWidget;
    auto *layout = new QFormLayout(widget);

    _editPort = new QSpinBox;
    _editPort->setRange(0, 255);
    layout->addRow(QStringLiteral("Port"), _editPort);

    _editValue = new QComboBox;
    _editValue->addItem(QStringLiteral("OFF (0)"));
    _editValue->addItem(QStringLiteral("ON (1)"));
    layout->addRow(QStringLiteral("Value"), _editValue);

    connect(_editPort, QOverload<int>::of(&QSpinBox::valueChanged), this, [this]() { emit dataUpdated(0); });
    connect(_editValue, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() { emit dataUpdated(0); });

    return widget;
}

QJsonObject IOOutputNodeModel::save() const
{
    QJsonObject p;
    p["port"] = _editPort->value();
    p["value"] = _editValue->currentIndex();
    return p;
}

void IOOutputNodeModel::restore(QJsonObject const &p)
{
    _editPort->setValue(p.value("port").toInt(0));
    _editValue->setCurrentIndex(p.value("value").toInt(0));
}
