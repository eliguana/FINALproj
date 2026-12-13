#pragma once
#include <algorithm>
#include <stdexcept>
#include <vector>
#include "Player.h"

// Max-heap of players by net worth (cash + property costs).
// Role: the live ranking. pop() always returns the richest remaining player.
class PlayerHeap {
    std::vector<Player*> items_;

    void siftUp(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;
            if (items_[i]->netWorth() <= items_[parent]->netWorth()) break;
            std::swap(items_[i], items_[parent]);
            i = parent;
        }
    }
    void siftDown(int i) {
        int n = (int)items_.size();
        while (true) {
            int left = 2 * i + 1, right = left + 1, biggest = i;
            if (left < n && items_[left]->netWorth() > items_[biggest]->netWorth()) biggest = left;
            if (right < n && items_[right]->netWorth() > items_[biggest]->netWorth()) biggest = right;
            if (biggest == i) break;
            std::swap(items_[i], items_[biggest]);
            i = biggest;
        }
    }
public:
    // Inserts a player into the heap.
    void push(Player* p) {
        items_.push_back(p); // add to the end
        siftUp((int)items_.size() - 1); // percolate up to restore heap property
    }
    Player* pop() { // removes and returns the richest player from the heap
        if (items_.empty()) throw std::runtime_error("pop from empty heap");
        Player* top = items_[0];
        items_[0] = items_.back();
        items_.pop_back();
        if (!items_.empty()) siftDown(0);
        return top;
    }
    bool empty() const { return items_.empty(); }
    int size() const { return (int)items_.size(); }
};
