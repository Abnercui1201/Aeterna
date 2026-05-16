#include "JogNodeModel.h"

QWidget* JogNodeModel::embeddedWidget()
{
    if (!_widget) {
        QWidget* w = new QWidget();
        QFormLayout* layout = new QFormLayout(w);
        layout->setContentsMargins(4, 4, 4, 4);

        _editAxis = new QSpinBox();
        _editAxis->setRange(0, 15);
        _editAxis->setValue(0);
        _editDirection = new QComboBox();
        _editDirection->addItems({"+", "-"});
        _editVelocity = new QDoubleSpinBox();
        _editVelocity->setRange(0.1, 99999);
        _editVelocity->setDecimals(1);
        _editVelocity->setValue(50);

        layout->addRow("Axis:", _editAxis);
        layout->addRow("Dir:", _editDirection);
        layout->addRow("Vel:", _editVelocity);

        auto emitUpdate = [this]() { emit dataUpdated(0); };
        connect(_editAxis, QOverload<int>::of(&QSpinBox::valueChanged), emitUpdate);
        connect(_editDirection, QOverload<int>::of(&QComboBox::currentIndexChanged), emitUpdate);
        connect(_editVelocity, QOverload<double>::of(&QDoubleSpinBox::valueChanged), emitUpdate);

        _widget = w;
    }
    return _widget;
}

QJsonObject JogNodeModel::save() const
{
    QJsonObject obj = NodeDataModel::save();
    obj["axis"] = _editAxis->value();
    obj["direction"] = _editDirection->currentIndex();
    obj["velocity"] = _editVelocity->value();
    return obj;
}

void JogNodeModel::restore(QJsonObject const &p)
{
    _editAxis->setValue(p["axis"].toInt(0));
    _editDirection->setCurrentIndex(p["direction"].toInt(0));
    _editVelocity->setValue(p["velocity"].toDouble(50));
}
