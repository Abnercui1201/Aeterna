#ifndef MOVERELNODEMODEL_H
#define MOVERELNODEMODEL_H

#include "FlowBaseNodeModel.h"
#include <QFormLayout>
#include <QDoubleSpinBox>
#include <QSpinBox>

class MoveRelNodeModel : public FlowBaseNodeModel
{
    Q_OBJECT
public:
    QString caption() const override { return QStringLiteral("相对运动"); }
    QString name() const override { return QStringLiteral("MoveRelNode"); }
    QWidget *embeddedWidget() override;
    QJsonObject save() const override;
    void restore(QJsonObject const &p) override;
private:
    QDoubleSpinBox* _editDistance = nullptr;
    QDoubleSpinBox* _editVelocity = nullptr;
    QSpinBox* _editAxis = nullptr;
};

#endif // MOVERELNODEMODEL_H
