#ifndef FLOWGRAPH_H
#define FLOWGRAPH_H

#include <QString>
#include <QList>
#include <QUuid>
#include <QPointF>
#include <QVariantMap>

struct FlowNode {
    QUuid id;
    QString nodeType;
    QString caption;
    QPointF position;
    QVariantMap parameters;
    int timeoutMs = 0;
};

struct FlowConnection {
    QUuid id;
    QUuid sourceNodeId;
    int sourcePortIndex;
    QUuid destNodeId;
    int destPortIndex;
};

struct FlowGraphData {
    QString name;
    QList<FlowNode> nodes;
    QList<FlowConnection> connections;

    FlowNode* findNode(const QUuid& id) {
        for (auto& n : nodes) {
            if (n.id == id) return &n;
        }
        return nullptr;
    }

    const FlowNode* findNode(const QUuid& id) const {
        for (const auto& n : nodes) {
            if (n.id == id) return &n;
        }
        return nullptr;
    }

    QList<FlowConnection> outgoingConnections(const QUuid& nodeId) const {
        QList<FlowConnection> result;
        for (const auto& c : connections) {
            if (c.sourceNodeId == nodeId) result.append(c);
        }
        return result;
    }

    QList<FlowConnection> outgoingConnections(const QUuid& nodeId, int port) const {
        QList<FlowConnection> result;
        for (const auto& c : connections) {
            if (c.sourceNodeId == nodeId && c.sourcePortIndex == port)
                result.append(c);
        }
        return result;
    }
};

#endif