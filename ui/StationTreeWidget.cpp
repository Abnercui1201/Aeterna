#include "ui/StationTreeWidget.h"
#include <QJsonArray>
#include <QJsonObject>

StationTreeWidget::StationTreeWidget(QWidget* parent)
    : QWidget(parent)
    , m_root(new FlowTreeNode())
{
    m_root->id = generateId();
    m_root->name = "Station Groups";
    m_root->type = "station_group";
    
    setupUI();
    createContextMenu();
    
    // 添加默认根节点
    QTreeWidgetItem* rootItem = createTreeItem(m_root);
    m_tree->addTopLevelItem(rootItem);
    m_tree->expandAll();
}

StationTreeWidget::~StationTreeWidget()
{
    delete m_root;
}

void StationTreeWidget::setupUI()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    
    // 工具栏
    QHBoxLayout* toolbar = new QHBoxLayout();
    m_btnAddGroup = new QPushButton("+ Group");
    m_btnAddStation = new QPushButton("+ Station");
    m_btnAddParallel = new QPushButton("+ Parallel");
    m_btnRemove = new QPushButton("- Remove");
    
    toolbar->addWidget(m_btnAddGroup);
    toolbar->addWidget(m_btnAddStation);
    toolbar->addWidget(m_btnAddParallel);
    toolbar->addWidget(m_btnRemove);
    toolbar->addStretch();
    
    layout->addLayout(toolbar);
    
    // 树形控件
    m_tree = new QTreeWidget(this);
    m_tree->setHeaderHidden(true);
    m_tree->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tree->setDragEnabled(true);
    m_tree->setAcceptDrops(true);
    m_tree->setDropIndicatorShown(true);
    m_tree->setContextMenuPolicy(Qt::CustomContextMenu);
    
    connect(m_tree, &QTreeWidget::itemClicked, this, &StationTreeWidget::onItemClicked);
    connect(m_tree, &QTreeWidget::itemDoubleClicked, this, &StationTreeWidget::onItemDoubleClicked);
    connect(m_tree, &QTreeWidget::customContextMenuRequested, this, &StationTreeWidget::onContextMenuRequested);
    
    connect(m_btnAddGroup, &QPushButton::clicked, this, &StationTreeWidget::onAddStationGroup);
    connect(m_btnAddStation, &QPushButton::clicked, this, &StationTreeWidget::onAddStation);
    connect(m_btnAddParallel, &QPushButton::clicked, this, &StationTreeWidget::onAddParallelTask);
    connect(m_btnRemove, &QPushButton::clicked, this, &StationTreeWidget::onRemoveNode);
    
    layout->addWidget(m_tree);
}

void StationTreeWidget::createContextMenu()
{
    m_contextMenu = new QMenu(this);
    m_contextMenu->addAction("Add Station Group", this, &StationTreeWidget::onAddStationGroup);
    m_contextMenu->addAction("Add Station", this, &StationTreeWidget::onAddStation);
    m_contextMenu->addAction("Add Parallel Task", this, &StationTreeWidget::onAddParallelTask);
    m_contextMenu->addSeparator();
    m_contextMenu->addAction("Rename", this, &StationTreeWidget::onRenameNode);
    m_contextMenu->addAction("Remove", this, &StationTreeWidget::onRemoveNode);
}

QTreeWidgetItem* StationTreeWidget::createTreeItem(FlowTreeNode* node)
{
    QString icon = "📁";
    if (node->type == "station") icon = "🔧";
    else if (node->type == "parallel_task") icon = "⚡";
    
    QTreeWidgetItem* item = new QTreeWidgetItem();
    item->setText(0, icon + " " + node->name);
    item->setData(0, Qt::UserRole, node->id);
    m_treeItems[node->id] = item;
    
    // 递归添加子节点
    for (FlowTreeNode* child : node->children) {
        QTreeWidgetItem* childItem = createTreeItem(child);
        item->addChild(childItem);
    }
    
    return item;
}

void StationTreeWidget::populateTree(FlowTreeNode* node, QTreeWidgetItem* parentItem)
{
    for (FlowTreeNode* child : node->children) {
        QTreeWidgetItem* childItem = createTreeItem(child);
        parentItem->addChild(childItem);
        populateTree(child, childItem);
    }
}

FlowTreeNode* StationTreeWidget::findNodeById(const QString& id, FlowTreeNode* current)
{
    if (!current) current = m_root;
    if (current->id == id) return current;
    
    for (FlowTreeNode* child : current->children) {
        FlowTreeNode* found = findNodeById(id, child);
        if (found) return found;
    }
    return nullptr;
}

QTreeWidgetItem* StationTreeWidget::findTreeItemById(const QString& id)
{
    return m_treeItems.value(id, nullptr);
}

QString StationTreeWidget::generateId()
{
    return QString("node_%1").arg(++m_idCounter);
}

FlowTreeNode* StationTreeWidget::selectedNode() const
{
    QList<QTreeWidgetItem*> selected = m_tree->selectedItems();
    if (selected.isEmpty()) return nullptr;
    
    QString id = selected.first()->data(0, Qt::UserRole).toString();
    return findNodeById(id);
}

void StationTreeWidget::loadFromJson(const QJsonObject& json)
{
    QMutexLocker locker(&m_loadMutex);
    
    m_tree->clear();
    m_treeItems.clear();
    delete m_root;
    
    m_root = new FlowTreeNode();
    m_root->id = json.value("id").toString(generateId());
    m_root->name = json.value("name").toString("Station Groups");
    m_root->type = json.value("type").toString("station_group");
    
    QJsonArray childrenArray = json.value("children").toArray();
    for (const QJsonValue& val : childrenArray) {
        QJsonObject childJson = val.toObject();
        FlowTreeNode* child = loadNodeFromJson(childJson, m_root);
        if (child) {
            m_root->children.append(child);
        }
    }
    
    QTreeWidgetItem* rootItem = createTreeItem(m_root);
    m_tree->addTopLevelItem(rootItem);
    m_tree->expandAll();
    
    emit structureChanged();
}

FlowTreeNode* StationTreeWidget::loadNodeFromJson(const QJsonObject& json, FlowTreeNode* parent)
{
    FlowTreeNode* node = new FlowTreeNode();
    node->id = json.value("id").toString(generateId());
    node->name = json.value("name").toString("Unknown");
    node->type = json.value("type").toString("station");
    node->flowJson = json.value("flowJson").toString();
    node->parent = parent;
    
    QJsonArray childrenArray = json.value("children").toArray();
    for (const QJsonValue& val : childrenArray) {
        QJsonObject childJson = val.toObject();
        FlowTreeNode* child = loadNodeFromJson(childJson, node);
        if (child) {
            node->children.append(child);
        }
    }
    
    return node;
}

QJsonObject StationTreeWidget::saveToJson() const
{
    return saveNodeToJson(m_root);
}

QJsonObject StationTreeWidget::saveNodeToJson(FlowTreeNode* node) const
{
    if (!node) return QJsonObject();
    
    QJsonObject json;
    json["id"] = node->id;
    json["name"] = node->name;
    json["type"] = node->type;
    json["flowJson"] = node->flowJson;
    
    QJsonArray children;
    for (FlowTreeNode* child : node->children) {
        children.append(saveNodeToJson(child));
    }
    json["children"] = children;
    
    return json;
}

void StationTreeWidget::addStationGroup(const QString& name)
{
    FlowTreeNode* node = new FlowTreeNode();
    node->id = generateId();
    node->name = name;
    node->type = "station_group";
    node->parent = m_root;
    
    m_root->children.append(node);
    
    QTreeWidgetItem* parentItem = findTreeItemById(m_root->id);
    if (parentItem) {
        QTreeWidgetItem* item = createTreeItem(node);
        parentItem->addChild(item);
        m_tree->expandItem(parentItem);
    }
    
    emit structureChanged();
}

void StationTreeWidget::addStation(FlowTreeNode* parent, const QString& name)
{
    if (!parent) return;
    
    FlowTreeNode* node = new FlowTreeNode();
    node->id = generateId();
    node->name = name;
    node->type = "station";
    node->parent = parent;
    
    parent->children.append(node);
    
    QTreeWidgetItem* parentItem = findTreeItemById(parent->id);
    if (parentItem) {
        QTreeWidgetItem* item = createTreeItem(node);
        parentItem->addChild(item);
        m_tree->expandItem(parentItem);
    }
    
    emit structureChanged();
}

void StationTreeWidget::addParallelTask(FlowTreeNode* parent, const QString& name)
{
    if (!parent) return;
    
    FlowTreeNode* node = new FlowTreeNode();
    node->id = generateId();
    node->name = name;
    node->type = "parallel_task";
    node->parent = parent;
    
    parent->children.append(node);
    
    QTreeWidgetItem* parentItem = findTreeItemById(parent->id);
    if (parentItem) {
        QTreeWidgetItem* item = createTreeItem(node);
        parentItem->addChild(item);
        m_tree->expandItem(parentItem);
    }
    
    emit structureChanged();
}

void StationTreeWidget::removeNode(FlowTreeNode* node)
{
    if (!node || node == m_root) return;
    
    // 从父节点移除
    if (node->parent) {
        node->parent->children.removeAll(node);
    }
    
    // 从树控件移除
    QTreeWidgetItem* item = findTreeItemById(node->id);
    if (item) {
        QTreeWidgetItem* parentItem = item->parent();
        if (parentItem) {
            parentItem->removeChild(item);
        } else {
            m_tree->takeTopLevelItem(m_tree->indexOfTopLevelItem(item));
        }
        delete item;
    }
    
    m_treeItems.remove(node->id);
    delete node;
    
    emit structureChanged();
}

void StationTreeWidget::onItemClicked(QTreeWidgetItem* item, int column)
{
    Q_UNUSED(column);
    QString id = item->data(0, Qt::UserRole).toString();
    FlowTreeNode* node = findNodeById(id);
    if (node) {
        emit nodeSelected(node);
    }
}

void StationTreeWidget::onItemDoubleClicked(QTreeWidgetItem* item, int column)
{
    Q_UNUSED(column);
    QString id = item->data(0, Qt::UserRole).toString();
    FlowTreeNode* node = findNodeById(id);
    if (node) {
        emit nodeDoubleClicked(node);
    }
}

void StationTreeWidget::onContextMenuRequested(const QPoint& pos)
{
    m_contextMenu->exec(m_tree->mapToGlobal(pos));
}

void StationTreeWidget::onAddStationGroup()
{
    bool ok;
    QString name = QInputDialog::getText(this, "Add Station Group", "Group name:", QLineEdit::Normal, "New Group", &ok);
    if (ok && !name.isEmpty()) {
        addStationGroup(name);
    }
}

void StationTreeWidget::onAddStation()
{
    FlowTreeNode* selected = selectedNode();
    if (!selected) {
        selected = m_root;
    }
    
    bool ok;
    QString name = QInputDialog::getText(this, "Add Station", "Station name:", QLineEdit::Normal, "New Station", &ok);
    if (ok && !name.isEmpty()) {
        addStation(selected, name);
    }
}

void StationTreeWidget::onAddParallelTask()
{
    FlowTreeNode* selected = selectedNode();
    if (!selected) {
        selected = m_root;
    }
    
    bool ok;
    QString name = QInputDialog::getText(this, "Add Parallel Task", "Task name:", QLineEdit::Normal, "New Task", &ok);
    if (ok && !name.isEmpty()) {
        addParallelTask(selected, name);
    }
}

void StationTreeWidget::onRemoveNode()
{
    FlowTreeNode* selected = selectedNode();
    if (!selected || selected == m_root) {
        QMessageBox::warning(this, "Remove", "Cannot remove root node!");
        return;
    }
    
    if (QMessageBox::question(this, "Remove", QString("Remove '%1' and all its children?").arg(selected->name)) == QMessageBox::Yes) {
        removeNode(selected);
    }
}

void StationTreeWidget::onRenameNode()
{
    FlowTreeNode* selected = selectedNode();
    if (!selected) return;
    
    bool ok;
    QString name = QInputDialog::getText(this, "Rename", "New name:", QLineEdit::Normal, selected->name, &ok);
    if (ok && !name.isEmpty()) {
        selected->name = name;
        QTreeWidgetItem* item = findTreeItemById(selected->id);
        if (item) {
            QString icon = "📁";
            if (selected->type == "station") icon = "🔧";
            else if (selected->type == "parallel_task") icon = "⚡";
            item->setText(0, icon + " " + name);
        }
        emit structureChanged();
    }
}
