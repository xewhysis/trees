#pragma once
#include <vector>

// Простой undo: стек прежних наборов ключей.
class History {
public:
    void push(const std::vector<int>& keys) {
        if (stack_.size() >= 100) stack_.erase(stack_.begin());
        stack_.push_back(keys);
    }
    bool canUndo() const { return !stack_.empty(); }
    std::vector<int> pop() {
        std::vector<int> k = std::move(stack_.back());
        stack_.pop_back();
        return k;
    }
    void clear() { stack_.clear(); }

private:
    std::vector<std::vector<int>> stack_;
};
