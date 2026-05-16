#include "SensorWaitNodeModel.h"

QWidget *SensorWaitNodeModel::embeddedWidget()
{
    auto *widget = new QWidget;
    auto *layout = new QFormLayout(widget);

    _editPort = new QSpinBox;
    _editPort->setRange(0, 255);
    layout->addRow(QStringLiteral("Port"), _editPort);

    _editTimeout = new QDoubleSpinBox;
    _editTimeout->setRange(0.0, 60000.0);
    _editTimeout->setDecimals(1);
    _editTimeout->setValue(5.0);
    layout->addRow(QStringLiteral("Timeout(s)"), _editTimeout);

    connect(_editPort, QOverload<int>::of(&QSpinBox::valueChanged), this, [this]() { emit dataUpdated(0); });
    connect(_editTimeout, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this]() { emit dataUpdated(0); });

    return widget;
}

QJsonObject SensorWaitNodeModel::save() const
{
    QJsonObject p;
    p["port"] = _editPort->value();
    p["timeout"] = _editTimeout->value();
    return p;
}

void SensorWaitNodeModel::restore(QJsonObject const &p)
{
    _editPort->setValue(p.value("port").toInt(0));
    _editTimeout->setValue(p.value("timeout").toDouble(5.0));
}
