#include "HomingNodeModel.h"

QWidget *HomingNodeModel::embeddedWidget()
{
    auto *widget = new QWidget;
    auto *layout = new QFormLayout(widget);

    _editAxis = new QSpinBox;
    _editAxis->setRange(0, 15);
    layout->addRow(QStringLiteral("Axis"), _editAxis);

    _editMode = new QSpinBox;
    _editMode->setRange(0, 10);
    _editMode->setValue(1);
    layout->addRow(QStringLiteral("Mode"), _editMode);

    _editLowSpeed = new QDoubleSpinBox;
    _editLowSpeed->setRange(0.1, 99999.0);
    _editLowSpeed->setValue(10.0);
    layout->addRow(QStringLiteral("LowSpeed"), _editLowSpeed);

    _editHighSpeed = new QDoubleSpinBox;
    _editHighSpeed->setRange(0.1, 99999.0);
    _editHighSpeed->setValue(50.0);
    layout->addRow(QStringLiteral("HighSpeed"), _editHighSpeed);

    _editAccel = new QDoubleSpinBox;
    _editAccel->setRange(0.1, 99999.0);
    _editAccel->setValue(100.0);
    layout->addRow(QStringLiteral("Accel"), _editAccel);

    connect(_editAxis, QOverload<int>::of(&QSpinBox::valueChanged), this, [this]() { emit dataUpdated(0); });
    connect(_editMode, QOverload<int>::of(&QSpinBox::valueChanged), this, [this]() { emit dataUpdated(0); });
    connect(_editLowSpeed, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this]() { emit dataUpdated(0); });
    connect(_editHighSpeed, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this]() { emit dataUpdated(0); });
    connect(_editAccel, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this]() { emit dataUpdated(0); });

    return widget;
}

QJsonObject HomingNodeModel::save() const
{
    QJsonObject p;
    p["axis"] = _editAxis->value();
    p["mode"] = _editMode->value();
    p["lowSpeed"] = _editLowSpeed->value();
    p["highSpeed"] = _editHighSpeed->value();
    p["accel"] = _editAccel->value();
    return p;
}

void HomingNodeModel::restore(QJsonObject const &p)
{
    _editAxis->setValue(p.value("axis").toInt(0));
    _editMode->setValue(p.value("mode").toInt(1));
    _editLowSpeed->setValue(p.value("lowSpeed").toDouble(10.0));
    _editHighSpeed->setValue(p.value("highSpeed").toDouble(50.0));
    _editAccel->setValue(p.value("accel").toDouble(100.0));
}
