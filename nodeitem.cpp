#include "nodeitem.h"
#include <QFont>
#include <algorithm>
#include <QGraphicsSceneMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include "appsettings.h"
#include "easing.h"
#include "treescene.h"
#include <QCursor>

namespace {
QColor mix(const QColor& a, const QColor& b, qreal t) {
    return QColor::fromRgbF(easing::lerp(a.redF(), b.redF(), t), easing::lerp(a.greenF(), b.greenF(), t),
                            easing::lerp(a.blueF(), b.blueF(), t));
}
const QColor kFocus("#ffb300");
const QColor kDanger("#e53935");
}

NodeItem::NodeItem(int id) : id_(id) {
    setZValue(1);
    setAcceptedMouseButtons(Qt::LeftButton);
    setCursor(Qt::PointingHandCursor);
}

double NodeItem::width() const { return nodeWidthFor(multi_, static_cast<int>(keys_.size())); }

void NodeItem::setContent(const SnapNode& sn, bool multi, const QColor& fill) {
    prepareGeometryChange();
    keys_ = sn.keys;
    tag_ = QString::fromStdString(sn.tag);
    multi_ = multi;
    if (!initialized_) {
        fillNow_ = fillFrom_ = fillTo_ = fill;
        initialized_ = true;
    } else {
        fillFrom_ = fillNow_;
        fillTo_ = fill;
    }
    update();
}

void NodeItem::setHighlight(Hl h, const std::vector<int>& keys) {
    hl_ = h;
    hlKeys_ = keys;
    update();
}

void NodeItem::startTransition(const QPointF& to, qreal opacityTo, qreal scaleTo) {
    posFrom_ = pos();
    posTo_ = to;
    opFrom_ = opacity();
    opTo_ = opacityTo;
    scFrom_ = scale();
    scTo_ = scaleTo;
}

void NodeItem::applyProgress(qreal e) {
    setPos(easing::lerp(posFrom_.x(), posTo_.x(), e), easing::lerp(posFrom_.y(), posTo_.y(), e));
    setOpacity(easing::lerp(opFrom_, opTo_, e));
    setScale(easing::lerp(scFrom_, scTo_, e));
    fillNow_ = mix(fillFrom_, fillTo_, e);
    update();
}

QPointF NodeItem::topAnchor() const {
    return mapToScene(QPointF(0, -settings().nodeRadius));
}

QPointF NodeItem::bottomAnchor(int slot, int count) const {
    const AppSettings& s = settings();
    double x = 0;
    if (multi_ && count == static_cast<int>(keys_.size()) + 1)
        x = -width() / 2 + s.cellPad + slot * s.cellWidth;   // ребро выходит из «щели» между ключами
    return mapToScene(QPointF(x, s.nodeRadius));
}

QRectF NodeItem::boundingRect() const {
    const double R = settings().nodeRadius;
    const double w = width();
    return QRectF(-w / 2 - 6, -R - 18, w + 46, 2 * R + 24);
}

QPainterPath NodeItem::shape() const {
    const double R = settings().nodeRadius;
    const double w = width();
    QPainterPath p;
    if (multi_) p.addRoundedRect(QRectF(-w / 2, -R, w, 2 * R), 8, 8);
    else p.addEllipse(QRectF(-w / 2, -R, w, 2 * R));
    return p;
}

void NodeItem::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
    const AppSettings& s = settings();
    const double R = s.nodeRadius;
    const double w = width();
    const QRectF r(-w / 2, -R, w, 2 * R);

    painter->setRenderHint(QPainter::Antialiasing);
    QColor fill = fillNow_;
    QPen pen(fill.darker(150), 2);
    if (hl_ == Hl::Focus) pen = QPen(kFocus, 4);
    else if (hl_ == Hl::Danger) { pen = QPen(kDanger, 4); if (!multi_) fill = mix(fill, kDanger, 0.35); }

    painter->setPen(pen);
    painter->setBrush(fill);
    if (multi_) painter->drawRoundedRect(r, 8, 8);
    else painter->drawEllipse(r);

    QFont f = painter->font();
    f.setPixelSize(13);
    f.setBold(true);
    painter->setFont(f);

    if (!multi_) {
        painter->setPen(Qt::white);
        if (!keys_.empty()) painter->drawText(r, Qt::AlignCenter, QString::number(keys_[0]));
    } else {
        for (size_t i = 0; i < keys_.size(); ++i) {
            const QRectF cell(-w / 2 + s.cellPad + i * s.cellWidth, -R + 2, s.cellWidth, 2 * R - 4);
            if (std::find(hlKeys_.begin(), hlKeys_.end(), keys_[i]) != hlKeys_.end() && hl_ != Hl::None) {
                QColor hc = (hl_ == Hl::Danger) ? kDanger : kFocus;
                painter->setPen(Qt::NoPen);
                painter->setBrush(hc);
                painter->drawRoundedRect(cell.adjusted(1, 1, -1, -1), 6, 6);
            }
            if (i > 0) {
                painter->setPen(QPen(QColor(255, 255, 255, 120), 1));
                painter->drawLine(QPointF(cell.left(), -R + 8), QPointF(cell.left(), R - 8));
            }
            painter->setPen(Qt::white);
            painter->drawText(cell, Qt::AlignCenter, QString::number(keys_[i]));
        }
    }

    if (!tag_.isEmpty()) {
        QFont tf = painter->font();
        tf.setPixelSize(11);
        tf.setBold(false);
        painter->setFont(tf);
        painter->setPen(QColor(70, 70, 70));
        painter->drawText(QRectF(r.right() - 6, r.top() - 17, 40, 14), Qt::AlignLeft | Qt::AlignVCenter, tag_);
    }
}

void NodeItem::mousePressEvent(QGraphicsSceneMouseEvent* event) {
    event->accept();
    if (dying_ || keys_.empty()) return;
    int idx = 0;
    if (multi_) {
        const AppSettings& s = settings();
        idx = static_cast<int>((event->pos().x() - (-width() / 2 + s.cellPad)) / s.cellWidth);
        idx = std::max(0, std::min(idx, static_cast<int>(keys_.size()) - 1));
    }
    if (auto* ts = qobject_cast<TreeScene*>(scene())) ts->notifyKeyClicked(keys_[idx], event->screenPos());
}
