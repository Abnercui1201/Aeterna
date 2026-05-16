#ifndef SCRIPTNODEMODEL_H
#define SCRIPTNODEMODEL_H

#include "FlowBaseNodeModel.h"
#include <QTextEdit>
#include <QVBoxLayout>
#include <QLabel>
#include <QJsonObject>
#include <QJsonArray>
#include <QMap>

// 脚本节点端口声明
struct ScriptPort {
    QString name;
    QString type;      // "bool", "int", "double", "string"
    QString direction; // "input", "output"
    QString description;
};

// 脚本节点持久变量声明
struct ScriptPersistVar {
    QString name;
    QString type;      // "bool", "int", "double", "string"
    QVariant defaultValue;
    QString description;
};

class ScriptNodeModel : public FlowBaseNodeModel
{
    Q_OBJECT
public:
    ScriptNodeModel();
    ~ScriptNodeModel();

    // 节点元信息
    QString caption() const override { return QStringLiteral("脚本编程"); }
    QString name() const override { return QStringLiteral("ScriptNode"); }

    // 端口数 = 输入数 + 输出数 + 默认的 1 流输入 + 1 流输出
    unsigned int nPorts(PortType portType) const override;

    // 端口数据类型
    NodeDataType dataType(PortType portType, PortIndex index) const override;
    // 端口名称（显示用）
    QString portCaption(PortType portType, PortIndex index) const;

    // 输入/输出数据
    std::shared_ptr<QtNodes::NodeData> outData(PortIndex index) override;
    void setInData(std::shared_ptr<QtNodes::NodeData> nodeData, PortIndex index) override;

    // UI
    QWidget *embeddedWidget() override;

    // 序列化
    QJsonObject save() const override;
    void restore(QJsonObject const &p) override;

    // ========== 端口管理 ==========
    void addInputPort(const QString& name, const QString& type, const QString& desc = "");
    void addOutputPort(const QString& name, const QString& type, const QString& desc = "");
    void addPersistVar(const QString& name, const QString& type,
                       const QVariant& defaultValue = QVariant(),
                       const QString& desc = "");
    void clearPorts();

    const QVector<ScriptPort>& inputPorts() const { return m_inputPorts; }
    const QVector<ScriptPort>& outputPorts() const { return m_outputPorts; }
    const QVector<ScriptPersistVar>& persistVars() const { return m_persistVars; }

    // 设置/获取脚本代码
    void setScript(const QString& code) { if (_editScript) _editScript->setPlainText(code); }
    QString script() const;

    // 设置节点在 FlowGraph 中有 $ 变量时需要的外部数据源名称
    void setInputMapping(const QMap<QString, QString>& mapping) { m_inputMapping = mapping; }
    QMap<QString, QString> inputMapping() const { return m_inputMapping; }

private:
    QTextEdit* _editScript = nullptr;

    QVector<ScriptPort> m_inputPorts;
    QVector<ScriptPort> m_outputPorts;
    QVector<ScriptPersistVar> m_persistVars;

    // 输入映射：端口名 → 数据源表达式（如 "$Channel.xxx" / "$param.xxx"）
    QMap<QString, QString> m_inputMapping;
};

#endif // SCRIPTNODEMODEL_H
