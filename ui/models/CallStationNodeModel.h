#ifndef CALLSTATIONNODEMODEL_H
#define CALLSTATIONNODEMODEL_H
#include "FlowBaseNodeModel.h"
#include <QFormLayout>
#include <QLineEdit>

class CallStationNodeModel : public FlowBaseNodeModel
{
    Q_OBJECT
public:
    QString caption() const override { return QStringLiteral("调用工位"); }
    QString name() const override { return QStringLiteral("CallStationNode"); }
    QWidget *embeddedWidget() override;
    QJsonObject save() const override;
    void restore(QJsonObject const &p) override;
private:
    QLineEdit* _editStationName = nullptr;
};
#endif
