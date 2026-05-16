#include "ui/MultiStationFlowEditor.h"
#include "core/StationGroupExecutor.h"
#include <QJsonDocument>

MultiStationFlowEditor::MultiStationFlowEditor(QWidget* parent)
    : QWidget(parent)
    , m_executor(nullptr)
{
    setupUI();
}

MultiStationFlowEditor::~MultiStationFlowEditor()
{
    qDeleteAll(m_flowEditorsMap);
}

void MultiStationFlowEditor::setupUI()
{
    QHBoxLayout* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    
    // 左侧树形结构
    m_treeWidget = new StationTreeWidget(this);
    m_treeWidget->setMaximumWidth(300);
    
    connect(m_treeWidget, &StationTreeWidget::nodeSelected, this, &MultiStationFlowEditor::onNodeSelected);
    connect(m_treeWidget, &StationTreeWidget::nodeDoubleClicked, this, &MultiStationFlowEditor::onNodeDoubleClicked);
    connect(m_treeWidget, &StationTreeWidget::structureChanged, this, &MultiStationFlowEditor::onStructureChanged);
    
    // 右侧流程编辑器堆栈
    m_flowEditors = new QStackedWidget(this);
    
    // 默认编辑器
    m_defaultEditor = new FlowEditorWidget(this);
    m_flowEditors->addWidget(m_defaultEditor);
    
    // 分割器
    QSplitter* splitter = new QSplitter(Qt::Horizontal, this);
    splitter->addWidget(m_treeWidget);
    splitter->addWidget(m_flowEditors);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    
    layout->addWidget(splitter);
}

void MultiStationFlowEditor::setStationGroupExecutor(StationGroupExecutor* executor)
{
    m_executor = executor;
    m_defaultEditor->setStationGroupExecutor(executor);
}

QJsonObject MultiStationFlowEditor::exportToJson() const
{
    QJsonObject json;
    json["tree"] = m_treeWidget->saveToJson();
    
    QJsonArray editors;
    for (auto it = m_flowEditorsMap.begin(); it != m_flowEditorsMap.end(); ++it) {
        QJsonObject editorJson;
        editorJson["nodeId"] = it.key();
        editorJson["flow"] = it.value()->exportToJson();
        editors.append(editorJson);
    }
    json["editors"] = editors;
    
    return json;
}

void MultiStationFlowEditor::importFromJson(const QJsonObject& json)
{
    m_treeWidget->loadFromJson(json["tree"].toObject());
    
    QJsonArray editors = json["editors"].toArray();
    for (const QJsonValue& val : editors) {
        QJsonObject editorJson = val.toObject();
        QString nodeId = editorJson["nodeId"].toString();
        
        if (FlowTreeNode* node = m_treeWidget->findNodeById(nodeId)) {
            FlowEditorWidget* editor = getOrCreateFlowEditor(node);
            editor->importFromJson(editorJson["flow"].toObject());
        }
    }
}

FlowEditorWidget* MultiStationFlowEditor::getOrCreateFlowEditor(FlowTreeNode* node)
{
    if (!node) return m_defaultEditor;
    
    if (m_flowEditorsMap.contains(node->id)) {
        return m_flowEditorsMap[node->id];
    }
    
    // 创建新的流程编辑器
    FlowEditorWidget* editor = new FlowEditorWidget(this);
    editor->setStationGroupExecutor(m_executor);
    m_flowEditorsMap[node->id] = editor;
    m_flowEditors->addWidget(editor);
    
    // 连接信号
    connect(editor, &FlowEditorWidget::compilationStarted, this, &MultiStationFlowEditor::onCompilationStarted);
    connect(editor, &FlowEditorWidget::compilationFinished, this, &MultiStationFlowEditor::onCompilationFinished);
    connect(editor, &FlowEditorWidget::executionStarted, this, &MultiStationFlowEditor::onExecutionStarted);
    connect(editor, &FlowEditorWidget::executionStopped, this, &MultiStationFlowEditor::onExecutionStopped);
    
    return editor;
}

void MultiStationFlowEditor::onNodeSelected(FlowTreeNode* node)
{
    if (!node) {
        m_flowEditors->setCurrentWidget(m_defaultEditor);
        return;
    }
    
    FlowEditorWidget* editor = getOrCreateFlowEditor(node);
    m_flowEditors->setCurrentWidget(editor);
}

void MultiStationFlowEditor::onNodeDoubleClicked(FlowTreeNode* node)
{
    if (!node) return;
    
    // 双击节点时，切换到对应的流程编辑器并聚焦
    FlowEditorWidget* editor = getOrCreateFlowEditor(node);
    m_flowEditors->setCurrentWidget(editor);
}

void MultiStationFlowEditor::onStructureChanged()
{
    // 树结构变化时，同步流程编辑器
    emit flowCompiled();
}

void MultiStationFlowEditor::onCompilationStarted()
{
    // 编译开始
}

void MultiStationFlowEditor::onCompilationFinished(bool success, const QString& message)
{
    Q_UNUSED(success);
    Q_UNUSED(message);
}

void MultiStationFlowEditor::onExecutionStarted()
{
    emit flowExecuted();
}

void MultiStationFlowEditor::onExecutionStopped()
{
    // 执行停止
}
