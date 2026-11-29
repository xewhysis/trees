#pragma once
#include <initializer_list>
#include "nodebase.h"

// Декартово дерево: BST по ключу + max-куча по приоритету. Вставка и удаление — через
// split и merge (с пошаговой анимацией «леса» из отдельных деревьев).
// Приоритет детерминирован (хэш от ключа), поэтому форма Treap воспроизводится.
class Treap : public BinaryTreeBase {
public:
    TreeType type() const override { return TreeType::Treap; }
    void clear() override {
        BinaryTreeBase::clear();
        forest_.clear();
        forestMode_ = false;
    }
    bool insert(int key, std::vector<Step>& steps) override;
    bool erase(int key, std::vector<Step>& steps) override;
    Snapshot snapshot() const override;

protected:
    std::string tagFor(const BNode* n, int, int) const override { return "p" + std::to_string(n->aux); }

private:
    static int priorityOf(int key);
    void setForest(std::initializer_list<BNode*> roots);
    // Режет дерево t на L (ключи < key) и R (ключи > key); extra — ещё один корень для показа.
    void split(BNode* t, int key, BNode*& L, BNode*& R, BNode* extra);
    // Сливает a (все ключи меньше) и b; extra — ещё один корень для показа.
    BNode* merge(BNode* a, BNode* b, BNode* extra);

    std::vector<BNode*> forest_;   // во время split/merge дерево — это несколько корней
    bool forestMode_ = false;
};
