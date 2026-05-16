#ifndef MOVEABSNODEMODEL_H
#define MOVEABSNODEMODEL_H

#include "FlowBaseNodeModel.h"
#include <QFormLayout>
#include <QDoubleSpinBox>
#include <QSpinBox>

class MoveAbsNodeModel : public FlowBaseNodeModel
{
    Q_OBJECT
public:
    QString caption() const override { return QStringLiteral("绝对运动"); }
    QString name() const override { return QStringLiteral("MoveAbsNode"); }
    QWidget *embeddedWidget() override;
    QJsonObject save() const override;
    void restore(QJsonObject const &p) override;
private:
    QDoubleSpinBox* _editTargetPos = nullptr;
    QDoubleSpinBox* _editVelocity = nullptr;
    QSpinBox* _editAxis = nullptr;
};

#endif // MOVEABSNODEMODEL_H
