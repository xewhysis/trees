#include "treestore.h"
#include "appsettings.h"
#include "avltree.h"
#include "btree.h"
#include "rbtree.h"
#include "splaytree.h"
#include "treap.h"

std::unique_ptr<ITree> makeTree(TreeType type) {
    switch (type) {
    case TreeType::Avl:   return std::make_unique<AvlTree>();
    case TreeType::Rb:    return std::make_unique<RbTree>();
    case TreeType::Treap: return std::make_unique<Treap>();
    case TreeType::Splay: return std::make_unique<SplayTree>();
    case TreeType::BTree: return std::make_unique<BTree>(settings().bTreeMinDegree);
    }
    return nullptr;
}
