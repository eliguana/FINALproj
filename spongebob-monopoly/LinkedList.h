#pragma once
#include <iostream>
#include <stdexcept>
#include <vector>

template <typename T>
class LinkedList {
    struct Node {
        T value;
        Node* next;
        Node(const T& v) : value(v), next(nullptr) {}
    };
    Node* head_;
    Node* tail_;
    int count_;
public:
    LinkedList() : head_(nullptr), tail_(nullptr), count_(0) {}
    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;
    ~LinkedList() {
        while (head_ != nullptr) {
            Node* n = head_->next;
            delete head_;
            head_ = n;
        }
    }

    void push_back(const T& v) {
        Node* n = new Node(v);
        if (tail_ == nullptr) head_ = tail_ = n;
        else { tail_->next = n; tail_ = n; }
        ++count_;
    }
    T pop_front() {
        if (head_ == nullptr) throw std::runtime_error("pop from empty list");
        Node* old = head_;
        T v = old->value;
        head_ = old->next;
        if (head_ == nullptr) tail_ = nullptr;
        delete old;
        --count_;
        return v;
    }
    const T& front() const {
        if (head_ == nullptr) throw std::runtime_error("front of empty list");
        return head_->value;
    }

    bool empty() const { return count_ == 0; }
    int size() const { return count_; }

    void collectLast(int n, std::vector<T>& out) const {
        int skip = (n > 0 && count_ > n) ? count_ - n : 0;
        int index = 0;
        for (Node* cur = head_; cur != nullptr; cur = cur->next) {
            ++index;
            if (index > skip) out.push_back(cur->value);
        }
    }
    // Prints the last n entries, numbered (n <= 0 prints everything). Needs T to work with <<.
    void printLast(int n) const {
        int skip = (n > 0 && count_ > n) ? count_ - n : 0;
        int index = 0;
        for (Node* cur = head_; cur != nullptr; cur = cur->next) {
            ++index;
            if (index > skip) std::cout << "  " << index << ". " << cur->value << "\n";
        }
    }
};
