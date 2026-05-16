#ifndef MULTISTATIONFLOWEDITOR_H
#define MULTISTATIONFLOWEDITOR_H

#include <QWidget>
#include <QSplitter>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QStackedWidget>
#include "ui/StationTreeWidget.h"
#include "ui/FlowEditorWidget.h"

class StationGroupExecutor;

class MultiStationFlowEditor : public QWidget {
    Q_OBJECT
public:
    explicit MultiStationFlowEditor(QWidget* parent = nullptr);
    ~MultiStationFlowEditor();

    void setStationGroupExecutor(StationGroupExecutor* executor);
    
    QJsonObject exportToJson() const;
    void importFromJson(const QJsonObject& json);

signals:
    void flowCompiled();
    void flowExecuted();

private slots:
    void onNodeSelected(FlowTreeNode* node);
    void onNodeDoubleClicked(FlowTreeNode* node);
    void onStructureChanged();
    void onCompilationStarted();
    void onCompilationFinished(bool success, const QString& message);
    void onExecutionStarted();
    void onExecutionStopped();

private:
    void setupUI();
    FlowEditorWidget* getOrCreateFlowEditor(FlowTreeNode* node);
    
    StationTreeWidget* m_treeWidget;
    QStackedWidget* m_flowEditors;
    FlowEditorWidget* m_defaultEditor;
    StationGroupExecutor* m_executor;
    QMap<QString, FlowEditorWidget*> m_flowEditorsMap;
};

#endif // MULTISTATIONFLOWEDITOR_H
