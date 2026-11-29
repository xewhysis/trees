#include "treescene.h"
#include <QMetaObject>
#include <algorithm>
#include <unordered_set>
#include "easing.h"
#include "edgeitem.h"
#include "nodeitem.h"
#include "treelayout.h"

namespace {
quint64 edgeKey(int parent, int child) {
    return (quint64(quint32(parent)) << 32) | quint64(quint32(child));
}
}

TreeScene::TreeScene(QObject* parent) : QGraphicsScene(parent), theme_(themeFor(TreeType::Avl)) {
    setBackgroundBrush(theme_.background);
}

void TreeScene::setTheme(TreeType type) {
    theme_ = themeFor(type);
    setBackgroundBrush(theme_.background);
    clear();            // удаляет все элементы
    nodes_.clear();
    edges_.clear();
}

QColor TreeScene::fillFor(NodeColor c) const {
    switch (c) {
    case NodeColor::Red:   return theme_.red;
    case NodeColor::Black: return theme_.black;
    default:               return theme_.plain;
    }
}

void TreeScene::notifyKeyClicked(int key, const QPoint& globalPos) {
    // Меню откроется уже вне обработчика мыши: узел под курсором к тому моменту может исчезнуть.
    QMetaObject::invokeMethod(this, [this, key, globalPos] { emit keyClicked(key, globalPos); },
                              Qt::QueuedConnection);
}

void TreeScene::showStatic(const Snapshot& snap) {
    clear();
    nodes_.clear();
    edges_.clear();
    Step st;
    st.snap = snap;
    beginStep(st);
    setProgress(1.0);
    endStep();
}

void TreeScene::beginStep(const Step& st) {
    finishPending();
    const Snapshot& snap = st.snap;
    const LayoutResult lay = computeLayout(snap);
    const std::unordered_set<int> focus(st.focus.begin(), st.focus.end());

    // --- узлы ---
    for (const auto& kv : snap.nodes) {
        const int id = kv.first;
        const SnapNode& sn = kv.second;
        const QPointF target = lay.pos.at(id);
        NodeItem* it = nodes_.value(id, nullptr);
        if (!it) {                       // новый узел: появляется сразу на своём месте
            it = new NodeItem(id);
            addItem(it);
            nodes_.insert(id, it);
            it->setPos(target);
            it->setOpacity(0);
            it->setScale(0.3);
        }
        it->setContent(sn, snap.multiKey, fillFor(sn.color));
        NodeItem::Hl hl = NodeItem::Hl::None;
        if (focus.count(id)) hl = st.danger ? NodeItem::Hl::Danger : NodeItem::Hl::Focus;
        it->setHighlight(hl, st.focusKeys);
        it->startTransition(target, 1.0, 1.0);
    }
    // удалённые узлы остаются на месте и растворяются
    for (auto it = nodes_.begin(); it != nodes_.end(); ++it) {
        if (snap.nodes.count(it.key())) continue;
        NodeItem* n = it.value();
        n->markDying();
        n->startTransition(n->pos(), 0.0, 0.5);
    }

    // --- рёбра ---
    std::unordered_set<quint64> wanted;
    for (const auto& kv : snap.nodes) {
        const int cnt = static_cast<int>(kv.second.children.size());
        for (int slot = 0; slot < cnt; ++slot) {
            const int cid = kv.second.children[slot];
            if (cid < 0 || !snap.nodes.count(cid)) continue;
            const quint64 key = edgeKey(kv.first, cid);
            wanted.insert(key);
            EdgeItem* e = edges_.value(key, nullptr);
            if (!e) {
                e = new EdgeItem(nodes_.value(kv.first), nodes_.value(cid), slot, cnt, theme_.edge);
                addItem(e);
                edges_.insert(key, e);
            } else {
                e->setSlot(slot, cnt);
            }
            e->startFade(1.0);
        }
    }
    for (auto it = edges_.begin(); it != edges_.end(); ++it)
        if (!wanted.count(it.key())) it.value()->startFade(0.0);

    emit contentBoundsChanged(lay.bounds);
}

void TreeScene::setProgress(double t) {
    const double e = easing::easeInOutCubic(std::max(0.0, std::min(1.0, t)));
    for (NodeItem* n : nodes_) n->applyProgress(e);
    for (EdgeItem* ed : edges_) ed->applyProgress(e);   // после узлов: берёт их прозрачность
}

void TreeScene::finishPending() {
    setProgress(1.0);
    // сначала рёбра (они держат указатели на узлы), потом узлы
    QList<quint64> deadEdges;
    for (auto it = edges_.begin(); it != edges_.end(); ++it)
        if (it.value()->fadeTarget() == 0.0) deadEdges.append(it.key());
    for (quint64 k : deadEdges) delete edges_.take(k);

    QList<int> deadNodes;
    for (auto it = nodes_.begin(); it != nodes_.end(); ++it)
        if (it.value()->dying()) deadNodes.append(it.key());
    for (int k : deadNodes) delete nodes_.take(k);
}

void TreeScene::endStep() { finishPending(); }
