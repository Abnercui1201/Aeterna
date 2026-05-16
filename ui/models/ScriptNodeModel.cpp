#include "ScriptNodeModel.h"
#include <nodes/NodeData>
#include <nodes/NodeDataModel>

// ========== 脚本端口数据类型 ==========
// 扩展 FlowTaskData 以支持多类型端口
class TypedPortData : public QtNodes::NodeData
{
public:
    TypedPortData(const QString& typeName, const QVariant& value = QVariant())
        : m_typeName(typeName), m_value(value) {}

    NodeDataType type() const override {
        return NodeDataType {m_typeName.toUtf8(), m_typeName};
    }

    QVariant value() const { return m_value; }
    void setValue(const QVariant& v) { m_value = v; }

    double toDouble() const { return m_value.toDouble(); }
    int toInt() const { return m_value.toInt(); }
    bool toBool() const { return m_value.toBool(); }
    QString toString() const { return m_value.toString(); }

private:
    QString m_typeName;
    QVariant m_value;
};

// ========== ScriptNodeModel ==========

ScriptNodeModel::ScriptNodeModel()
    : FlowBaseNodeModel()
{
    // 默认添加一个输入端口和一个输出端口
    addInputPort("in", "flow", "流输入");
    addOutputPort("out", "flow", "流输出");
}

ScriptNodeModel::~ScriptNodeModel() {}

unsigned int ScriptNodeModel::nPorts(PortType portType) const
{
    if (portType == PortType::In)
        return m_inputPorts.size();
    if (portType == PortType::Out)
        return m_outputPorts.size();
    return 1; // 默认
}

NodeDataType ScriptNodeModel::dataType(PortType portType, PortIndex index) const
{
    if (portType == PortType::In && index < m_inputPorts.size()) {
        const ScriptPort& port = m_inputPorts[index];
        return NodeDataType {port.type.toUtf8(), port.type.toUtf8()};
    }
    if (portType == PortType::Out && index < m_outputPorts.size()) {
        const ScriptPort& port = m_outputPorts[index];
        return NodeDataType {port.type.toUtf8(), port.type.toUtf8()};
    }
    // 默认流端口
    return FlowTaskData().type();
}

QString ScriptNodeModel::portCaption(PortType portType, PortIndex index) const
{
    if (portType == PortType::In && index < m_inputPorts.size())
        return m_inputPorts[index].name;
    if (portType == PortType::Out && index < m_outputPorts.size())
        return m_outputPorts[index].name;
    return (portType == PortType::In) ? "in" : "out";
}

std::shared_ptr<QtNodes::NodeData> ScriptNodeModel::outData(PortIndex index)
{
    if (index < m_outputPorts.size()) {
        const ScriptPort& port = m_outputPorts[index];
        if (port.type == "flow")
            return std::make_shared<FlowTaskData>();
        return std::make_shared<TypedPortData>(port.type);
    }
    return std::make_shared<FlowTaskData>();
}

void ScriptNodeModel::setInData(std::shared_ptr<QtNodes::NodeData> nodeData, PortIndex index)
{
    Q_UNUSED(nodeData);
    Q_UNUSED(index);
}

QWidget* ScriptNodeModel::embeddedWidget()
{
    if (!_widget) {
        QWidget* w = new QWidget();
        QVBoxLayout* layout = new QVBoxLayout(w);
        layout->setContentsMargins(4, 4, 4, 4);

        QLabel* label = new QLabel("Script Code:");
        label->setStyleSheet("font-size:10px; color:#888;");

        _editScript = new QTextEdit();
        _editScript->setPlaceholderText(
            "// Input ports: $energy, $threshold\n"
            "// Output ports: $energyOK\n"
            "// Persist vars: @totalCount\n"
            "// \n"
            "// $energyOK = $energy > $threshold;\n"
            "// @totalCount = @totalCount + 1;\n");
        _editScript->setMaximumHeight(120);
        _editScript->setStyleSheet("font-family: Consolas, monospace; font-size: 10px;");

        layout->addWidget(label);
        layout->addWidget(_editScript);

        connect(_editScript, &QTextEdit::textChanged,
                [this]() { emit dataUpdated(0); });

        _widget = w;
    }
    return _widget;
}

QString ScriptNodeModel::script() const
{
    return _editScript ? _editScript->toPlainText() : "";
}

QJsonObject ScriptNodeModel::save() const
{
    QJsonObject obj = NodeDataModel::save();

    // 保存脚本代码
    obj["script"] = script();

    // 保存输入端口
    QJsonArray inputs;
    for (const auto& p : m_inputPorts) {
        QJsonObject po;
        po["name"] = p.name;
        po["type"] = p.type;
        po["direction"] = p.direction;
        if (!p.description.isEmpty()) po["description"] = p.description;
        inputs.append(po);
    }
    obj["inputPorts"] = inputs;

    // 保存输出端口
    QJsonArray outputs;
    for (const auto& p : m_outputPorts) {
        QJsonObject po;
        po["name"] = p.name;
        po["type"] = p.type;
        po["direction"] = p.direction;
        if (!p.description.isEmpty()) po["description"] = p.description;
        outputs.append(po);
    }
    obj["outputPorts"] = outputs;

    // 保存持久变量
    QJsonArray persists;
    for (const auto& v : m_persistVars) {
        QJsonObject po;
        po["name"] = v.name;
        po["type"] = v.type;
        if (v.defaultValue.isValid()) po["default"] = QJsonValue::fromVariant(v.defaultValue);
        if (!v.description.isEmpty()) po["description"] = v.description;
        persists.append(po);
    }
    obj["persistVars"] = persists;

    return obj;
}

void ScriptNodeModel::restore(QJsonObject const &p)
{
    // 恢复脚本代码
    if (p.contains("script")) {
        QString code = p["script"].toString();
        if (_editScript) _editScript->setPlainText(code);
    }

    // 恢复输入端口
    m_inputPorts.clear();
    QJsonArray inputs = p["inputPorts"].toArray();
    for (const auto& val : inputs) {
        QJsonObject po = val.toObject();
        ScriptPort port;
        port.name = po["name"].toString();
        port.type = po["type"].toString("flow");
        port.direction = "input";
        port.description = po["description"].toString();
        m_inputPorts.append(port);
    }

    // 恢复输出端口
    m_outputPorts.clear();
    QJsonArray outputs = p["outputPorts"].toArray();
    for (const auto& val : outputs) {
        QJsonObject po = val.toObject();
        ScriptPort port;
        port.name = po["name"].toString();
        port.type = po["type"].toString("flow");
        port.direction = "output";
        port.description = po["description"].toString();
        m_outputPorts.append(port);
    }

    // 恢复持久变量
    m_persistVars.clear();
    QJsonArray persists = p["persistVars"].toArray();
    for (const auto& val : persists) {
        QJsonObject po = val.toObject();
        ScriptPersistVar v;
        v.name = po["name"].toString();
        v.type = po["type"].toString("double");
        v.defaultValue = po["default"].toVariant();
        v.description = po["description"].toString();
        m_persistVars.append(v);
    }
}

// ========== 端口管理 ==========

void ScriptNodeModel::addInputPort(const QString& name, const QString& type, const QString& desc)
{
    ScriptPort port;
    port.name = name;
    port.type = type;
    port.direction = "input";
    port.description = desc;
    m_inputPorts.append(port);
}

void ScriptNodeModel::addOutputPort(const QString& name, const QString& type, const QString& desc)
{
    ScriptPort port;
    port.name = name;
    port.type = type;
    port.direction = "output";
    port.description = desc;
    m_outputPorts.append(port);
}

void ScriptNodeModel::addPersistVar(const QString& name, const QString& type,
                                      const QVariant& defaultValue, const QString& desc)
{
    ScriptPersistVar v;
    v.name = name;
    v.type = type;
    v.defaultValue = defaultValue;
    v.description = desc;
    m_persistVars.append(v);
}

void ScriptNodeModel::clearPorts()
{
    m_inputPorts.clear();
    m_outputPorts.clear();
    m_persistVars.clear();
}
