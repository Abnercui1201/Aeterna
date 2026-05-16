#include "FlowBaseNodeModel.h"

QWidget* FlowBaseNodeModel::buildParamsWidget()
{
    QWidget* w = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(w);
    layout->setContentsMargins(4, 4, 4, 4);
    QLabel* placeholder = new QLabel(caption());
    placeholder->setStyleSheet("color:#888; font-size:10px;");
    layout->addWidget(placeholder);
    return w;
}

QWidget* FlowBaseNodeModel::embeddedWidget()
{
    if (!_widget) {
        _widget = buildParamsWidget();
    }
    return _widget;
}

QJsonObject FlowBaseNodeModel::save() const
{
    return NodeDataModel::save();
}

void FlowBaseNodeModel::restore(QJsonObject const &p)
{
    Q_UNUSED(p);
}
