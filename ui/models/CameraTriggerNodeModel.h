#ifndef CAMERATRIGGERNODEMODEL_H
#define CAMERATRIGGERNODEMODEL_H
#include "FlowBaseNodeModel.h"
#include <QFormLayout>
#include <QDoubleSpinBox>
#include <QLineEdit>

class CameraTriggerNodeModel : public FlowBaseNodeModel
{
    Q_OBJECT
public:
    QString caption() const override { return QStringLiteral("相机触发"); }
    QString name() const override { return QStringLiteral("CameraTriggerNode"); }
    QWidget *embeddedWidget() override;
    QJsonObject save() const override;
    void restore(QJsonObject const &p) override;
private:
    QDoubleSpinBox* _editExposure = nullptr;
    QLineEdit* _editSavePath = nullptr;
};
#endif
