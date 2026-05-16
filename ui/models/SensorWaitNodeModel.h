#ifndef SENSORWAITNODEMODEL_H
#define SENSORWAITNODEMODEL_H
#include "FlowBaseNodeModel.h"
#include <QFormLayout>
#include <QSpinBox>
#include <QDoubleSpinBox>

class SensorWaitNodeModel : public FlowBaseNodeModel
{
    Q_OBJECT
public:
    QString caption() const override { return QStringLiteral("传感器等待"); }
    QString name() const override { return QStringLiteral("SensorWaitNode"); }
    QWidget *embeddedWidget() override;
    QJsonObject save() const override;
    void restore(QJsonObject const &p) override;
private:
    QSpinBox* _editPort = nullptr;
    QDoubleSpinBox* _editTimeout = nullptr;
};
#endif
