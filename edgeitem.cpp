#include "edgeitem.h"
#include <QPainter>
#include <algorithm>
#include "easing.h"
#include "nodeitem.h"

EdgeItem::EdgeItem(NodeItem* parent, NodeItem* child, int slot, int count, const QColor& color)
    : p_(parent), c_(child), slot_(slot), count_(count), color_(color) {
    setZValue(-1);
    setOpacity(0);
    updateGeometry();
}

void EdgeItem::updateGeometry() {
    prepareGeometryChange();
    line_ = QLineF(p_->bottomAnchor(slot_, count_), c_->topAnchor());
    update();
}

void EdgeItem::applyProgress(qreal e) {
    fade_ = easing::lerp(fadeFrom_, fadeTo_, e);
    setOpacity(fade_ * std::min(p_->opacity(), c_->opacity()));
    updateGeometry();
}

QRectF EdgeItem::boundingRect() const {
    return QRectF(line_.p1(), line_.p2()).normalized().adjusted(-3, -3, 3, 3);
}

void EdgeItem::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(QPen(color_, 2, Qt::SolidLine, Qt::RoundCap));
    painter->drawLine(line_);
}
