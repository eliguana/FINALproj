#pragma once
#include <stdexcept>
#include <vector>

// Stack (last in, first out) built on a vector.
// Role: each player keeps a stack of the properties they bought, so the
// most recently bought one is on top and gets sold first when rent can't be paid.
template <typename T>
class Stack {
    std::vector<T> items_;
public:
    void push(const T& x) { items_.push_back(x); }
    T pop() {
        if (items_.empty()) throw std::runtime_error("pop on empty stack");
        T x = items_.back();
        items_.pop_back();
        return x;
    }
    bool empty() const { return items_.empty(); }
    int size() const { return (int)items_.size(); }
};
