#ifndef FLOWSERIALIZER_H
#define FLOWSERIALIZER_H

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include "core/FlowGraph.h"

class FlowSerializer {
public:
    static QJsonObject toJson(const FlowGraphData& graph) {
        QJsonObject obj;
        obj["name"] = graph.name;
        obj["version"] = 1;

        QJsonArray nodesArr;
        for (const auto& node : graph.nodes) {
            QJsonObject nodeObj;
            nodeObj["id"] = node.id.toString();
            nodeObj["nodeType"] = node.nodeType;
            nodeObj["caption"] = node.caption;
            nodeObj["posX"] = node.position.x();
            nodeObj["posY"] = node.position.y();
            nodeObj["timeoutMs"] = node.timeoutMs;

            QJsonObject params;
            for (auto it = node.parameters.begin(); it != node.parameters.end(); ++it) {
                params[it.key()] = QJsonValue::fromVariant(it.value());
            }
            nodeObj["parameters"] = params;
            nodesArr.append(nodeObj);
        }
        obj["nodes"] = nodesArr;

        QJsonArray connsArr;
        for (const auto& conn : graph.connections) {
            QJsonObject connObj;
            connObj["id"] = conn.id.toString();
            connObj["sourceNodeId"] = conn.sourceNodeId.toString();
            connObj["sourcePortIndex"] = conn.sourcePortIndex;
            connObj["destNodeId"] = conn.destNodeId.toString();
            connObj["destPortIndex"] = conn.destPortIndex;
            connsArr.append(connObj);
        }
        obj["connections"] = connsArr;

        return obj;
    }

    static FlowGraphData fromJson(const QJsonObject& obj) {
        FlowGraphData graph;
        graph.name = obj["name"].toString();

        QJsonArray nodesArr = obj["nodes"].toArray();
        for (const auto& val : nodesArr) {
            QJsonObject nodeObj = val.toObject();
            FlowNode node;
            node.id = QUuid(nodeObj["id"].toString());
            node.nodeType = nodeObj["nodeType"].toString();
            node.caption = nodeObj["caption"].toString();
            node.position = QPointF(nodeObj["posX"].toDouble(), nodeObj["posY"].toDouble());
            node.timeoutMs = nodeObj["timeoutMs"].toInt();

            QJsonObject params = nodeObj["parameters"].toObject();
            for (auto it = params.begin(); it != params.end(); ++it) {
                node.parameters[it.key()] = it.value().toVariant();
            }
            graph.nodes.append(node);
        }

        QJsonArray connsArr = obj["connections"].toArray();
        for (const auto& val : connsArr) {
            QJsonObject connObj = val.toObject();
            FlowConnection conn;
            conn.id = QUuid(connObj["id"].toString());
            conn.sourceNodeId = QUuid(connObj["sourceNodeId"].toString());
            conn.sourcePortIndex = connObj["sourcePortIndex"].toInt();
            conn.destNodeId = QUuid(connObj["destNodeId"].toString());
            conn.destPortIndex = connObj["destPortIndex"].toInt();
            graph.connections.append(conn);
        }

        return graph;
    }

    static QJsonDocument toDocument(const FlowGraphData& graph) {
        return QJsonDocument(toJson(graph));
    }

    static bool saveToFile(const FlowGraphData& graph, const QString& filePath) {
        QJsonDocument doc = toDocument(graph);
        QFile file(filePath);
        if (!file.open(QIODevice::WriteOnly)) return false;
        file.write(doc.toJson(QJsonDocument::Indented));
        file.close();
        return true;
    }

    static FlowGraphData loadFromFile(const QString& filePath) {
        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly)) return FlowGraphData();
        QByteArray data = file.readAll();
        file.close();

        QJsonParseError error;
        QJsonDocument doc = QJsonDocument::fromJson(data, &error);
        if (error.error != QJsonParseError::NoError) return FlowGraphData();

        return fromJson(doc.object());
    }
};

#endif