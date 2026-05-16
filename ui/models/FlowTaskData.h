#ifndef FLOWTASKDATA_H
#define FLOWTASKDATA_H

#include <nodes/NodeData>
#include <nodes/NodeDataModel>

using QtNodes::NodeData;
using QtNodes::NodeDataType;

class FlowTaskData : public NodeData
{
public:
    NodeDataType type() const override
    {
        return NodeDataType {"flow_task", "Flow Task"};
    }
};

#endif // FLOWTASKDATA_H
