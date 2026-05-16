#ifndef CONDITIONNODEMODEL_H
#define CONDITIONNODEMODEL_H
#include <nodes/NodeDataModel>
#include <QtCore/QObject>
#include "FlowTaskData.h"

using QtNodes::NodeDataModel;
using QtNodes::NodeDataType;
using QtNodes::PortType;
using QtNodes::PortIndex;

class ConditionNodeModel : public NodeDataModel
{
    Q_OBJECT
public:
    virtual ~ConditionNodeModel() {}
    QString caption() const override { return QStringLiteral("条件分支"); }
    QString name() const override { return QStringLiteral("ConditionNode"); }

    unsigned int nPorts(PortType portType) const override {
        return (portType == PortType::In) ? 1 : 2;
    }
    NodeDataType dataType(PortType, PortIndex) const override { return FlowTaskData().type(); }
    std::shared_ptr<QtNodes::NodeData> outData(PortIndex) override { return std::make_shared<FlowTaskData>(); }
    void setInData(std::shared_ptr<QtNodes::NodeData>, PortIndex) override {}
    QWidget *embeddedWidget() override { return nullptr; }
};
#endif
