#pragma once
#include <iostream>
#include <string>
#include "Property.h"

// Circular singly linked list of Property nodes. The last node points back to the first.
// Role: the board. Moving past the last space wraps to the first with no special case.
class CircularBoard {
    Property* head_;
    Property* tail_;
    int size_;
public:
    CircularBoard() : head_(nullptr), tail_(nullptr), size_(0) {}
    CircularBoard(const CircularBoard&) = delete;
    CircularBoard& operator=(const CircularBoard&) = delete;
    ~CircularBoard() {
        if (head_ == nullptr) return;
        tail_->next = nullptr;             // break the circle, then delete like a normal list
        while (head_ != nullptr) {
            Property* n = head_->next;
            delete head_;
            head_ = n;
        }
    }

    // Adds a space at the end of the board. O(1) because we keep a tail pointer.
    Property* add(const std::string& name, int cost) {
        Property* p = new Property(name, cost);
        if (head_ == nullptr) { head_ = tail_ = p; p->next = p; }
        else { p->next = head_; tail_->next = p; tail_ = p; }
        ++size_;
        return p;
    }

    // Moves forward `spaces` spaces, wrapping around the end of the board.
    Property* advance(Property* from, int spaces) const {
        for (int i = 0; i < spaces; ++i) from = from->next;
        return from;
    }

    Property* head() const { return head_; }
    int size() const { return size_; }

    void print() const {
        if (head_ == nullptr) { std::cout << "Board is empty.\n"; return; }
        Property* cur = head_;
        do {
            std::cout << "  " << cur->name << "  cost $" << cur->cost << "  owner: " << cur->owner << "\n";
            cur = cur->next;
        } while (cur != head_);
    }

    // TODO (later): remove(name) from your earlier assignment, if the game needs it.
};
