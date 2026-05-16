#include "FlowEditorWidget.h"
#include "models/NodeRegistry.h"
#include "core/StationGroupExecutor.h"
#include "core/FlowCompiler.h"
#include "core/FlowGraph.h"
#include <nodes/FlowScene>
#include <nodes/FlowView>
#include <nodes/DataModelRegistry>
#include <nodes/Node>
#include <nodes/Connection>
#include <nodes/ConnectionStyle>
#include <nodes/FlowViewStyle>
#include <nodes/NodeStyle>
#include <QJsonDocument>
#include <QJsonArray>

static FlowGraphData extractFlowGraphFromScene(QtNodes::FlowScene* scene, const QString& flowName)
{
    FlowGraphData graph;
    graph.name = flowName;

    const auto& nodes = scene->nodes();
    for (auto it = nodes.begin(); it != nodes.end(); ++it) {
        const auto& nodePair = *it;
        QtNodes::Node* node = nodePair.second.get();
        if (!node) continue;

        FlowNode flowNode;
        flowNode.id = node->id();
        flowNode.position = node->nodeGraphicsObject().pos();

        auto* model = node->nodeDataModel();
        if (model) {
            flowNode.nodeType = model->name();
            flowNode.caption = model->caption();
        }

        graph.nodes.append(flowNode);
    }

    const auto& connections = scene->connections();
    for (auto it = connections.begin(); it != connections.end(); ++it) {
        const auto& connPair = *it;
        QtNodes::Connection* conn = connPair.second.get();
        if (!conn) continue;

        FlowConnection flowConn;
        flowConn.id = conn->id();
        
        auto* outNode = conn->getNode(QtNodes::PortType::Out);
        auto* inNode = conn->getNode(QtNodes::PortType::In);
        
        if (outNode && inNode) {
            flowConn.sourceNodeId = outNode->id();
            flowConn.destNodeId = inNode->id();
            flowConn.sourcePortIndex = conn->getPortIndex(QtNodes::PortType::Out);
            flowConn.destPortIndex = conn->getPortIndex(QtNodes::PortType::In);
            graph.connections.append(flowConn);
        }
    }

    return graph;
}

// ================================================================
// StationFlowPanel — 单个工位的流程编辑面板
// ================================================================

StationFlowPanel::StationFlowPanel(const QString& stationName,
                                   std::shared_ptr<QtNodes::DataModelRegistry> registry,
                                   QWidget* parent)
    : QWidget(parent)
    , m_stationName(stationName)
{
    setupUI();
    m_flowScene = new QtNodes::FlowScene(registry, this);
    m_flowView = new QtNodes::FlowView(m_flowScene, this);

    QSplitter* splitter = new QSplitter(Qt::Horizontal, this);
    splitter->addWidget(m_palette);
    splitter->addWidget(m_flowView);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_editFlowName);
    layout->addWidget(splitter, 1);

    connect(m_flowScene, &QtNodes::FlowScene::nodeCreated,
            this, [this](QtNodes::Node&) { emit flowGraphChanged(m_stationName); });
    connect(m_flowScene, &QtNodes::FlowScene::nodeDeleted,
            this, [this](QtNodes::Node&) { emit flowGraphChanged(m_stationName); });
    connect(m_flowScene, &QtNodes::FlowScene::connectionCreated,
            this, [this](QtNodes::Connection const&) { emit flowGraphChanged(m_stationName); });
    connect(m_flowScene, &QtNodes::FlowScene::connectionDeleted,
            this, [this](QtNodes::Connection const&) { emit flowGraphChanged(m_stationName); });
}

StationFlowPanel::~StationFlowPanel() {}

void StationFlowPanel::setupUI()
{
    m_editFlowName = new QLineEdit(m_stationName);
    m_editFlowName->setMaximumWidth(200);
    setupToolbox();
}

void StationFlowPanel::setupToolbox()
{
    m_palette = new QListWidget(this);
    m_palette->setMaximumWidth(200);
    m_palette->setDragEnabled(true);
    m_palette->setStyleSheet(
        "QListWidget::item { padding: 8px; border: 1px solid #555; margin: 2px; border-radius: 4px; }"
        "QListWidget::item:hover { background: #3a3a3a; }");

    struct NodeInfo { const char* name; const char* label; };
    const NodeInfo nodes[] = {
        {"MoveAbsNode",     "Absolute Move"},
        {"MoveRelNode",     "Relative Move"},
        {"JogNode",         "JOG"},
        {"HomingNode",      "Homing"},
        {"IOOutputNode",    "IO Output"},
        {"IOInputNode",     "IO Input"},
        {"CylinderCtrlNode","Cylinder Ctrl"},
        {"SensorWaitNode",  "Sensor Wait"},
        {"CameraTriggerNode","Camera Trigger"},
        {"WaitTimeNode",    "Wait Time"},
        {"ConditionNode",   "Condition"},
        {"CallStationNode", "Call Station"},
        {"ForLoopNode",     "For Loop"},
        {"WhileLoopNode",   "While Loop"},
        {"ScriptNode",      "Script"},
    };

    for (const auto& n : nodes) {
        QListWidgetItem* item = new QListWidgetItem(QLatin1String(n.label), m_palette);
        item->setData(Qt::UserRole, QLatin1String(n.name));
    }

    connect(m_palette, &QListWidget::itemPressed, this, [this](QListWidgetItem* item) {
        QMimeData* mimeData = new QMimeData();
        mimeData->setData("application/x-flownodetype",
                          item->data(Qt::UserRole).toString().toUtf8());
        QDrag* drag = new QDrag(this);
        drag->setMimeData(mimeData);
        drag->exec(Qt::CopyAction);
    });
}

QJsonObject StationFlowPanel::exportToJson() const
{
    QJsonObject root;
    root["name"] = m_editFlowName->text();
    root["scene"] = QString::fromUtf8(m_flowScene->saveToMemory().toBase64());
    return root;
}

void StationFlowPanel::importFromJson(const QJsonObject& json)
{
    m_flowScene->clearScene();
    m_editFlowName->setText(json["name"].toString("Imported"));
    QByteArray sceneData = QByteArray::fromBase64(json["scene"].toString().toUtf8());
    m_flowScene->loadFromMemory(sceneData);
    emit flowGraphChanged(m_stationName);
}

void StationFlowPanel::clearCanvas()
{
    m_flowScene->clearScene();
    emit flowGraphChanged(m_stationName);
}

// ================================================================
// FlowEditorWidget — 多工位流程编辑器主组件
// ================================================================

FlowEditorWidget::FlowEditorWidget(QWidget* parent)
    : QWidget(parent)
{
    m_registry = createNodeRegistry();
    setupUI();
    setupToolbar();
    connectSignals();

    // 默认添加一个工位
    addStation("Station_1");
}

FlowEditorWidget::~FlowEditorWidget() {}

void FlowEditorWidget::setupUI()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(4);

    // 顶部工具栏
    QHBoxLayout* toolbar = new QHBoxLayout();

    QLabel* lblStation = new QLabel("Stations:");
    toolbar->addWidget(lblStation);

    m_btnAddStation = new QPushButton("+ Add Station");
    connect(m_btnAddStation, &QPushButton::clicked, this, &FlowEditorWidget::onAddStationClicked);
    toolbar->addWidget(m_btnAddStation);

    toolbar->addStretch();
    mainLayout->addLayout(toolbar);

    // 工位标签页
    m_stationTabs = new QTabWidget(this);
    m_stationTabs->setTabsClosable(true);
    connect(m_stationTabs, &QTabWidget::currentChanged, this, &FlowEditorWidget::onStationChanged);
    connect(m_stationTabs, &QTabWidget::tabCloseRequested, this, [this](int index) {
        QString name = m_stationTabs->tabText(index);
        removeStation(name);
    });

    mainLayout->addWidget(m_stationTabs, 1);
}

void FlowEditorWidget::setupToolbar()
{
    QHBoxLayout* toolbar = new QHBoxLayout();
    
    m_btnCompile = new QPushButton("Compile");
    m_btnCompile->setToolTip("Compile all station flows");
    connect(m_btnCompile, &QPushButton::clicked, this, &FlowEditorWidget::compileAll);
    toolbar->addWidget(m_btnCompile);
    
    m_btnRun = new QPushButton("Run");
    m_btnRun->setToolTip("Compile and run all flows");
    m_btnRun->setEnabled(false);
    connect(m_btnRun, &QPushButton::clicked, this, &FlowEditorWidget::compileAndRun);
    toolbar->addWidget(m_btnRun);
    
    m_btnStop = new QPushButton("Stop");
    m_btnStop->setToolTip("Stop all running flows");
    m_btnStop->setEnabled(false);
    connect(m_btnStop, &QPushButton::clicked, this, [this]() {
        if (m_executor) {
            m_executor->stopAll();
            m_isRunning = false;
            m_btnRun->setEnabled(true);
            m_btnStop->setEnabled(false);
            emit executionStopped();
        }
    });
    toolbar->addWidget(m_btnStop);
    
    toolbar->addStretch();
    
    // 插入到主布局的顶部
    QVBoxLayout* mainLayout = qobject_cast<QVBoxLayout*>(layout());
    if (mainLayout) {
        mainLayout->insertLayout(1, toolbar);
    }
}

void FlowEditorWidget::connectSignals()
{
    // 连接工位执行器信号
    if (m_executor) {
        connect(m_executor, &StationGroupExecutor::initialized, this, [this]() {
            m_btnRun->setEnabled(true);
        });
    }
}

void FlowEditorWidget::addStation(const QString& stationName)
{
    if (m_stationPanels.contains(stationName)) return;

    StationFlowPanel* panel = new StationFlowPanel(stationName, m_registry, this);
    connect(panel, &StationFlowPanel::flowGraphChanged,
            this, &FlowEditorWidget::onStationFlowGraphChanged);

    m_stationPanels[stationName] = panel;
    int idx = m_stationTabs->addTab(panel, stationName);
    m_stationTabs->setCurrentIndex(idx);

    emit stationAdded(stationName);
}

void FlowEditorWidget::removeStation(const QString& stationName)
{
    if (!m_stationPanels.contains(stationName)) return;

    // 至少保留一个工位
    if (m_stationPanels.size() <= 1) return;

    StationFlowPanel* panel = m_stationPanels.take(stationName);
    int idx = m_stationTabs->indexOf(panel);
    if (idx >= 0) m_stationTabs->removeTab(idx);
    delete panel;

    emit stationRemoved(stationName);
}

QStringList FlowEditorWidget::stationNames() const
{
    return m_stationPanels.keys();
}

void FlowEditorWidget::onStationChanged(int index)
{
    Q_UNUSED(index);
    emit flowGraphChanged();
}

void FlowEditorWidget::onStationFlowGraphChanged(const QString& stationName)
{
    Q_UNUSED(stationName);
    emit flowGraphChanged();
}

void FlowEditorWidget::onAddStationClicked()
{
    // 使用默认命名 Station_1, Station_2, ...
    int n = 1;
    QString name;
    do {
        name = QString("Station_%1").arg(n++);
    } while (m_stationPanels.contains(name));
    addStation(name);
}

QJsonObject FlowEditorWidget::exportToJson() const
{
    QJsonObject root;
    QJsonArray stations;

    for (auto it = m_stationPanels.begin(); it != m_stationPanels.end(); ++it) {
        QJsonObject stationObj = it.value()->exportToJson();
        stationObj["stationName"] = it.key();
        stations.append(stationObj);
    }

    root["stations"] = stations;
    root["stationGroupName"] = "StationGroup";
    return root;
}

void FlowEditorWidget::importFromJson(const QJsonObject& json)
{
    // 清除现有工位
    while (m_stationTabs->count() > 0) {
        m_stationTabs->removeTab(0);
    }
    qDeleteAll(m_stationPanels);
    m_stationPanels.clear();

    QJsonArray stations = json["stations"].toArray();
    for (const QJsonValue& val : stations) {
        QJsonObject stationObj = val.toObject();
        QString name = stationObj["stationName"].toString();
        addStation(name);
        if (auto* panel = m_stationPanels.value(name)) {
            panel->importFromJson(stationObj);
        }
    }

    emit flowGraphChanged();
}

void FlowEditorWidget::clearCanvas()
{
    for (auto* panel : m_stationPanels) {
        panel->clearCanvas();
    }
}

void FlowEditorWidget::setStationGroupExecutor(StationGroupExecutor* executor)
{
    m_executor = executor;
    connectSignals();
}

bool FlowEditorWidget::compileAll()
{
    if (!m_executor) {
        QMessageBox::warning(this, "Compile Error", "StationGroupExecutor not set!");
        return false;
    }
    
    emit compilationStarted();
    
    bool allSuccess = true;
    QString errorMessage;
    
    for (auto it = m_stationPanels.begin(); it != m_stationPanels.end(); ++it) {
        const QString& stationName = it.key();
        StationFlowPanel* panel = it.value();
        
        // 从 FlowScene 提取 FlowGraphData
        FlowGraphData graphData = extractFlowGraphFromScene(panel->flowScene(), stationName);
        
        if (graphData.nodes.isEmpty()) {
            errorMessage += QString("Station '%1': No nodes in flow.\n").arg(stationName);
            allSuccess = false;
            continue;
        }
        
        // 编译为 CompiledFlow
        CompiledFlow compiledFlow = FlowCompiler::compile(graphData);
        
        if (compiledFlow.steps.isEmpty()) {
            errorMessage += QString("Station '%1': Compilation failed.\n").arg(stationName);
            allSuccess = false;
            continue;
        }
        
        // 加载到对应的 FlowExecutor
        bool loaded = m_executor->loadFlowForStation(stationName, compiledFlow);
        if (!loaded) {
            errorMessage += QString("Station '%1': Failed to load compiled flow.\n").arg(stationName);
            allSuccess = false;
        }
    }
    
    emit compilationFinished(allSuccess, errorMessage.isEmpty() ? "All stations compiled successfully" : errorMessage);
    
    if (allSuccess) {
        m_btnRun->setEnabled(true);
        QMessageBox::information(this, "Compile Success", "All station flows compiled successfully!");
    } else {
        QMessageBox::warning(this, "Compile Error", errorMessage);
    }
    
    return allSuccess;
}

bool FlowEditorWidget::compileAndRun()
{
    if (!m_executor) {
        QMessageBox::warning(this, "Run Error", "StationGroupExecutor not set!");
        return false;
    }
    
    // 先编译
    if (!compileAll()) {
        return false;
    }
    
    // 启动所有工位
    emit executionStarted();
    m_executor->startAll();
    m_isRunning = true;
    
    m_btnRun->setEnabled(false);
    m_btnStop->setEnabled(true);
    
    return true;
}
