#include "NodeRegistry.h"
#include <nodes/DataModelRegistry>

#include "MoveAbsNodeModel.h"
#include "MoveRelNodeModel.h"
#include "JogNodeModel.h"
#include "HomingNodeModel.h"

#include "IOOutputNodeModel.h"
#include "IOInputNodeModel.h"

#include "CylinderCtrlNodeModel.h"
#include "SensorWaitNodeModel.h"
#include "CameraTriggerNodeModel.h"

#include "WaitTimeNodeModel.h"
#include "ConditionNodeModel.h"
#include "CallStationNodeModel.h"

#include "ForLoopNodeModel.h"
#include "WhileLoopNodeModel.h"

#include "ScriptNodeModel.h"

std::shared_ptr<QtNodes::DataModelRegistry> createNodeRegistry()
{
    auto ret = std::make_shared<QtNodes::DataModelRegistry>();
    ret->registerModel<MoveAbsNodeModel>("Motion");
    ret->registerModel<MoveRelNodeModel>("Motion");
    ret->registerModel<JogNodeModel>("Motion");
    ret->registerModel<HomingNodeModel>("Motion");

    ret->registerModel<IOOutputNodeModel>("IO");
    ret->registerModel<IOInputNodeModel>("IO");

    ret->registerModel<CylinderCtrlNodeModel>("Cylinder");
    ret->registerModel<SensorWaitNodeModel>("Sensor");
    ret->registerModel<CameraTriggerNodeModel>("Camera");

    ret->registerModel<WaitTimeNodeModel>("Logic");
    ret->registerModel<ConditionNodeModel>("Logic");
    ret->registerModel<CallStationNodeModel>("Logic");

    ret->registerModel<ForLoopNodeModel>("Loop");
    ret->registerModel<WhileLoopNodeModel>("Loop");

    ret->registerModel<ScriptNodeModel>("Script");
    return ret;
}
