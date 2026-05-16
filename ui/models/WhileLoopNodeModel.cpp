#include "WhileLoopNodeModel.h"

QWidget* WhileLoopNodeModel::embeddedWidget()
{
    if (!_widget) {
        QWidget* w = new QWidget();
        QFormLayout* layout = new QFormLayout(w);
        layout->setContentsMargins(4, 4, 4, 4);

        _editCondition = new QLineEdit();
        _editCondition->setPlaceholderText("e.g. IO[0] == 1");
        _editTimeout = new QDoubleSpinBox();
        _editTimeout->setRange(0, 60000);
        _editTimeout->setDecimals(1);
        _editTimeout->setValue(30);

        layout->addRow("Condition:", _editCondition);
        layout->addRow("Timeout(s):", _editTimeout);

        auto emitUpdate = [this]() { emit dataUpdated(0); };
        connect(_editCondition, &QLineEdit::textChanged, emitUpdate);
        connect(_editTimeout, QOverload<double>::of(&QDoubleSpinBox::valueChanged), emitUpdate);

        _widget = w;
    }
    return _widget;
}

QJsonObject WhileLoopNodeModel::save() const
{
    QJsonObject obj = NodeDataModel::save();
    obj["condition"] = _editCondition->text();
    obj["timeout"] = _editTimeout->value();
    return obj;
}

void WhileLoopNodeModel::restore(QJsonObject const &p)
{
    _editCondition->setText(p["condition"].toString());
    _editTimeout->setValue(p["timeout"].toDouble(30));
}
