#pragma once
#include <QObject>
#include <memory>
#include <random>
#include "history.h"
#include "itree.h"
#include "stepplayer.h"
#include "treestore.h"

class TreeScene;

// Связывает UI, алгоритмы и сцену. Логическое дерево всегда «впереди» анимации:
// операция сразу считается целиком, а её шаги ставятся в очередь проигрывателя.
class TreeController : public QObject {
    Q_OBJECT
public:
    explicit TreeController(TreeScene* scene, QObject* parent = nullptr);

    StepPlayer* player() { return player_; }
    TreeType type() const { return store_.type; }
    int count() const { return store_.size(); }
    bool canUndo() const { return history_.canUndo(); }

public slots:
    void setType(TreeType type, bool animateRebuild);
    void addRandom(int n);
    void addKey(int key);
    void removeKey(int key);
    void clearAll();
    void undo();
    void skipAnimation();

signals:
    void countChanged(int count);

private:
    void rebuild(bool animate);

    TreeScene* scene_;
    StepPlayer* player_;
    TreeStore store_;
    History history_;
    std::unique_ptr<ITree> tree_;
    std::mt19937 rng_;
};
