#pragma once
#include <QColor>
#include <QGraphicsItem>
#include <QLineF>

class NodeItem;

// Ребро родитель -> ребёнок. Геометрия пересчитывается из текущих положений узлов
// на каждом кадре, поэтому ребро «тянется» за узлами во время поворотов.
class EdgeItem : public QGraphicsItem {
public:
    EdgeItem(NodeItem* parent, NodeItem* child, int slot, int count, const QColor& color);

    void setSlot(int slot, int count) { slot_ = slot; count_ = count; }
    void startFade(qreal to) { fadeFrom_ = fade_; fadeTo_ = to; }
    qreal fadeTarget() const { return fadeTo_; }
    qreal fadeNow() const { return fade_; }
    void applyProgress(qreal e);
    void updateGeometry();

    QRectF boundingRect() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) override;

private:
    NodeItem* p_;
    NodeItem* c_;
    int slot_, count_;
    QColor color_;
    QLineF line_;
    qreal fade_ = 0, fadeFrom_ = 0, fadeTo_ = 1;
};
