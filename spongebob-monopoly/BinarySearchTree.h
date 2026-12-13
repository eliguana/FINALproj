#pragma once
#include <string>
#include <utility>
#include <vector>

// A simple binary search tree implementation that maps strings to values of type V.  This is
// used to implement the various maps in the game, such as the map from property names to Property objects, and the map from player names to Player objects.  The binary search tree
// is implemented as a tree of nodes, where each node contains a key-value pair and pointers to its left and right children.

class BinarySearchTree {
    struct Node {
        std::string key;
        std::string value;
        Node* left;
        Node* right;
        Node(const std::string& k, const std::string& v) : key(k), value(v), left(nullptr), right(nullptr) {}
    };
    Node* root_;

    // Inserts or updates the value for the given key in the subtree rooted at `n`, and returns the new root of that subtree.
    static Node* insert(Node* n, const std::string& key, const std::string& value) {
        if (n == nullptr) return new Node(key, value);
        if (key < n->key) n->left = insert(n->left, key, value);
        else if (key > n->key) n->right = insert(n->right, key, value);
        else n->value = value;
        return n;
    }

    // Fills `out` with (key, value) pairs in alphabetical order of key.
    static void inOrder(Node* n, std::vector<std::pair<std::string, std::string> >& out) {
        if (n == nullptr) return;
        inOrder(n->left, out);
        out.push_back(std::make_pair(n->key, n->value));
        inOrder(n->right, out);
    }

    // Deletes all nodes in the subtree rooted at `n`.
    static void destroy(Node* n) {
        if (n == nullptr) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }
    
public:
    BinarySearchTree() : root_(nullptr) {}
    BinarySearchTree(const BinarySearchTree&) = delete;
    BinarySearchTree& operator=(const BinarySearchTree&) = delete;
    ~BinarySearchTree() { destroy(root_); }

    // Inserts or updates the value for the given key.
    void insert(const std::string& key, const std::string& value) { root_ = insert(root_, key, value); }
    // Fills `out` with (key, value) pairs in alphabetical order of key.
    void inOrder(std::vector<std::pair<std::string, std::string> >& out) const { inOrder(root_, out); }
};
