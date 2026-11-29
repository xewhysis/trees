#pragma once
#include <algorithm>
#include <memory>
#include <vector>
#include "itree.h"

// Текущее множество ключей (в порядке вставки) и выбранный тип дерева.
// При смене типа дерево строится заново из этих же ключей.
class TreeStore {
public:
    TreeType type = TreeType::Avl;
    std::vector<int> keys;

    bool contains(int k) const { return std::find(keys.begin(), keys.end(), k) != keys.end(); }
    void add(int k) { keys.push_back(k); }
    bool remove(int k) {
        auto it = std::find(keys.begin(), keys.end(), k);
        if (it == keys.end()) return false;
        keys.erase(it);
        return true;
    }
    void clear() { keys.clear(); }
    int size() const { return static_cast<int>(keys.size()); }
};

std::unique_ptr<ITree> makeTree(TreeType type);
