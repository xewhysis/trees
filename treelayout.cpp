#include "treelayout.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include "appsettings.h"

namespace {

// Левая/правая граница поддерева на каждой глубине относительно его корня (x = 0).
struct Contour {
    std::vector<double> L, R;
};

struct Ctx {
    const Snapshot& s;
    std::unordered_map<int, double> rel;   // смещение ребёнка относительно родителя по x
};

Contour layoutRec(Ctx& c, int id) {
    const AppSettings& cfg = settings();
    const SnapNode& n = c.s.nodes.at(id);
    const double w = nodeWidthFor(c.s.multiKey, static_cast<int>(n.keys.size()));

    Contour res;
    res.L.push_back(-w / 2);
    res.R.push_back(w / 2);

    std::vector<int> slotss;   // индексы реально существующих детей
    for (size_t i = 0; i < n.children.size(); ++i)
        if (n.children[i] >= 0 && c.s.nodes.count(n.children[i])) slotss.push_back(static_cast<int>(i));
    if (slotss.empty()) return res;

    // Кладём детей слева направо, каждого — вплотную к уже уложенным.
    std::vector<double> off;
    Contour acc;
    for (size_t k = 0; k < slotss.size(); ++k) {
        Contour ci = layoutRec(c, n.children[slotss[k]]);
        double o = 0;
        if (k == 0) {
            acc = ci;
        } else {
            o = -std::numeric_limits<double>::infinity();
            const size_t common = std::min(acc.R.size(), ci.L.size());
            for (size_t d = 0; d < common; ++d) o = std::max(o, acc.R[d] - ci.L[d] + cfg.hGap);
            for (size_t d = 0; d < ci.L.size(); ++d) {
                if (d < acc.L.size()) {
                    acc.L[d] = std::min(acc.L[d], ci.L[d] + o);
                    acc.R[d] = std::max(acc.R[d], ci.R[d] + o);
                } else {
                    acc.L.push_back(ci.L[d] + o);
                    acc.R.push_back(ci.R[d] + o);
                }
            }
        }
        off.push_back(o);
    }

    // Позиция родителя в системе координат «первый ребёнок = 0».
    double centre;
    if (!c.s.multiKey && slotss.size() == 1 && n.children.size() == 2) {
        // Единственный ребёнок бинарного узла: сдвигаем в свою сторону, чтобы было видно, левый он или правый.
        const double shift = (w + cfg.hGap) / 2;
        centre = (slotss[0] == 0) ? off[0] + shift : off[0] - shift;
    } else {
        centre = (off.front() + off.back()) / 2;
    }
    for (size_t k = 0; k < slotss.size(); ++k) c.rel[n.children[slotss[k]]] = off[k] - centre;
    for (size_t d = 0; d < acc.L.size(); ++d) {
        res.L.push_back(acc.L[d] - centre);
        res.R.push_back(acc.R[d] - centre);
    }
    return res;
}

} // namespace

// Кладёт контур ci правее acc вплотную (с зазором gap); возвращает смещение ci.
static double placeRight(Contour& acc, const Contour& ci, double gap) {
    double o = -std::numeric_limits<double>::infinity();
    const size_t common = std::min(acc.R.size(), ci.L.size());
    for (size_t d = 0; d < common; ++d) o = std::max(o, acc.R[d] - ci.L[d] + gap);
    for (size_t d = 0; d < ci.L.size(); ++d) {
        if (d < acc.L.size()) {
            acc.L[d] = std::min(acc.L[d], ci.L[d] + o);
            acc.R[d] = std::max(acc.R[d], ci.R[d] + o);
        } else {
            acc.L.push_back(ci.L[d] + o);
            acc.R.push_back(ci.R[d] + o);
        }
    }
    return o;
}

LayoutResult computeLayout(const Snapshot& snap) {
    LayoutResult out;
    if (snap.root < 0 || !snap.nodes.count(snap.root)) return out;

    const AppSettings& cfg = settings();
    Ctx ctx{snap, {}};

    // Корни: основное дерево и «плавающие» деревья (split/merge у Treap) правее него.
    std::vector<int> roots{snap.root};
    for (int r : snap.extraRoots)
        if (snap.nodes.count(r)) roots.push_back(r);
    std::vector<double> rootX;
    Contour acc;
    for (size_t k = 0; k < roots.size(); ++k) {
        Contour ci = layoutRec(ctx, roots[k]);
        if (k == 0) {
            acc = ci;
            rootX.push_back(0.0);
        } else {
            rootX.push_back(placeRight(acc, ci, cfg.hGap * 3));   // между деревьями леса зазор побольше
        }
    }

    struct Item { int id; double x; int depth; };
    std::vector<Item> items;
    std::vector<double> maxDx(1, 0.0);   // maxDx[d]: наибольший сдвиг по x у рёбер, ведущих на уровень d

    std::vector<Item> stack;
    for (size_t k = 0; k < roots.size(); ++k) stack.push_back({roots[k], rootX[k], 0});
    while (!stack.empty()) {
        const Item it = stack.back();
        stack.pop_back();
        items.push_back(it);
        const SnapNode& n = snap.nodes.at(it.id);
        for (int cid : n.children) {
            if (cid < 0 || !snap.nodes.count(cid)) continue;
            const double dx = ctx.rel.at(cid);
            if (static_cast<int>(maxDx.size()) <= it.depth + 1) maxDx.resize(it.depth + 2, 0.0);
            maxDx[it.depth + 1] = std::max(maxDx[it.depth + 1], std::abs(dx));
            stack.push_back({cid, it.x + dx, it.depth + 1});
        }
    }

    // Высота уровня: чем шире разлёт рёбер, тем дальше уровень от предыдущего.
    std::vector<double> levelY(maxDx.size(), 0.0);
    for (size_t d = 1; d < levelY.size(); ++d) {
        const double gap = std::max(cfg.vGap, std::min(maxDx[d] * cfg.edgeSlope, cfg.maxLevelGap));
        levelY[d] = levelY[d - 1] + gap;
    }

    bool first = true;
    for (const Item& it : items) {
        const SnapNode& n = snap.nodes.at(it.id);
        const QPointF p(it.x, levelY[it.depth]);
        out.pos[it.id] = p;
        const double w = nodeWidthFor(snap.multiKey, static_cast<int>(n.keys.size()));
        const QRectF r(p.x() - w / 2, p.y() - cfg.nodeRadius, w, 2 * cfg.nodeRadius);
        out.bounds = first ? r : out.bounds.united(r);
        first = false;
    }
    return out;
}
