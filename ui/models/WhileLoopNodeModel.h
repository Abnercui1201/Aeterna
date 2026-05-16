#ifndef WHILELOOPNODEMODEL_H
#define WHILELOOPNODEMODEL_H
#include "FlowBaseNodeModel.h"
#include <QFormLayout>
#include <QLineEdit>
#include <QDoubleSpinBox>

class WhileLoopNodeModel : public FlowBaseNodeModel
{
    Q_OBJECT
public:
    QString caption() const override { return QStringLiteral("While循环"); }
    QString name() const override { return QStringLiteral("WhileLoopNode"); }
    QWidget *embeddedWidget() override;
    QJsonObject save() const override;
    void restore(QJsonObject const &p) override;
private:
    QLineEdit* _editCondition = nullptr;
    QDoubleSpinBox* _editTimeout = nullptr;
};
#endif
