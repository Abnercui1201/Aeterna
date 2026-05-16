#ifndef IOINPUTNODEMODEL_H
#define IOINPUTNODEMODEL_H
#include "FlowBaseNodeModel.h"
#include <QFormLayout>
#include <QSpinBox>
#include <QDoubleSpinBox>

class IOInputNodeModel : public FlowBaseNodeModel
{
    Q_OBJECT
public:
    QString caption() const override { return QStringLiteral("IO输入"); }
    QString name() const override { return QStringLiteral("IOInputNode"); }
    QWidget *embeddedWidget() override;
    QJsonObject save() const override;
    void restore(QJsonObject const &p) override;
private:
    QSpinBox* _editPort = nullptr;
    QDoubleSpinBox* _editTimeout = nullptr;
};
#endif
