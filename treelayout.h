#pragma once
#include <QPointF>
#include <QRectF>
#include <unordered_map>
#include "snapshot.h"

struct LayoutResult {
    std::unordered_map<int, QPointF> pos;   // центр каждого узла
    QRectF bounds;                          // охватывающий прямоугольник
};

// Компактная раскладка в духе Рейнгольда–Тилфорда: поддеревья прижимаются друг к другу
// по «контурам» уровень за уровнем, родитель центрируется над детьми. Поэтому узлы
// не налезают друг на друга, а дерево не шире, чем необходимо.
LayoutResult computeLayout(const Snapshot& snap);
