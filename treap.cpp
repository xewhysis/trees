#include "treap.h"
#include <cstdint>

using std::to_string;

int Treap::priorityOf(int key) {
    std::uint32_t h = static_cast<std::uint32_t>(key) * 2654435761u;
    h ^= h >> 15;
    h *= 2246822519u;
    h ^= h >> 13;
    return static_cast<int>(h % 90u) + 10;   // 10..99
}

void Treap::setForest(std::initializer_list<BNode*> roots) {
    forest_.clear();
    for (BNode* r : roots)
        if (r) forest_.push_back(r);
    forestMode_ = true;
}

Snapshot Treap::snapshot() const {
    if (!forestMode_) return BinaryTreeBase::snapshot();
    Snapshot s;
    s.multiKey = false;
    for (const BNode* r : forest_) {
        build(r, s);
        if (s.root < 0) s.root = r->id;
        else s.extraRoots.push_back(r->id);
    }
    return s;
}

// ---------- split ----------
// Идём сверху вниз. Каждый узел целиком уходит в L или в R, а его «неразобранное»
// поддерево отрезается и продолжает резаться дальше (в середине леса).
void Treap::split(BNode* t, int key, BNode*& L, BNode*& R, BNode* extra) {
    L = R = nullptr;
    BNode* lt = nullptr;   // последний узел правого «хребта» дерева L
    BNode* rt = nullptr;   // последний узел левого «хребта» дерева R
    BNode* cur = t;
    auto show = [&](StepKind k, const std::string& text, const BNode* focus) {
        setForest({L, cur, R, extra});
        emit(k, text, {focus});
    };
    while (cur) {
        show(StepKind::Info, "Split: сравниваем " + to_string(key) + " с " + to_string(cur->key), cur);
        BNode* node = cur;
        if (node->key < key) {
            cur = node->r;
            node->r = nullptr;
            if (!lt) L = node; else lt->r = node;
            lt = node;
            show(StepKind::Split,
                 to_string(node->key) + " < " + to_string(key) +
                     ": узел с левым поддеревом уходит в L, правое поддерево режем дальше", node);
        } else {
            cur = node->l;
            node->l = nullptr;
            if (!rt) R = node; else rt->l = node;
            rt = node;
            show(StepKind::Split,
                 to_string(node->key) + " > " + to_string(key) +
                     ": узел с правым поддеревом уходит в R, левое поддерево режем дальше", node);
        }
    }
}

// ---------- merge ----------
// Корнем становится узел с большим приоритетом; его «внутреннее» поддерево
// отрезается и сливается дальше с оставшимся деревом.
BNode* Treap::merge(BNode* a, BNode* b, BNode* extra) {
    BNode* res = nullptr;
    BNode* tail = nullptr;
    bool tailRight = true;
    auto attach = [&](BNode* n) {
        if (!tail) res = n;
        else if (tailRight) tail->r = n;
        else tail->l = n;
    };
    auto show = [&](StepKind k, const std::string& text, std::initializer_list<const BNode*> focus) {
        setForest({res, a, b, extra});
        emit(k, text, focus);
    };
    while (a && b) {
        show(StepKind::Info,
             "Merge: приоритет " + to_string(a->aux) + " (ключ " + to_string(a->key) + ") против " +
                 to_string(b->aux) + " (ключ " + to_string(b->key) + ")",
             {a, b});
        if (a->aux > b->aux) {
            BNode* n = a;
            a = n->r;
            n->r = nullptr;
            attach(n);
            tail = n;
            tailRight = true;
            show(StepKind::Merge,
                 "Выше приоритет у " + to_string(n->key) + ": он корень, его правое поддерево сливаем дальше", {n});
        } else {
            BNode* n = b;
            b = n->l;
            n->l = nullptr;
            attach(n);
            tail = n;
            tailRight = false;
            show(StepKind::Merge,
                 "Выше приоритет у " + to_string(n->key) + ": он корень, его левое поддерево сливаем дальше", {n});
        }
    }
    BNode* rest = a ? a : b;
    if (rest) {
        a = b = nullptr;
        attach(rest);
        show(StepKind::Merge, "Одно из деревьев закончилось: остаток присоединяем целиком", {rest});
    }
    return res;
}

// ---------- операции ----------

bool Treap::insert(int key, std::vector<Step>& steps) {
    Scope scope(this, steps);
    if (find(key)) {
        emit(StepKind::Info, "Ключ " + to_string(key) + " уже есть в дереве");
        return false;
    }
    BNode* x = newNode(key);
    x->aux = priorityOf(key);
    BNode* t = root_;

    setForest({t, x});
    emit(StepKind::Insert,
         "Treap: новый узел " + to_string(key) + " (приоритет " + to_string(x->aux) +
             "). План: split по ключу, затем merge(L, узел, R)",
         {x});

    BNode *L = nullptr, *R = nullptr;
    split(t, key, L, R, x);
    setForest({L, x, R});
    emit(StepKind::Split, "Split завершён: слева ключи меньше " + to_string(key) + ", справа — больше", {x});

    BNode* m = merge(L, x, R);   // L + узел
    BNode* res = merge(m, R, nullptr);   // (L + узел) + R

    root_ = res;
    forestMode_ = false;
    forest_.clear();
    emit(StepKind::Done, "Treap: ключ " + to_string(key) + " вставлен, свойство кучи выполнено", {x});
    return true;
}

bool Treap::erase(int key, std::vector<Step>& steps) {
    Scope scope(this, steps);
    BNode* par = nullptr;
    BNode* z = root_;
    while (z && z->key != key) {
        par = z;
        z = key < z->key ? z->l : z->r;
    }
    if (!z) {
        emit(StepKind::Info, "Ключа " + to_string(key) + " нет в дереве");
        return false;
    }
    emit(StepKind::Remove, "Treap: удаляем ключ " + to_string(key) + ", затем сливаем его поддеревья", {z}, true);

    // Вырезаем z: его поддеревья становятся самостоятельными деревьями.
    BNode* a = z->l;
    BNode* b = z->r;
    z->l = z->r = nullptr;
    bool leftSlot = false;
    if (!par) root_ = nullptr;
    else if (par->l == z) { par->l = nullptr; leftSlot = true; }
    else par->r = nullptr;
    BNode* mainTree = root_;

    setForest({mainTree, a, b});
    emit(StepKind::Remove, "Узел удалён: его левое и правое поддеревья нужно слить (merge)", {});

    BNode* m = merge(a, b, mainTree);

    if (!par) root_ = m;
    else if (leftSlot) par->l = m;
    else par->r = m;
    forestMode_ = false;
    forest_.clear();
    emit(StepKind::Remove, "Слитое поддерево занимает место удалённого узла", {m});
    emit(StepKind::Done, "Treap: ключ " + to_string(key) + " удалён");
    return true;
}
