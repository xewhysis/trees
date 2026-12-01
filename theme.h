#pragma once
#include <QColor>
#include "treetypes.h"

// Цвета по типу дерева.
struct Theme {
    QColor background;
    QColor plain;   // обычный узел
    QColor red;     // красный узел RB
    QColor black;   // чёрный узел RB
    QColor edge;
};

inline Theme themeFor(TreeType t) {
    Theme th;
    th.red = QColor("#d32f2f");
    th.black = QColor("#212121");
    th.edge = QColor("#78909c");
    switch (t) {
    case TreeType::Avl:   th.background = QColor("#eef4fb"); th.plain = QColor("#1e6bb8"); break;
    case TreeType::Rb:    th.background = QColor("#fbf1f1"); th.plain = QColor("#607d8b"); break;
    case TreeType::Treap: th.background = QColor("#eef7ee"); th.plain = QColor("#2e8b57"); break;
    case TreeType::Splay: th.background = QColor("#f3eefb"); th.plain = QColor("#7b4fb8"); break;
    case TreeType::BTree: th.background = QColor("#fdf4e8"); th.plain = QColor("#d9822b"); break;
    }
    return th;
}
