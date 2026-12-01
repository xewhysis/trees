#pragma once
#include <QColor>
#include <QGraphicsItem>
#include <QString>
#include <vector>
#include "snapshot.h"

// Узел на сцене: круг (бинарные деревья) или прямоугольник с ячейками (B-дерево).
// Клик по узлу/ячейке сообщает сцене ключ.
class NodeItem : public QGraphicsItem {
public:
    enum class Hl { None, Focus, Danger };

    explicit NodeItem(int id);

    int nodeId() const { return id_; }
    void setContent(const SnapNode& sn, bool multi, const QColor& fill);
    void setHighlight(Hl h, const std::vector<int>& keys);
    void startTransition(const QPointF& to, qreal opacityTo, qreal scaleTo);
    void applyProgress(qreal e);
    void markDying() { dying_ = true; }
    bool dying() const { return dying_; }

    QPointF bottomAnchor(int slot, int count) const;   // откуда выходит ребро к slot-му ребёнку
    QPointF topAnchor() const;                         // куда входит ребро от родителя

    QRectF boundingRect() const override;
    QPainterPath shape() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) override;

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;

private:
    double width() const;

    int id_;
    std::vector<int> keys_;
    QString tag_;
    bool multi_ = false;
    bool dying_ = false;
    bool initialized_ = false;

    Hl hl_ = Hl::None;
    std::vector<int> hlKeys_;

    QColor fillNow_, fillFrom_, fillTo_;
    QPointF posFrom_, posTo_;
    qreal opFrom_ = 1, opTo_ = 1, scFrom_ = 1, scTo_ = 1;
};
