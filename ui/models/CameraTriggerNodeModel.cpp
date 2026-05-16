#include "CameraTriggerNodeModel.h"

QWidget *CameraTriggerNodeModel::embeddedWidget()
{
    auto *widget = new QWidget;
    auto *layout = new QFormLayout(widget);

    _editExposure = new QDoubleSpinBox;
    _editExposure->setRange(0.1, 10000.0);
    _editExposure->setDecimals(1);
    _editExposure->setValue(10.0);
    layout->addRow(QStringLiteral("Exp(ms)"), _editExposure);

    _editSavePath = new QLineEdit;
    _editSavePath->setPlaceholderText(QStringLiteral("save path"));
    layout->addRow(QStringLiteral("Path"), _editSavePath);

    connect(_editExposure, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this]() { emit dataUpdated(0); });
    connect(_editSavePath, &QLineEdit::textChanged, this, [this]() { emit dataUpdated(0); });

    return widget;
}

QJsonObject CameraTriggerNodeModel::save() const
{
    QJsonObject p;
    p["exposure"] = _editExposure->value();
    p["savePath"] = _editSavePath->text();
    return p;
}

void CameraTriggerNodeModel::restore(QJsonObject const &p)
{
    _editExposure->setValue(p.value("exposure").toDouble(10.0));
    _editSavePath->setText(p.value("savePath").toString(QString()));
}
