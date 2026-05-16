QT       += core gui sql network concurrent widgets printsupport

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++14

QMAKE_CXXFLAGS_RELEASE = -O0 -g0 -pipe --param ggc-min-expand=30 --param ggc-min-heapsize=131072 -fpermissive -fno-keep-inline-dllexport
QMAKE_CXXFLAGS_DEBUG   = -O0 -g0 -pipe --param ggc-min-expand=30 --param ggc-min-heapsize=131072 -fpermissive -fno-keep-inline-dllexport
QMAKE_CXXFLAGS_WARN_ON = -w -Wno-unused-parameter
CONFIG(release, debug|release): QMAKE_CXXFLAGS += -fno-lto
CONFIG(debug, debug|release): QMAKE_CXXFLAGS += -fno-lto

DEFINES += QT_DEPRECATED_WARNINGS
DEFINES += NODE_EDITOR_STATIC
include($$PWD/libs/NodeEditor/NodeEditor.pri)

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    motioncontroller.cpp \
    configmanager.cpp \
    qcustomplot.cpp \
    sql/sqlitemanager.cpp \
    sql/sqlite.cpp \
    sql/systemsettings.cpp \
    sql/SQLiteConnection.cpp \
    sql/SQLiteConnectionFactory.cpp \
    sql/SQLiteDatabaseManager.cpp \
    sql/SQLiteManagerMigration.cpp \
    sql/SystemConnection.cpp \
    sql/SystemRepository.cpp \
    sql/TableManager.cpp \
    sql/DatabaseManager.cpp \
    sql/SimpleParamManager.cpp \
    util/LogHandler.cpp \
    util/LogThread.cpp \
    util/ThreadPool.cpp \
    util/ThreadManager.cpp \
    framework/Core/Application.cpp \
    framework/MVC/MVCManager.cpp \
    core/ServiceBus.cpp \
    core/PluginManager.cpp \
    core/OscilloscopeManager.cpp \
    core/StepSequenceManager.cpp \
    core/StepManager.cpp \
    core/SystemStateManager.cpp \
    core/StationStateManager.cpp \
    core/StationGroupExecutor.cpp \
    core/TrajectoryPlanner.cpp \
    core/SimulationEngine.cpp \
    core/VariableResolver.cpp \
    core/ConfigLoader.cpp \
    core/TaskContext.cpp \
    core/TaskEngine.cpp \
    core/TriggerManager.cpp \
    core/TaskEngineService.cpp \
    core/CommandRouter.cpp \
    framework/MVC/BaseController.cpp \
    framework/MVC/BaseModel.cpp \
    framework/MVC/BaseView.cpp \
    framework/MVC/StationModel.cpp \
    framework/MVC/StationController.cpp \
    ui/OscilloscopeWidget.cpp \
    ui/StepQueueWidget.cpp \
    ui/StatusManagerWidget.cpp \
    ui/DebugTerminal.cpp \
    ui/FlowEditorWidget.cpp \
    ui/StationTreeWidget.cpp \
    ui/MultiStationFlowEditor.cpp \
    ui/StationDashboardWidget.cpp \
    ui/models/FlowBaseNodeModel.cpp \
    ui/models/MoveAbsNodeModel.cpp \
    ui/models/MoveRelNodeModel.cpp \
    ui/models/JogNodeModel.cpp \
    ui/models/HomingNodeModel.cpp \
    ui/models/IOOutputNodeModel.cpp \
    ui/models/IOInputNodeModel.cpp \
    ui/models/CylinderCtrlNodeModel.cpp \
    ui/models/SensorWaitNodeModel.cpp \
    ui/models/CameraTriggerNodeModel.cpp \
    ui/models/WaitTimeNodeModel.cpp \
    ui/models/CallStationNodeModel.cpp \
    ui/models/ForLoopNodeModel.cpp \
    ui/models/WhileLoopNodeModel.cpp \
    ui/models/ScriptNodeModel.cpp \
    ui/models/NodeRegistry.cpp

HEADERS += \
    mainwindow.h \
    motioncontroller.h \
    configmanager.h \
    qcustomplot.h \
    sql/sqlitemanager.h \
    sql/sqlite.h \
    sql/systemsettings.h \
    sql/SQLiteConnection.h \
    sql/SQLiteConnectionFactory.h \
    sql/SQLiteDatabaseManager.h \
    sql/SQLiteManagerMigration.h \
    sql/sqlite_types.h \
    sql/SystemConnection.h \
    sql/SystemRepository.h \
    sql/TableManager.h \
    sql/DatabaseManager.h \
    sql/SimpleParamManager.h \
    util/LogHandler.h \
    util/LogThread.h \
    util/threadpool.h \
    util/DbExecutor.h \
    util/LogLevel.h \
    framework/Core/Application.h \
    framework/Core/ThreadManager.h \
    framework/MVC/BaseController.h \
    framework/MVC/BaseModel.h \
    framework/MVC/BaseView.h \
    framework/MVC/StationModel.h \
    framework/MVC/StationController.h \
    framework/MVC/MVCManager.h \
    shared/IMotionEngine.h \
    shared/IStepSequence.h \
    core/ServiceBus.h \
    core/PluginManager.h \
    core/OscilloscopeManager.h \
    core/StepAction.h \
    core/StepSequenceManager.h \
    core/StepManager.h \
    core/SystemState.h \
    core/SystemStateManager.h \
    core/PackMLStateMachine.h \
    core/StationStateManager.h \
    core/StationDef.h \
    core/FlowGraph.h \
    core/FlowSerializer.h \
    core/FlowCompiler.h \
    core/FlowExecutor.h \
    core/AlarmDefs.h \
    core/AlarmManager.h \
    core/RecipeManager.h \
    core/StationGroupExecutor.h \
    core/SPSCRingBuffer.h \
    core/VariableResolver.h \
    core/ConfigLoader.h \
    core/FixedParamTable.h \
    core/AtomicChannelTable.h \
    core/MotionHandlerBridge.h \
    core/TrajectoryPlanner.h \
    core/SimulationEngine.h \
    core/TaskContext.h \
    core/TaskEngine.h \
    core/TriggerManager.h \
    core/TaskEngineService.h \
    core/CommandRouter.h \
    ui/OscilloscopeWidget.h \
    ui/StepQueueWidget.h \
    ui/StatusManagerWidget.h \
    ui/DebugTerminal.h \
    ui/FlowEditorWidget.h \
    ui/StationTreeWidget.h \
    ui/MultiStationFlowEditor.h \
    ui/StationDashboardWidget.h \
    ui/models/FlowTaskData.h \
    ui/models/FlowBaseNodeModel.h \
    ui/models/MoveAbsNodeModel.h \
    ui/models/MoveRelNodeModel.h \
    ui/models/JogNodeModel.h \
    ui/models/HomingNodeModel.h \
    ui/models/IOOutputNodeModel.h \
    ui/models/IOInputNodeModel.h \
    ui/models/CylinderCtrlNodeModel.h \
    ui/models/SensorWaitNodeModel.h \
    ui/models/CameraTriggerNodeModel.h \
    ui/models/WaitTimeNodeModel.h \
    ui/models/CallStationNodeModel.h \
    ui/models/ConditionNodeModel.h \
    ui/models/ForLoopNodeModel.h \
    ui/models/WhileLoopNodeModel.h \
    ui/models/ScriptNodeModel.h \
    ui/models/NodeRegistry.h \
    ui/FlowNodeItem.h \
    ui/AlarmPanelWidget.h \
    ui/RecipeEditorWidget.h \
    ui/StationConfigDialog.h \
    ui/RunControlPanel.h \
    framework/Core/LogManager.h \
    framework/Core/DataFlowManager.h \
    sql/PlcDataRepository.h \


FORMS += \
    mainwindow.ui

INCLUDEPATH += $$PWD/dll64 \
               $$PWD/sql \
               $$PWD/util \
               $$PWD/framework \
               $$PWD/framework/Core \
               $$PWD/core \
               $$PWD/shared \
               $$PWD/ui/models \
               $$PWD/libs/NodeEditor/include

LIBS += -L$$PWD/dll64 -lLTDMC
win32-g++: LIBS += -lws2_32

# 平台抽象：Schema 定义文件
DISTFILES += \
    schema/StationSchema.json \
    schema/ChannelMapSchema.json \
    schema/FlowGraphSchema.json

# 安装 schema 到输出目录
schema.path  = $$OUT_PWD/schema
schema.files = $$PWD/schema/*.json
INSTALLS += schema

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
