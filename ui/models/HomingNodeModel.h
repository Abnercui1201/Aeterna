#ifndef HOMINGNODEMODEL_H
#define HOMINGNODEMODEL_H
#include "FlowBaseNodeModel.h"
#include <QFormLayout>
#include <QDoubleSpinBox>
#include <QSpinBox>

class HomingNodeModel : public FlowBaseNodeModel
{
    Q_OBJECT
public:
    QString caption() const override { return QStringLiteral("回零"); }
    QString name() const override { return QStringLiteral("HomingNode"); }
    QWidget *embeddedWidget() override;
    QJsonObject save() const override;
    void restore(QJsonObject const &p) override;
private:
    QSpinBox* _editAxis = nullptr;
    QSpinBox* _editMode = nullptr;
    QDoubleSpinBox* _editLowSpeed = nullptr;
    QDoubleSpinBox* _editHighSpeed = nullptr;
    QDoubleSpinBox* _editAccel = nullptr;
};
#endif
