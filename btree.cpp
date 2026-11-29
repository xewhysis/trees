#include "btree.h"
#include <algorithm>

using std::to_string;

BTree::BTree(int minDegree) : t_(std::max(2, minDegree)) {}

void BTree::clear() {
    root_ = nullptr;
    pool_.clear();
}

BTree::Node* BTree::newNode(bool leaf) {
    pool_.emplace_back();
    Node& n = pool_.back();
    n.id = nextId_++;
    n.leaf = leaf;
    return &n;
}

BTree::Node* BTree::findNode(int key) const {
    Node* x = root_;
    while (x) {
        const auto i = std::lower_bound(x->keys.begin(), x->keys.end(), key) - x->keys.begin();
        if (i < static_cast<long>(x->keys.size()) && x->keys[i] == key) return x;
        if (x->leaf) return nullptr;
        x = x->ch[i];
    }
    return nullptr;
}

bool BTree::contains(int key) const { return findNode(key) != nullptr; }

int BTree::maxKey(const Node* n) {
    while (!n->leaf) n = n->ch.back();
    return n->keys.back();
}
int BTree::minKey(const Node* n) {
    while (!n->leaf) n = n->ch.front();
    return n->keys.front();
}

void BTree::build(const Node* n, Snapshot& s) const {
    SnapNode sn;
    sn.id = n->id;
    sn.keys = n->keys;
    for (const Node* c : n->ch) {
        sn.children.push_back(c->id);
        build(c, s);
    }
    s.nodes[n->id] = std::move(sn);
}

Snapshot BTree::snapshot() const {
    Snapshot s;
    s.multiKey = true;
    if (root_) {
        s.root = root_->id;
        build(root_, s);
    }
    return s;
}

void BTree::emit(StepKind kind, const std::string& text, std::initializer_list<const Node*> focus,
                 std::vector<int> keys, bool danger) {
    if (!steps_) return;
    Step st;
    st.kind = kind;
    st.text = text;
    st.danger = danger;
    st.focusKeys = std::move(keys);
    st.snap = snapshot();
    for (const Node* n : focus)
        if (n) st.focus.push_back(n->id);
    steps_->push_back(std::move(st));
}

namespace {
struct Guard {
    std::vector<Step>*& ref;
    ~Guard() { ref = nullptr; }
};
}

// ---------- вставка ----------

void BTree::splitChild(Node* x, int i) {
    Node* y = x->ch[i];
    Node* z = newNode(y->leaf);
    const int median = y->keys[t_ - 1];
    z->keys.assign(y->keys.begin() + t_, y->keys.end());
    y->keys.resize(t_ - 1);
    if (!y->leaf) {
        z->ch.assign(y->ch.begin() + t_, y->ch.end());
        y->ch.resize(t_);
    }
    x->keys.insert(x->keys.begin() + i, median);
    x->ch.insert(x->ch.begin() + i + 1, z);
    emit(StepKind::Split,
         "Узел полон: делим его, средний ключ " + to_string(median) + " поднимается в родителя", {x, y, z},
         {median});
}

void BTree::insertNonFull(Node* x, int key) {
    int i = static_cast<int>(std::upper_bound(x->keys.begin(), x->keys.end(), key) - x->keys.begin());
    if (x->leaf) {
        x->keys.insert(x->keys.begin() + i, key);
        emit(StepKind::Insert, "B-дерево: ключ " + to_string(key) + " добавлен в лист", {x}, {key});
        return;
    }
    if (static_cast<int>(x->ch[i]->keys.size()) == 2 * t_ - 1) {
        splitChild(x, i);
        if (key > x->keys[i]) ++i;
    }
    insertNonFull(x->ch[i], key);
}

bool BTree::insert(int key, std::vector<Step>& steps) {
    steps_ = &steps;
    Guard g{steps_};
    if (contains(key)) {
        emit(StepKind::Info, "Ключ " + to_string(key) + " уже есть в дереве");
        return false;
    }
    if (!root_) root_ = newNode(true);
    if (static_cast<int>(root_->keys.size()) == 2 * t_ - 1) {
        Node* s = newNode(false);
        s->ch.push_back(root_);
        root_ = s;
        splitChild(s, 0);   // дерево растёт в высоту
    }
    insertNonFull(root_, key);
    emit(StepKind::Done, "B-дерево: ключ " + to_string(key) + " вставлен");
    return true;
}

// ---------- удаление ----------

void BTree::borrowFromPrev(Node* x, int idx) {
    Node* c = x->ch[idx];
    Node* s = x->ch[idx - 1];
    c->keys.insert(c->keys.begin(), x->keys[idx - 1]);
    if (!c->leaf) {
        c->ch.insert(c->ch.begin(), s->ch.back());
        s->ch.pop_back();
    }
    x->keys[idx - 1] = s->keys.back();
    s->keys.pop_back();
    emit(StepKind::Rebalance, "В узле мало ключей: берём ключ у левого брата через родителя", {x, c, s});
}

void BTree::borrowFromNext(Node* x, int idx) {
    Node* c = x->ch[idx];
    Node* s = x->ch[idx + 1];
    c->keys.push_back(x->keys[idx]);
    if (!c->leaf) {
        c->ch.push_back(s->ch.front());
        s->ch.erase(s->ch.begin());
    }
    x->keys[idx] = s->keys.front();
    s->keys.erase(s->keys.begin());
    emit(StepKind::Rebalance, "В узле мало ключей: берём ключ у правого брата через родителя", {x, c, s});
}

void BTree::merge(Node* x, int idx) {
    Node* c = x->ch[idx];
    Node* s = x->ch[idx + 1];
    c->keys.push_back(x->keys[idx]);
    c->keys.insert(c->keys.end(), s->keys.begin(), s->keys.end());
    if (!c->leaf) c->ch.insert(c->ch.end(), s->ch.begin(), s->ch.end());
    x->keys.erase(x->keys.begin() + idx);
    x->ch.erase(x->ch.begin() + idx + 1);
    if (x == root_ && x->keys.empty()) root_ = c;   // дерево уменьшилось в высоту
    emit(StepKind::Merge, "Слияние: узел и его брат объединяются вместе с ключом родителя", {c});
}

void BTree::fill(Node* x, int idx) {
    const int n = static_cast<int>(x->keys.size());
    if (idx > 0 && static_cast<int>(x->ch[idx - 1]->keys.size()) >= t_) borrowFromPrev(x, idx);
    else if (idx < n && static_cast<int>(x->ch[idx + 1]->keys.size()) >= t_) borrowFromNext(x, idx);
    else if (idx < n) merge(x, idx);
    else merge(x, idx - 1);
}

void BTree::removeFromNonLeaf(Node* x, int idx) {
    const int k = x->keys[idx];
    Node* y = x->ch[idx];
    Node* z = x->ch[idx + 1];
    if (static_cast<int>(y->keys.size()) >= t_) {
        const int pred = maxKey(y);
        x->keys[idx] = pred;
        emit(StepKind::Remove, "Заменяем " + to_string(k) + " предшественником " + to_string(pred), {x}, {pred}, true);
        removeFrom(y, pred);
    } else if (static_cast<int>(z->keys.size()) >= t_) {
        const int succ = minKey(z);
        x->keys[idx] = succ;
        emit(StepKind::Remove, "Заменяем " + to_string(k) + " преемником " + to_string(succ), {x}, {succ}, true);
        removeFrom(z, succ);
    } else {
        merge(x, idx);
        removeFrom(y, k);
    }
}

void BTree::removeFrom(Node* x, int key) {
    const int n = static_cast<int>(x->keys.size());
    int idx = static_cast<int>(std::lower_bound(x->keys.begin(), x->keys.end(), key) - x->keys.begin());
    if (idx < n && x->keys[idx] == key) {
        if (x->leaf) {
            x->keys.erase(x->keys.begin() + idx);
            if (x == root_ && x->keys.empty()) root_ = nullptr;
            emit(StepKind::Remove, "Ключ " + to_string(key) + " удалён из листа", {x});
        } else {
            removeFromNonLeaf(x, idx);
        }
        return;
    }
    if (x->leaf) return;   // сюда не попадаем: наличие ключа проверено заранее
    const bool last = (idx == n);
    if (static_cast<int>(x->ch[idx]->keys.size()) < t_) fill(x, idx);
    if (last && idx > static_cast<int>(x->keys.size())) removeFrom(x->ch[idx - 1], key);
    else removeFrom(x->ch[idx], key);
}

bool BTree::erase(int key, std::vector<Step>& steps) {
    steps_ = &steps;
    Guard g{steps_};
    Node* n = findNode(key);
    if (!n) {
        emit(StepKind::Info, "Ключа " + to_string(key) + " нет в дереве");
        return false;
    }
    emit(StepKind::Remove, "B-дерево: удаляем ключ " + to_string(key), {n}, {key}, true);
    removeFrom(root_, key);
    emit(StepKind::Done, "B-дерево: ключ " + to_string(key) + " удалён");
    return true;
}
