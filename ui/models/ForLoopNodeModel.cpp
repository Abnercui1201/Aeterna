#include "ForLoopNodeModel.h"

QWidget* ForLoopNodeModel::embeddedWidget()
{
    if (!_widget) {
        QWidget* w = new QWidget();
        QFormLayout* layout = new QFormLayout(w);
        layout->setContentsMargins(4, 4, 4, 4);

        _editStart = new QSpinBox();
        _editStart->setRange(0, 99999);
        _editStart->setValue(0);
        _editEnd = new QSpinBox();
        _editEnd->setRange(0, 99999);
        _editEnd->setValue(10);
        _editStep = new QSpinBox();
        _editStep->setRange(1, 99999);
        _editStep->setValue(1);

        layout->addRow("Start:", _editStart);
        layout->addRow("End:", _editEnd);
        layout->addRow("Step:", _editStep);

        auto emitUpdate = [this]() { emit dataUpdated(0); };
        connect(_editStart, QOverload<int>::of(&QSpinBox::valueChanged), emitUpdate);
        connect(_editEnd, QOverload<int>::of(&QSpinBox::valueChanged), emitUpdate);
        connect(_editStep, QOverload<int>::of(&QSpinBox::valueChanged), emitUpdate);

        _widget = w;
    }
    return _widget;
}

QJsonObject ForLoopNodeModel::save() const
{
    QJsonObject obj = NodeDataModel::save();
    obj["start"] = _editStart->value();
    obj["end"] = _editEnd->value();
    obj["step"] = _editStep->value();
    return obj;
}

void ForLoopNodeModel::restore(QJsonObject const &p)
{
    _editStart->setValue(p["start"].toInt(0));
    _editEnd->setValue(p["end"].toInt(10));
    _editStep->setValue(p["step"].toInt(1));
}
