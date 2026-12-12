#pragma once
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "BinarySearchTree.h"
#include "CircularBoard.h"
#include "HashTable.h"
#include "LinkedList.h"
#include "Player.h"
#include "PlayerHeap.h"
#include "Queue.h"
#include "ShortcutGraph.h"

const int STARTING_MONEY = 6000;
const int RENT_PERCENT = 10;   // rent = 10% of the property's cost
const int SALE_PERCENT = 50;   // a forced sale pays 50% of the property's cost

class Game {
    CircularBoard board_;                 // circular linked list
    HashTable<Property*> propertyIndex_;  // hash table: name -> property
    HashTable<Player*> playerIndex_;      // hash table: name -> player
    ShortcutGraph shortcuts_;             // graph (scaffold)
    std::vector<Player*> players_;        // dynamic array
    Queue<Player*> turns_;                // queue: turn order
    LinkedList<std::string> log_;         // singly linked list: turn log

    void setupBoard() {
        const char* names[] = {"JAIL", "Krusty Krab Ave", "Patrick's Rock Pt", "The Clarinet Shack Ln",
                               "Weenie Hut Juniors St", "Cozy Pineapple Ave", "Driving School Lane",
                               "Bikini Bottom Ln", "Goo Lagoon Ave", "Chum Bucket St"};
        const int costs[] = {0, 10000, 500, 100, 670, 800, 300, 5000, 200, 50};
        for (int i = 0; i < 10; ++i) {
            Property* p = board_.add(names[i], costs[i]);
            propertyIndex_.put(names[i], p);
        }
        shortcuts_.addShortcut("Patrick's Rock Pt", "Goo Lagoon Ave");
        shortcuts_.addShortcut("Chum Bucket St", "JAIL");
    }

    // The renter pays rent. If they can't, they sell their most recently bought
    // property (stack pop) until they can. With nothing left to sell, they go bankrupt.
    void payRent(Player* p, Property* spot, std::ostringstream& out) {
        Player* owner = playerIndex_.get(spot->owner);
        int rent = spot->cost * RENT_PERCENT / 100;
        out << "Owned by " << owner->name << " (can't buy). Rent is $" << rent << ". ";

        while (p->money < rent && !p->owned.empty()) {
            Property* sold = p->owned.pop();
            int proceeds = sold->cost * SALE_PERCENT / 100;
            sold->owner = "None";
            p->propertyValue -= sold->cost;
            p->money += proceeds;
            out << "Short on cash: SOLD " << sold->name << " for $" << proceeds << ". ";
        }

        int paid = (rent < p->money) ? rent : p->money;
        p->money -= paid;
        owner->money += paid;
        if (paid < rent) {
            p->bankrupt = true;
            out << "BANKRUPT! Paid the last $" << paid << " and is out of the game.";
        } else {
            out << "Paid $" << paid << " rent.";
        }
    }

public:
    Game() { setupBoard(); }
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;
    ~Game() {
        for (size_t i = 0; i < players_.size(); ++i) delete players_[i];
    }

    void addPlayer(const std::string& name, int money = STARTING_MONEY) {
        Player* p = new Player(name, board_.head(), money);
        players_.push_back(p);
        playerIndex_.put(name, p);
        turns_.enqueue(p);
    }

    // Plays one turn. Pass a roll (1-6) to force it, or leave it out for a random roll.
    std::string playTurn(int roll = 0) {
        if (isOver()) return "Game over.";
        if (roll <= 0) roll = std::rand() % 6 + 1;

        Player* p = turns_.dequeue();
        p->position = board_.advance(p->position, roll);

        std::ostringstream out;
        out << p->name << " rolled " << roll << " and landed on " << p->position->name << ". ";

        std::string destination = shortcuts_.shortcutFrom(p->position->name);
        if (destination != "") {
            Property* d = propertyIndex_.get(destination);
            if (d != nullptr) {
                out << "Bus stop! Rode the bus to " << d->name << ". ";
                p->position = d;
            }
        }

        Property* spot = p->position;
        if (spot->owner == "None") {
            if (spot->cost == 0) {
                out << "Nothing to buy here.";
            } else if (p->money < spot->cost) {
                out << "Can't afford $" << spot->cost << ".";
            } else {
                spot->owner = p->name;
                p->money -= spot->cost;
                p->propertyValue += spot->cost;
                p->owned.push(spot);
                out << "Bought it for $" << spot->cost << ".";
            }
        } else if (spot->owner == p->name) {
            out << "Already owns it.";
        } else {
            payRent(p, spot, out);
        }

        if (!p->bankrupt) turns_.enqueue(p);   // bankrupt players leave the turn order
        log_.push_back(out.str());
        return out.str();
    }

    bool isOver() const { return players_.size() >= 2 && turns_.size() <= 1; }

    Player* winner() const {
        if (!isOver()) return nullptr;
        for (size_t i = 0; i < players_.size(); ++i) {
            if (!players_[i]->bankrupt) return players_[i];
        }
        return nullptr;
    }

    Property* find(const std::string& name) const { return propertyIndex_.get(name); }
    const std::vector<Player*>& players() const { return players_; }

    void printBoard() const { board_.print(); }

    void printLog(int lastN) const { log_.printLast(lastN); }

    // Owned properties in alphabetical order (binary search tree).
    void printOwnership() const {
        BinarySearchTree tree;
        Property* cur = board_.head();
        do {
            if (cur->owner != "None") tree.insert(cur->name, cur->owner);
            cur = cur->next;
        } while (cur != board_.head());

        std::vector<std::pair<std::string, std::string> > rows;
        tree.inOrder(rows);
        if (rows.empty()) std::cout << "  (nobody owns anything yet)\n";
        for (size_t i = 0; i < rows.size(); ++i) {
            std::cout << "  " << rows[i].first << " -> " << rows[i].second << "\n";
        }
    }

    // Players from richest to poorest (heap).
    void printRanking() const {
        PlayerHeap heap;
        for (size_t i = 0; i < players_.size(); ++i) heap.push(players_[i]);
        int place = 1;
        while (!heap.empty()) {
            Player* p = heap.pop();
            std::cout << "  " << place++ << ". " << p->name << ": $" << p->netWorth();
            if (p->bankrupt) std::cout << " (bankrupt)";
            std::cout << "\n";
        }
    }
};
