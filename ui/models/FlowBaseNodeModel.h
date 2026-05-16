#ifndef FLOWBASENODEMODEL_H
#define FLOWBASENODEMODEL_H

#include <nodes/NodeDataModel>
#include <QtCore/QObject>
#include <QtWidgets/QLabel>
#include <QtWidgets/QWidget>
#include <QtWidgets/QVBoxLayout>

#include "FlowTaskData.h"

using QtNodes::NodeDataModel;
using QtNodes::NodeDataType;
using QtNodes::PortType;
using QtNodes::PortIndex;

class FlowBaseNodeModel : public NodeDataModel
{
    Q_OBJECT
public:
    virtual ~FlowBaseNodeModel() {}

    unsigned int nPorts(PortType portType) const override
    {
        return 1;
    }

    NodeDataType dataType(PortType, PortIndex) const override
    {
        return FlowTaskData().type();
    }

    std::shared_ptr<QtNodes::NodeData> outData(PortIndex) override
    {
        return std::make_shared<FlowTaskData>();
    }

    void setInData(std::shared_ptr<QtNodes::NodeData>, PortIndex) override {}

    QWidget *embeddedWidget() override;
    QJsonObject save() const override;
    void restore(QJsonObject const &p) override;

protected:
    QWidget* buildParamsWidget();
    QWidget* _widget = nullptr;
};

#endif // FLOWBASENODEMODEL_H
