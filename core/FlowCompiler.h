#ifndef FLOWCOMPILER_H
#define FLOWCOMPILER_H

#include <QList>
#include <QMap>
#include <QSet>
#include <QUuid>
#include <QVector>
#include "core/FlowGraph.h"

struct CompiledFlowStep {
    QUuid nodeId;
    QString nodeType;
    QVariantMap parameters;
    int timeoutMs = 0;
    QString caption;
    int sequenceIndex = 0;
    QList<int> nextStepIndices;
    QList<int> prevStepIndices;
    bool isBranchPoint = false;
    bool isMergePoint = false;
    QString stationName;
};

struct CompiledFlow {
    QString name;
    QList<CompiledFlowStep> steps;
    QMap<QUuid, int> nodeIdToStepIndex;

    int findStepIndex(const QUuid& nodeId) const {
        auto it = nodeIdToStepIndex.find(nodeId);
        if (it != nodeIdToStepIndex.end()) return it.value();
        return -1;
    }

    const CompiledFlowStep* findStep(const QUuid& nodeId) const {
        int idx = findStepIndex(nodeId);
        if (idx >= 0 && idx < steps.size()) return &steps[idx];
        return nullptr;
    }
};

class FlowCompiler {
public:
    static CompiledFlow compile(const FlowGraphData& graph) {
        CompiledFlow flow;
        flow.name = graph.name;

        if (graph.nodes.isEmpty()) return flow;

        QSet<QUuid> visited;
        QList<QUuid> processingQueue;

        for (const auto& node : graph.nodes) {
            bool hasIncoming = false;
            for (const auto& conn : graph.connections) {
                if (conn.destNodeId == node.id) {
                    hasIncoming = true;
                    break;
                }
            }
            if (!hasIncoming) {
                processingQueue.append(node.id);
            }
        }

        if (processingQueue.isEmpty()) {
            processingQueue.append(graph.nodes.first().id);
        }

        QSet<QUuid> queued;
        for (const auto& id : processingQueue) queued.insert(id);

        while (!processingQueue.isEmpty()) {
            QUuid nodeId = processingQueue.takeFirst();
            if (visited.contains(nodeId)) continue;
            visited.insert(nodeId);

            const FlowNode* node = graph.findNode(nodeId);
            if (!node) continue;

            CompiledFlowStep step;
            step.nodeId = nodeId;
            step.nodeType = node->nodeType;
            step.parameters = node->parameters;
            step.timeoutMs = node->timeoutMs;
            step.caption = node->caption;
            step.sequenceIndex = flow.steps.size();
            step.stationName = node->parameters.value("station", "").toString();

            flow.steps.append(step);
            flow.nodeIdToStepIndex[nodeId] = step.sequenceIndex;

            QList<FlowConnection> outs = graph.outgoingConnections(nodeId);
            if (outs.size() > 1) {
                flow.steps.last().isBranchPoint = true;
            }

            for (const auto& conn : outs) {
                if (!queued.contains(conn.destNodeId)) {
                    processingQueue.append(conn.destNodeId);
                    queued.insert(conn.destNodeId);
                }
            }
        }

        for (int i = 0; i < flow.steps.size(); i++) {
            const QUuid& nodeId = flow.steps[i].nodeId;
            int incomingCount = 0;
            for (const auto& conn : graph.connections) {
                if (conn.destNodeId == nodeId) {
                    int srcIdx = flow.findStepIndex(conn.sourceNodeId);
                    if (srcIdx >= 0) {
                        flow.steps[srcIdx].nextStepIndices.append(i);
                        flow.steps[i].prevStepIndices.append(srcIdx);
                    }
                    incomingCount++;
                }
            }
            if (incomingCount > 1) {
                flow.steps[i].isMergePoint = true;
            }
        }

        return flow;
    }
};

#endif