#include "MoveAbsNodeModel.h"

QWidget* MoveAbsNodeModel::embeddedWidget()
{
    if (!_widget) {
        QWidget* w = new QWidget();
        QFormLayout* layout = new QFormLayout(w);
        layout->setContentsMargins(4, 4, 4, 4);

        _editAxis = new QSpinBox();
        _editAxis->setRange(0, 15);
        _editAxis->setValue(0);
        _editTargetPos = new QDoubleSpinBox();
        _editTargetPos->setRange(-99999, 99999);
        _editTargetPos->setDecimals(3);
        _editTargetPos->setValue(100);
        _editVelocity = new QDoubleSpinBox();
        _editVelocity->setRange(0.1, 99999);
        _editVelocity->setDecimals(1);
        _editVelocity->setValue(100);

        layout->addRow("Axis:", _editAxis);
        layout->addRow("Target:", _editTargetPos);
        layout->addRow("Vel:", _editVelocity);

        auto emitUpdate = [this]() { emit dataUpdated(0); };
        connect(_editAxis, QOverload<int>::of(&QSpinBox::valueChanged), emitUpdate);
        connect(_editTargetPos, QOverload<double>::of(&QDoubleSpinBox::valueChanged), emitUpdate);
        connect(_editVelocity, QOverload<double>::of(&QDoubleSpinBox::valueChanged), emitUpdate);

        _widget = w;
    }
    return _widget;
}

QJsonObject MoveAbsNodeModel::save() const
{
    QJsonObject obj = NodeDataModel::save();
    obj["axis"] = _editAxis->value();
    obj["target"] = _editTargetPos->value();
    obj["velocity"] = _editVelocity->value();
    return obj;
}

void MoveAbsNodeModel::restore(QJsonObject const &p)
{
    _editAxis->setValue(p["axis"].toInt(0));
    _editTargetPos->setValue(p["target"].toDouble(100));
    _editVelocity->setValue(p["velocity"].toDouble(100));
}
