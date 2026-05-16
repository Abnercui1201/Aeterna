#include "CallStationNodeModel.h"

QWidget* CallStationNodeModel::embeddedWidget()
{
    if (!_widget) {
        QWidget* w = new QWidget();
        QFormLayout* layout = new QFormLayout(w);
        layout->setContentsMargins(4, 4, 4, 4);

        _editStationName = new QLineEdit();
        _editStationName->setPlaceholderText("Station Name");

        layout->addRow("Station:", _editStationName);

        connect(_editStationName, &QLineEdit::textChanged,
                [this]() { emit dataUpdated(0); });

        _widget = w;
    }
    return _widget;
}

QJsonObject CallStationNodeModel::save() const
{
    QJsonObject obj = NodeDataModel::save();
    obj["stationName"] = _editStationName->text();
    return obj;
}

void CallStationNodeModel::restore(QJsonObject const &p)
{
    _editStationName->setText(p["stationName"].toString());
}
