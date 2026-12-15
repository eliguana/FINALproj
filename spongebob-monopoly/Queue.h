#pragma once
#include "LinkedList.h"

// Queue (first in, first out) built on top of LinkedList.
// Role: turn order. Take the first player, let them play, put them at the back.
template <typename T>
class Queue {
    LinkedList<T> list_;
public:
    void enqueue(const T& x) { list_.push_back(x); }
    T dequeue() { return list_.pop_front(); }
    const T& front() const { return list_.front(); }
    bool empty() const { return list_.empty(); }
    int size() const { return list_.size(); }
};
