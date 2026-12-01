#include "treecontroller.h"
#include <algorithm>
#include "treescene.h"

TreeController::TreeController(TreeScene* scene, QObject* parent)
    : QObject(parent), scene_(scene), player_(new StepPlayer(this)), rng_(std::random_device{}()) {
    store_.type = TreeType::Avl;
    tree_ = makeTree(store_.type);
    scene_->setTheme(store_.type);

    connect(player_, &StepPlayer::stepBegan, scene_, &TreeScene::beginStep);
    connect(player_, &StepPlayer::progress, scene_, &TreeScene::setProgress);
    connect(player_, &StepPlayer::stepEnded, scene_, &TreeScene::endStep);
    connect(player_, &StepPlayer::jumpedTo, scene_, &TreeScene::showStatic);
}

void TreeController::setType(TreeType type, bool animateRebuild) {
    store_.type = type;
    rebuild(animateRebuild);
}

// Новое дерево строится из ТЕХ ЖЕ ключей в порядке их добавления.
void TreeController::rebuild(bool animate) {
    player_->clear();
    scene_->setTheme(store_.type);
    tree_ = makeTree(store_.type);
    std::vector<Step> steps;
    for (int k : store_.keys) tree_->insert(k, steps);
    if (animate) player_->enqueue(steps);
    else scene_->showStatic(tree_->snapshot());
    emit countChanged(store_.size());
}

void TreeController::addRandom(int n) {
    if (n <= 0) return;
    const int total = store_.size() + n;
    const int maxKey = std::min(999, std::max(99, total * 3));
    std::vector<int> pool;
    for (int k = 1; k <= maxKey; ++k)
        if (!store_.contains(k)) pool.push_back(k);
    std::shuffle(pool.begin(), pool.end(), rng_);
    n = std::min<int>(n, static_cast<int>(pool.size()));
    if (n <= 0) return;

    history_.push(store_.keys);
    std::vector<Step> steps;
    for (int i = 0; i < n; ++i) {
        tree_->insert(pool[i], steps);
        store_.add(pool[i]);
    }
    player_->enqueue(steps);
    emit countChanged(store_.size());
}

void TreeController::addKey(int key) {
    const std::vector<int> before = store_.keys;
    std::vector<Step> steps;
    if (tree_->insert(key, steps)) {
        history_.push(before);
        store_.add(key);
    }
    player_->enqueue(steps);
    emit countChanged(store_.size());
}

void TreeController::removeKey(int key) {
    const std::vector<int> before = store_.keys;
    std::vector<Step> steps;
    if (tree_->erase(key, steps)) {
        history_.push(before);
        store_.remove(key);
    }
    player_->enqueue(steps);
    emit countChanged(store_.size());
}

void TreeController::clearAll() {
    if (store_.keys.empty()) return;
    history_.push(store_.keys);
    store_.clear();
    tree_->clear();
    player_->clear();
    scene_->showStatic(tree_->snapshot());
    emit countChanged(0);
}

void TreeController::undo() {
    if (!history_.canUndo()) return;
    store_.keys = history_.pop();
    rebuild(false);
}

void TreeController::skipAnimation() { player_->skipToEnd(); }
