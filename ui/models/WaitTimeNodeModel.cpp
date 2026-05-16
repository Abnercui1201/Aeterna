#include "WaitTimeNodeModel.h"

QWidget* WaitTimeNodeModel::embeddedWidget()
{
    if (!_widget) {
        QWidget* w = new QWidget();
        QFormLayout* layout = new QFormLayout(w);
        layout->setContentsMargins(4, 4, 4, 4);

        _editDelay = new QDoubleSpinBox();
        _editDelay->setRange(0, 60000);
        _editDelay->setDecimals(1);
        _editDelay->setValue(1);

        layout->addRow("Delay(s):", _editDelay);

        connect(_editDelay, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
                [this]() { emit dataUpdated(0); });

        _widget = w;
    }
    return _widget;
}

QJsonObject WaitTimeNodeModel::save() const
{
    QJsonObject obj = NodeDataModel::save();
    obj["delay"] = _editDelay->value();
    return obj;
}

void WaitTimeNodeModel::restore(QJsonObject const &p)
{
    _editDelay->setValue(p["delay"].toDouble(1));
}
