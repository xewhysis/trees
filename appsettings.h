#pragma once
#include <algorithm>

// Общие настройки: скорость анимации и геометрия. Без Qt, чтобы
// использовать и в ядре, и в интерфейсе.
struct AppSettings {
    double speed = 1.0;          // множитель скорости (2.0 = вдвое быстрее)
    int baseHoldMs = 150;        // пауза после шага
    double nodeRadius = 18;      // радиус круглого узла
    double cellWidth = 34;       // B-дерево: ширина ячейки одного ключа
    double cellPad = 6;          // B-дерево: поля внутри узла
    double hGap = 20;            // минимальный зазор между соседними узлами по горизонтали
    double vGap = 72;            // минимальное расстояние между уровнями
    double edgeSlope = 0.35;     // зазор между уровнями ≈ edgeSlope * (макс. сдвиг ребра по x)
    double maxLevelGap = 300;    // верхний предел зазора между уровнями
    double maxAutoScale = 1.0;   // автомасштаб не увеличивает больше этого
    int bTreeMinDegree = 2;      // t: в узле от t-1 до 2t-1 ключей
};

inline AppSettings& settings() {
    static AppSettings s;
    return s;
}

inline double nodeWidthFor(bool multiKey, int keyCount) {
    const AppSettings& s = settings();
    if (!multiKey) return s.nodeRadius * 2;
    return std::max(s.nodeRadius * 2, keyCount * s.cellWidth + 2 * s.cellPad);
}
