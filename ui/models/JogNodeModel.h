#ifndef JOGNODEMODEL_H
#define JOGNODEMODEL_H

#include "FlowBaseNodeModel.h"
#include <QFormLayout>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QComboBox>

class JogNodeModel : public FlowBaseNodeModel
{
    Q_OBJECT
public:
    QString caption() const override { return QStringLiteral("JOG运动"); }
    QString name() const override { return QStringLiteral("JogNode"); }
    QWidget *embeddedWidget() override;
    QJsonObject save() const override;
    void restore(QJsonObject const &p) override;
private:
    QComboBox* _editDirection = nullptr;
    QDoubleSpinBox* _editVelocity = nullptr;
    QSpinBox* _editAxis = nullptr;
};

#endif // JOGNODEMODEL_H
