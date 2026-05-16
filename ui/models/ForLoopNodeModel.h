#ifndef FORLOOPNODEMODEL_H
#define FORLOOPNODEMODEL_H
#include "FlowBaseNodeModel.h"
#include <QFormLayout>
#include <QSpinBox>

class ForLoopNodeModel : public FlowBaseNodeModel
{
    Q_OBJECT
public:
    QString caption() const override { return QStringLiteral("For循环"); }
    QString name() const override { return QStringLiteral("ForLoopNode"); }
    QWidget *embeddedWidget() override;
    QJsonObject save() const override;
    void restore(QJsonObject const &p) override;
private:
    QSpinBox* _editStart = nullptr;
    QSpinBox* _editEnd = nullptr;
    QSpinBox* _editStep = nullptr;
};
#endif
