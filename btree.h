#pragma once
#include <deque>
#include <initializer_list>
#include "itree.h"

// B-дерево минимальной степени t (в узле от t-1 до 2t-1 ключей).
// Вставка — с упреждающим делением полных узлов, удаление — по CLRS
// (заём у брата / слияние при спуске).
class BTree : public ITree {
public:
    explicit BTree(int minDegree = 2);
    TreeType type() const override { return TreeType::BTree; }
    void clear() override;
    bool contains(int key) const override;
    bool insert(int key, std::vector<Step>& steps) override;
    bool erase(int key, std::vector<Step>& steps) override;
    Snapshot snapshot() const override;

private:
    struct Node {
        int id = 0;
        bool leaf = true;
        std::vector<int> keys;
        std::vector<Node*> ch;
    };

    Node* newNode(bool leaf);
    Node* findNode(int key) const;
    void splitChild(Node* x, int i);
    void insertNonFull(Node* x, int key);
    void removeFrom(Node* x, int key);
    void removeFromNonLeaf(Node* x, int idx);
    void fill(Node* x, int idx);
    void borrowFromPrev(Node* x, int idx);
    void borrowFromNext(Node* x, int idx);
    void merge(Node* x, int idx);
    static int maxKey(const Node* n);
    static int minKey(const Node* n);
    void build(const Node* n, Snapshot& s) const;
    void emit(StepKind kind, const std::string& text, std::initializer_list<const Node*> focus = {},
              std::vector<int> keys = {}, bool danger = false);

    int t_;
    Node* root_ = nullptr;
    std::deque<Node> pool_;
    int nextId_ = 1;
    std::vector<Step>* steps_ = nullptr;
};
