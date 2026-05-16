#ifndef IOOUTPUTNODEMODEL_H
#define IOOUTPUTNODEMODEL_H
#include "FlowBaseNodeModel.h"
#include <QFormLayout>
#include <QSpinBox>
#include <QComboBox>

class IOOutputNodeModel : public FlowBaseNodeModel
{
    Q_OBJECT
public:
    QString caption() const override { return QStringLiteral("IO输出"); }
    QString name() const override { return QStringLiteral("IOOutputNode"); }
    QWidget *embeddedWidget() override;
    QJsonObject save() const override;
    void restore(QJsonObject const &p) override;
private:
    QSpinBox* _editPort = nullptr;
    QComboBox* _editValue = nullptr;
};
#endif
