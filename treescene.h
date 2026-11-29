#pragma once
#include <QGraphicsScene>
#include <QHash>
#include <QPoint>
#include "operationsteps.h"
#include "theme.h"

class NodeItem;
class EdgeItem;

// Сцена: держит узлы и рёбра, по шагам плавно переводит их из старого состояния в новое.
class TreeScene : public QGraphicsScene {
    Q_OBJECT
public:
    explicit TreeScene(QObject* parent = nullptr);

    void setTheme(TreeType type);          // меняет цвета и очищает сцену
    void notifyKeyClicked(int key, const QPoint& globalPos);   // вызывается из NodeItem

public slots:
    void showStatic(const Snapshot& snap); // мгновенно показать дерево без анимации
    void beginStep(const Step& step);      // подготовить переход к кадру step.snap
    void setProgress(double t);            // t ∈ [0,1] — прогресс перехода
    void endStep();                        // завершить переход, убрать исчезнувшие элементы

signals:
    void keyClicked(int key, const QPoint& globalPos);
    void contentBoundsChanged(const QRectF& bounds);

private:
    void finishPending();
    QColor fillFor(NodeColor c) const;

    Theme theme_;
    QHash<int, NodeItem*> nodes_;
    QHash<quint64, EdgeItem*> edges_;
};
