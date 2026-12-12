#pragma once
#include <string>
#include "Property.h"
#include "Stack.h"

struct Player {
    std::string name;
    Property* position;
    int money;
    int propertyValue;        // total cost of the properties this player owns
    bool bankrupt;
    Stack<Property*> owned;   // purchase order; top = most recently bought

    Player(const std::string& n, Property* start, int cash)
        : name(n), position(start), money(cash), propertyValue(0), bankrupt(false) {}

    int netWorth() const { return money + propertyValue; }
};
