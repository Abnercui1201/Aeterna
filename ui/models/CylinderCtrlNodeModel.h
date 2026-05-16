#ifndef CYLINDERCTRLNODEMODEL_H
#define CYLINDERCTRLNODEMODEL_H
#include "FlowBaseNodeModel.h"
#include <QFormLayout>
#include <QSpinBox>
#include <QComboBox>

class CylinderCtrlNodeModel : public FlowBaseNodeModel
{
    Q_OBJECT
public:
    QString caption() const override { return QStringLiteral("气缸控制"); }
    QString name() const override { return QStringLiteral("CylinderCtrlNode"); }
    QWidget *embeddedWidget() override;
    QJsonObject save() const override;
    void restore(QJsonObject const &p) override;
private:
    QSpinBox* _editPort = nullptr;
    QComboBox* _editAction = nullptr;
};
#endif
