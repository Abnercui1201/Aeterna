#ifndef STATIONTREEWIDGET_H
#define STATIONTREEWIDGET_H

#include <QWidget>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QMenu>
#include <QInputDialog>
#include <QMessageBox>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QMutex>

struct FlowTreeNode {
    QString id;
    QString name;
    QString type; // "station_group" | "station" | "parallel_task"
    QList<FlowTreeNode*> children;
    FlowTreeNode* parent = nullptr;
    QString flowJson; // 存储对应的流程JSON
    
    ~FlowTreeNode() {
        qDeleteAll(children);
    }
};

class StationTreeWidget : public QWidget {
    Q_OBJECT
public:
    explicit StationTreeWidget(QWidget* parent = nullptr);
    ~StationTreeWidget();

    FlowTreeNode* root() const { return m_root; }
    FlowTreeNode* selectedNode() const;
    FlowTreeNode* findNodeById(const QString& id, FlowTreeNode* current = nullptr);
    
    void loadFromJson(const QJsonObject& json);
    QJsonObject saveToJson() const;
    
    void addStationGroup(const QString& name);
    void addStation(FlowTreeNode* parent, const QString& name);
    void addParallelTask(FlowTreeNode* parent, const QString& name);
    void removeNode(FlowTreeNode* node);

private:
    FlowTreeNode* loadNodeFromJson(const QJsonObject& json, FlowTreeNode* parent);
    QJsonObject saveNodeToJson(FlowTreeNode* node) const;
    
signals:
    void nodeSelected(FlowTreeNode* node);
    void nodeDoubleClicked(FlowTreeNode* node);
    void structureChanged();

public slots:
    void onItemClicked(QTreeWidgetItem* item, int column);
    void onItemDoubleClicked(QTreeWidgetItem* item, int column);
    void onContextMenuRequested(const QPoint& pos);
    void onAddStationGroup();
    void onAddStation();
    void onAddParallelTask();
    void onRemoveNode();
    void onRenameNode();

private:
    void setupUI();
    void createContextMenu();
    QTreeWidgetItem* createTreeItem(FlowTreeNode* node);
    void populateTree(FlowTreeNode* node, QTreeWidgetItem* parentItem);
    QTreeWidgetItem* findTreeItemById(const QString& id);
    QString generateId();
    
    QTreeWidget* m_tree;
    QPushButton* m_btnAddGroup;
    QPushButton* m_btnAddStation;
    QPushButton* m_btnAddParallel;
    QPushButton* m_btnRemove;
    QMenu* m_contextMenu;
    
    FlowTreeNode* m_root;
    QMap<QString, QTreeWidgetItem*> m_treeItems;
    QMutex m_loadMutex;
    int m_idCounter = 0;
};

#endif // STATIONTREEWIDGET_H
