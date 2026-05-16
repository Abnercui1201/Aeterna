#ifndef WAITTIMENODEMODEL_H
#define WAITTIMENODEMODEL_H
#include "FlowBaseNodeModel.h"
#include <QFormLayout>
#include <QDoubleSpinBox>

class WaitTimeNodeModel : public FlowBaseNodeModel
{
    Q_OBJECT
public:
    QString caption() const override { return QStringLiteral("延时"); }
    QString name() const override { return QStringLiteral("WaitTimeNode"); }
    QWidget *embeddedWidget() override;
    QJsonObject save() const override;
    void restore(QJsonObject const &p) override;
private:
    QDoubleSpinBox* _editDelay = nullptr;
};
#endif
