#pragma once
#include <string>

// One space on the board. It is also a node in the circular linked list.
struct Property {
    std::string name;
    int cost;
    std::string owner;   // "None" when nobody owns it
    Property* next;

    Property(const std::string& n, int c) : name(n), cost(c), owner("None"), next(nullptr) {}
};
