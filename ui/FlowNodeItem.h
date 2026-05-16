#ifndef FLOWNODEITEM_H
#define FLOWNODEITEM_H

#include <QGraphicsRectItem>
#include <QGraphicsPathItem>
#include <QGraphicsSceneMouseEvent>
#include <QPainter>
#include <QPen>
#include <QFont>
#include <QUuid>
#include <QMap>
#include <QVariant>

class FlowNodeItem;

class FlowConnectionItem : public QGraphicsPathItem {
public:
    enum { Type = QGraphicsItem::UserType + 101 };
    int type() const override { return Type; }

    FlowConnectionItem(FlowNodeItem* source, FlowNodeItem* dest, QGraphicsItem* parent = nullptr);

    FlowNodeItem* sourceNode() const { return m_source; }
    FlowNodeItem* destNode() const { return m_dest; }

    void updatePath();

private:
    FlowNodeItem* m_source;
    FlowNodeItem* m_dest;
};

class FlowNodeItem : public QGraphicsRectItem {
public:
    enum { Type = QGraphicsItem::UserType + 100 };
    int type() const override { return Type; }

    static constexpr qreal NODE_WIDTH = 140;
    static constexpr qreal NODE_HEIGHT = 50;
    static constexpr qreal PORT_RADIUS = 5;

    FlowNodeItem(const QString& nodeType, const QString& caption, QGraphicsItem* parent = nullptr)
        : QGraphicsRectItem(0, 0, NODE_WIDTH, NODE_HEIGHT, parent)
        , m_nodeType(nodeType)
        , m_caption(caption)
        , m_nodeId(QUuid::createUuid()) {
        setFlag(QGraphicsItem::ItemIsMovable);
        setFlag(QGraphicsItem::ItemIsSelectable);
        setFlag(QGraphicsItem::ItemSendsGeometryChanges);
        setAcceptHoverEvents(true);
        setBrush(QColor(60, 63, 65));
        setPen(QPen(QColor(100, 100, 100), 2));
    }

    QUuid nodeId() const { return m_nodeId; }
    void setNodeId(const QUuid& id) { m_nodeId = id; }

    QString nodeType() const { return m_nodeType; }
    QString caption() const { return m_caption; }
    void setCaption(const QString& s) { m_caption = s; }

    QVariantMap& parameters() { return m_parameters; }
    const QVariantMap& parameters() const { return m_parameters; }

    QPointF inputPortPos() const { return pos() + QPointF(0, NODE_HEIGHT / 2); }
    QPointF outputPortPos() const { return pos() + QPointF(NODE_WIDTH, NODE_HEIGHT / 2); }

    QList<FlowConnectionItem*> inputConnections;
    QList<FlowConnectionItem*> outputConnections;

protected:
    void paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) override {
        painter->setPen(Qt::NoPen);
        if (isSelected()) {
            painter->setBrush(QColor(40, 80, 120));
        } else {
            painter->setBrush(hasFocus() ? QColor(50, 70, 95) : QColor(60, 63, 65));
        }
        painter->drawRoundedRect(rect(), 6, 6);

        painter->setPen(QPen(QColor(160, 160, 160), 1));
        painter->setFont(QFont("Segoe UI", 9, QFont::Bold));
        painter->drawText(QRectF(4, 2, NODE_WIDTH - 8, 16), Qt::AlignCenter, m_nodeType);

        painter->setPen(QPen(QColor(200, 200, 200), 1));
        painter->setFont(QFont("Segoe UI", 8));
        painter->drawText(QRectF(4, 18, NODE_WIDTH - 8, 28), Qt::AlignCenter, m_caption);

        painter->setPen(QPen(QColor(100, 200, 120), 1));
        painter->setBrush(QColor(100, 200, 120));
        painter->drawEllipse(outputPortPos() - QPointF(pos().x(), pos().y()) + QPointF(0, 0), PORT_RADIUS, PORT_RADIUS);

        painter->setPen(QPen(QColor(200, 150, 100), 1));
        painter->setBrush(QColor(200, 150, 100));
        painter->drawEllipse(inputPortPos() - QPointF(pos().x(), pos().y()), PORT_RADIUS, PORT_RADIUS);
    }

    QVariant itemChange(GraphicsItemChange change, const QVariant& value) override {
        if (change == ItemPositionHasChanged) {
            for (auto* conn : inputConnections) conn->updatePath();
            for (auto* conn : outputConnections) conn->updatePath();
        }
        return QGraphicsRectItem::itemChange(change, value);
    }

private:
    QString m_nodeType;
    QString m_caption;
    QUuid m_nodeId;
    QVariantMap m_parameters;
};

inline FlowConnectionItem::FlowConnectionItem(FlowNodeItem* source, FlowNodeItem* dest, QGraphicsItem* parent)
    : QGraphicsPathItem(parent)
    , m_source(source)
    , m_dest(dest) {
    setPen(QPen(QColor(200, 200, 100), 2));
    setZValue(-1);
    updatePath();
}

inline void FlowConnectionItem::updatePath() {
    if (!m_source || !m_dest) return;
    QPointF start = m_source->outputPortPos();
    QPointF end = m_dest->inputPortPos();
    QPainterPath path;
    path.moveTo(start);
    qreal dx = end.x() - start.x();
    qreal cp = qMax(qAbs(dx) * 0.5, 30.0);
    path.cubicTo(start + QPointF(cp, 0), end - QPointF(cp, 0), end);
    setPath(path);
}

#endif