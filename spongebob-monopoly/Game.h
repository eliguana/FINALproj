#pragma once
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "Algorithms.h"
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
const int MIN_PLAYERS = 2;
const int MAX_PLAYERS = 6;

class Game {
    CircularBoard board_;                 // circular linked list
    HashTable<Property*> propertyIndex_;  // hash table: name -> property
    HashTable<Player*> playerIndex_;      // hash table: name -> player
    ShortcutGraph graph_;                 // graph: board spaces + bus routes
    std::vector<std::pair<std::string, std::string> > busRoutes_;
    std::vector<Player*> players_;        // dynamic array
    Queue<Player*> turns_;                // queue: turn order
    LinkedList<std::string> log_;         // singly linked list: turn log
    int lastRoll_;
    int turnCount_;
    std::string lastMessage_;

    void setupBoard() {
        const char* names[] = {"JAIL", "Krusty Krab Ave", "Patrick's Rock Pt", "The Clarinet Shack Ln",
                               "Weenie Hut Juniors St", "Cozy Pineapple Ave", "Driving School Lane",
                               "Bikini Bottom Ln", "Goo Lagoon Ave", "Chum Bucket St"};
        const int costs[] = {0, 10000, 500, 100, 670, 800, 300, 5000, 200, 50};
        for (int i = 0; i < 10; ++i) {
            Property* p = board_.add(names[i], costs[i]);
            propertyIndex_.put(names[i], p);
            graph_.addSpace(names[i]);
        }
        graph_.closeLoop();
        addBusRoute("Patrick's Rock Pt", "Goo Lagoon Ave");
        addBusRoute("Chum Bucket St", "JAIL");
    }

    void addBusRoute(const std::string& from, const std::string& to) {
        if (graph_.addShortcut(from, to)) busRoutes_.push_back(std::make_pair(from, to));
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
    Game() : lastRoll_(0), turnCount_(0) { setupBoard(); }
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;
    ~Game() {
        for (size_t i = 0; i < players_.size(); ++i) delete players_[i];
    }

    // Throws std::invalid_argument for an empty or duplicate name, negative money,
    // or more than MAX_PLAYERS players.
    void addPlayer(const std::string& name, int money = STARTING_MONEY) {
        if (name.empty()) throw std::invalid_argument("player name cannot be empty");
        if (playerIndex_.contains(name)) throw std::invalid_argument("duplicate player name: " + name);
        if ((int)players_.size() >= MAX_PLAYERS) throw std::invalid_argument("a game has at most 6 players");
        if (money < 0) throw std::invalid_argument("starting money cannot be negative");

        Player* p = new Player(name, board_.head(), money);
        players_.push_back(p);
        playerIndex_.put(name, p);
        turns_.enqueue(p);
    }

    // Plays one turn. Pass a roll (1 or more) to force it, or leave it out for a random roll.
    std::string playTurn(int roll = 0) {
        if (turns_.empty()) return "No players.";
        if (isOver()) return "Game over.";
        if (roll <= 0) roll = std::rand() % 6 + 1;

        Player* p = turns_.dequeue();
        p->position = board_.advance(p->position, roll);

        std::ostringstream out;
        out << p->name << " rolled " << roll << " and landed on " << p->position->name << ". ";

        std::string destination = graph_.shortcutFrom(p->position->name);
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
        lastRoll_ = roll;
        ++turnCount_;
        lastMessage_ = out.str();
        return lastMessage_;
    }

    bool isOver() const { return players_.size() >= 2 && turns_.size() <= 1; }

    Player* winner() const {
        if (!isOver()) return nullptr;
        for (size_t i = 0; i < players_.size(); ++i) {
            if (!players_[i]->bankrupt) return players_[i];
        }
        return nullptr;
    }

    // Whose turn is next (front of the queue), or nullptr if there is no one.
    Player* currentPlayer() const {
        if (turns_.empty() || isOver()) return nullptr;
        return turns_.front();
    }

    // ---- lookups --------------------------------------------------------------
    Property* find(const std::string& name) const { return propertyIndex_.get(name); }     // hash table
    const std::vector<Player*>& players() const { return players_; }
    int lastRoll() const { return lastRoll_; }
    int turnCount() const { return turnCount_; }
    const std::string& lastMessage() const { return lastMessage_; }
    const std::vector<std::pair<std::string, std::string> >& busRoutes() const { return busRoutes_; }

    // All spaces in board order (one lap around the circular list).
    std::vector<Property*> spaces() const {
        std::vector<Property*> out;
        Property* cur = board_.head();
        if (cur == nullptr) return out;
        do {
            out.push_back(cur);
            cur = cur->next;
        } while (cur != board_.head());
        return out;
    }

    // ---- sorting and searching algorithms ------------------------------------
    // Properties for sale (cost > 0), sorted by cost with merge sort. Optionally only unowned ones.
    std::vector<Property*> propertiesByCost(bool onlyUnowned) const {
        std::vector<Property*> list;
        std::vector<Property*> all = spaces();
        for (size_t i = 0; i < all.size(); ++i) {
            if (all[i]->cost > 0 && (!onlyUnowned || all[i]->owner == "None")) list.push_back(all[i]);
        }
        mergeSort(list, CostLess());
        return list;
    }

    // All spaces sorted by name with merge sort.
    std::vector<Property*> propertiesByName() const {
        std::vector<Property*> list = spaces();
        mergeSort(list, NameLess());
        return list;
    }

    // Binary search over the name-sorted list. (In-game lookups use the hash table; this
    // shows the O(log n) alternative, which first needs the O(n log n) sort.)
    Property* searchByName(const std::string& name) const {
        return binarySearchByName(propertiesByName(), name);
    }

    // How many unowned properties this player could buy right now (merge sort + binary search).
    int affordableCount(const Player& p) const {
        return countAtMostCost(propertiesByCost(true), p.money);
    }

    // Fewest-hop route between two spaces, counting bus routes (graph + BFS).
    bool route(const std::string& from, const std::string& to, std::vector<std::string>& path) const {
        return graph_.route(from, to, path);
    }

    // ---- reports ----------------------------------------------------------------
    // Owned properties in alphabetical order (binary search tree).
    std::vector<std::pair<std::string, std::string> > ownership() const {
        BinarySearchTree tree;
        std::vector<Property*> all = spaces();
        for (size_t i = 0; i < all.size(); ++i) {
            if (all[i]->owner != "None") tree.insert(all[i]->name, all[i]->owner);
        }
        std::vector<std::pair<std::string, std::string> > rows;
        tree.inOrder(rows);
        return rows;
    }

    // Players from richest to poorest (heap).
    std::vector<Player*> ranking() const {
        PlayerHeap heap;
        for (size_t i = 0; i < players_.size(); ++i) heap.push(players_[i]);
        std::vector<Player*> out;
        while (!heap.empty()) out.push_back(heap.pop());
        return out;
    }

    // The last n turn-log entries (oldest first).
    std::vector<std::string> recentLog(int n) const {
        std::vector<std::string> out;
        log_.collectLast(n, out);
        return out;
    }
    int logSize() const { return log_.size(); }

    // ---- console printing -----------------------------------------------------
    void printBoard() const { board_.print(); }
    void printLog(int lastN) const { log_.printLast(lastN); }

    void printOwnership() const {
        std::vector<std::pair<std::string, std::string> > rows = ownership();
        if (rows.empty()) std::cout << "  (nobody owns anything yet)\n";
        for (size_t i = 0; i < rows.size(); ++i) {
            std::cout << "  " << rows[i].first << " -> " << rows[i].second << "\n";
        }
    }

    void printRanking() const {
        std::vector<Player*> order = ranking();
        for (size_t i = 0; i < order.size(); ++i) {
            std::cout << "  " << (i + 1) << ". " << order[i]->name << ": $" << order[i]->netWorth();
            if (order[i]->bankrupt) std::cout << " (bankrupt)";
            std::cout << "\n";
        }
    }

    void printPropertiesByCost() const {
        std::vector<Property*> list = propertiesByCost(false);
        for (size_t i = 0; i < list.size(); ++i) {
            std::cout << "  $" << list[i]->cost << "  " << list[i]->name << "  (owner: " << list[i]->owner << ")\n";
        }
    }
};
