// Tests for Spongebopoly. Build and run:  g++ -std=c++17 tests.cpp -o tests && ./tests
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include "Game.h"

// Runs `code` and checks that it throws an exception of type `ex`.
#define ASSERT_THROWS(code, ex) \
    do { bool threw_ = false; try { code; } catch (const ex&) { threw_ = true; } assert(threw_); } while (0)

void testCircularBoard() {
    CircularBoard board;
    assert(board.find("A") == nullptr && !board.remove("A"));            // empty board
    board.add("A", 10); board.add("B", 20); board.add("C", 30);
    assert(board.size() == 3);
    assert(board.advance(board.head(), 3) == board.head());              // full lap
    assert(board.advance(board.head(), 4)->name == "B");                 // wraps around
    assert(board.find("C")->cost == 30 && board.find("Z") == nullptr);   // linear search
    assert(board.remove("B") && board.size() == 2);                      // remove middle
    assert(board.find("B") == nullptr && board.head()->next->next == board.head());
    assert(board.remove("A") && board.head()->name == "C");              // remove head
    assert(board.add("D", 40)->next == board.head());                    // still circular after changes
    assert(board.remove("D") && board.remove("C") && board.size() == 0); // remove tail, then last node
    assert(board.head() == nullptr && !board.remove("C"));
}

void testQueueStackList() {
    Queue<int> q;
    q.enqueue(1); q.enqueue(2);
    assert(q.front() == 1 && q.dequeue() == 1 && q.dequeue() == 2 && q.empty());
    ASSERT_THROWS(q.dequeue(), std::runtime_error);
    Stack<int> s;
    s.push(1); s.push(2);
    assert(s.pop() == 2 && s.pop() == 1 && s.empty());
    ASSERT_THROWS(s.pop(), std::runtime_error);

    LinkedList<std::string> list;
    for (int i = 1; i <= 5; ++i) list.push_back("e" + std::to_string(i));
    std::vector<std::string> last;
    list.collectLast(3, last);
    assert(last.size() == 3 && last[0] == "e3" && last[2] == "e5");
    last.clear();
    list.collectLast(10, last);
    assert(last.size() == 5);                                            // asking for more than exist
    assert(list.pop_front() == "e1" && list.size() == 4);
}

void testHashTable() {
    HashTable<int> table;
    assert(!table.contains("x") && table.get("x") == 0);
    for (int i = 0; i < 200; ++i) table.put("key" + std::to_string(i), i);   // forces several resizes
    assert(table.size() == 200);
    for (int i = 0; i < 200; ++i) assert(table.get("key" + std::to_string(i)) == i);
    table.put("key7", 999);                                              // update, not duplicate
    assert(table.get("key7") == 999 && table.size() == 200);
}

void testHeapBstSort() {
    Property start("Start", 0);
    Player a("A", &start, 1000), b("B", &start, 5000), c("C", &start, 3000);
    PlayerHeap heap;
    heap.push(&a); heap.push(&b); heap.push(&c);
    assert(heap.pop() == &b && heap.pop() == &c && heap.pop() == &a && heap.empty());
    ASSERT_THROWS(heap.pop(), std::runtime_error);

    BinarySearchTree tree;
    tree.insert("pear", "1"); tree.insert("apple", "2"); tree.insert("zebra", "3"); tree.insert("apple", "9");
    std::vector<std::pair<std::string, std::string> > rows;
    tree.inOrder(rows);
    assert(rows.size() == 3 && rows[0].first == "apple" && rows[0].second == "9" && rows[2].first == "zebra");

    // Merge sort is correct and stable
    Property p1("p1", 300), p2("p2", 100), p3("p3", 300), p4("p4", 50), p5("p5", 100);
    std::vector<Property*> list;
    list.push_back(&p1); list.push_back(&p2); list.push_back(&p3); list.push_back(&p4); list.push_back(&p5);
    mergeSort(list, CostLess());
    assert(list[0] == &p4 && list[1] == &p2 && list[2] == &p5 && list[3] == &p1 && list[4] == &p3);
    std::vector<Property*> empty;
    mergeSort(empty, CostLess());
    assert(empty.empty());

    // Binary search by cost and by name
    assert(countAtMostCost(list, 49) == 0 && countAtMostCost(list, 50) == 1 && countAtMostCost(list, 100) == 3);
    assert(countAtMostCost(list, 299) == 3 && countAtMostCost(list, 300) == 5 && countAtMostCost(list, 99999) == 5);
    assert(countAtMostCost(empty, 100) == 0);
    mergeSort(list, NameLess());
    assert(binarySearchByName(list, "p3") == &p3 && binarySearchByName(list, "p1") == &p1);
    assert(binarySearchByName(list, "zzz") == nullptr && binarySearchByName(empty, "p1") == nullptr);
}

void testGraph() {
    ShortcutGraph g;
    g.addSpace("A"); g.addSpace("B"); g.addSpace("C"); g.addSpace("D"); g.addSpace("E");
    g.closeLoop();
    std::vector<std::string> path;
    assert(g.route("A", "D", path) && path.size() == 4 && path[0] == "A" && path[3] == "D");
    assert(g.route("D", "B", path) && path.size() == 4);                 // D > E > A > B (wraps)
    assert(g.route("C", "C", path) && path.size() == 1);                 // already there
    assert(g.addShortcut("A", "D") && g.shortcutFrom("A") == "D");
    assert(g.route("A", "D", path) && path.size() == 2);                 // shortcut is fewer hops
    assert(!g.addShortcut("A", "C"));                                    // one bus route per space
    assert(!g.addShortcut("A", "A") && !g.addShortcut("A", "Nope") && !g.addShortcut("Nope", "A"));
    assert(g.shortcutFrom("B") == "" && g.shortcutFrom("Nope") == "");
    assert(!g.route("A", "Nope", path) && path.empty() && !g.route("Nope", "A", path));
    assert(g.vertexCount() == 5);
}

void testGameRules() {
    Game g;
    assert(g.find("Bikini Bottom Ln") != nullptr && g.find("Nope") == nullptr);
    assert(g.playTurn() == "No players.");
    g.addPlayer("P1");
    g.addPlayer("P2");
    g.playTurn(8);                                   // P1 -> Goo Lagoon Ave ($200), buys
    assert(g.find("Goo Lagoon Ave")->owner == "P1" && g.players()[0]->money == 5800);
    assert(g.lastRoll() == 8 && g.turnCount() == 1 && g.currentPlayer() == g.players()[1]);
    g.playTurn(8);                                   // P2 lands there: can't buy, pays $20 rent
    assert(g.find("Goo Lagoon Ave")->owner == "P1");
    assert(g.players()[1]->money == 5980 && g.players()[0]->money == 5820);
    g.playTurn(1);                                   // P1 -> Chum Bucket St, a bus stop back to JAIL
    assert(g.players()[0]->position->name == "JAIL" && g.find("Chum Bucket St")->owner == "None");

    // Algorithms inside the game
    std::vector<Property*> unowned = g.propertiesByCost(true);
    assert(unowned.size() == 8 && unowned.front()->cost == 50 && unowned.back()->cost == 10000);
    for (size_t i = 1; i < unowned.size(); ++i) assert(unowned[i - 1]->cost <= unowned[i]->cost);
    assert(g.propertiesByCost(false).size() == 9);
    assert(g.affordableCount(*g.players()[0]) == 7);                     // $5820 buys 7 of the 8 unowned (not Krusty Krab Ave)
    Player poor("Poor", g.find("JAIL"), 150);
    assert(g.affordableCount(poor) == 2);                                // Chum Bucket ($50) and Clarinet Shack ($100)
    assert(g.searchByName("Cozy Pineapple Ave")->cost == 800 && g.searchByName("Nowhere") == nullptr);
    std::vector<Property*> byName = g.propertiesByName();
    for (size_t i = 1; i < byName.size(); ++i) assert(byName[i - 1]->name < byName[i]->name);

    std::vector<std::string> path;
    assert(g.route("JAIL", "Goo Lagoon Ave", path) && path.size() == 4); // 3 hops using the Patrick's Rock Pt bus
    assert(g.route("Goo Lagoon Ave", "Patrick's Rock Pt", path) && path.size() == 5);
    assert(!g.route("JAIL", "Nowhere", path));

    // Reports
    std::vector<std::pair<std::string, std::string> > owned = g.ownership();
    assert(owned.size() == 1 && owned[0].first == "Goo Lagoon Ave" && owned[0].second == "P1");
    std::vector<Player*> order = g.ranking();
    assert(order.size() == 2 && order[0]->netWorth() >= order[1]->netWorth());
    assert(g.recentLog(2).size() == 2 && g.recentLog(99).size() == 3 && g.logSize() == 3);

    // Bus route from Patrick's Rock Pt
    Game bus;
    bus.addPlayer("P1");
    bus.playTurn(2);
    assert(bus.players()[0]->position->name == "Goo Lagoon Ave");
}

void testForcedSaleAndBankruptcy() {
    // Stack: forced sale sells the MOST RECENTLY bought property first
    Game g2;
    g2.addPlayer("P1");
    g2.addPlayer("P2", 360);
    g2.playTurn(4);   // P1 buys Weenie Hut Juniors St ($670)
    g2.playTurn(3);   // P2 buys The Clarinet Shack Ln ($100) -> $260
    g2.playTurn(6);   // P1 -> JAIL
    g2.playTurn(5);   // P2 buys Goo Lagoon Ave ($200) -> $60
    g2.playTurn(4);   // P1 -> Weenie Hut (already owns it)
    g2.playTurn(6);   // P2 lands on Weenie Hut: rent $67, has $60 -> sells Goo Lagoon (newest) for $100
    assert(g2.find("Goo Lagoon Ave")->owner == "None");
    assert(g2.find("The Clarinet Shack Ln")->owner == "P2");
    assert(g2.players()[1]->money == 93 && g2.players()[0]->money == 5397);
    assert(!g2.players()[1]->bankrupt && !g2.isOver());

    // Bankruptcy: everything sold, still can't pay -> out of the game, last player wins
    Game g3;
    g3.addPlayer("P1", 20000);
    g3.addPlayer("P2", 450);
    g3.playTurn(1);   // P1 buys Krusty Krab Ave ($10000)
    g3.playTurn(3);   // P2 buys The Clarinet Shack Ln ($100) -> $350
    g3.playTurn(1);   // P1 rides the bus to Goo Lagoon Ave, buys ($200)
    g3.playTurn(3);   // P2 buys Driving School Lane ($300) -> $50
    g3.playTurn(1);   // P1 -> Chum Bucket St, bus to JAIL
    g3.playTurn(5);   // P2 lands on Krusty Krab Ave: rent $1000, sells Driving School then Clarinet Shack, still short
    assert(g3.players()[1]->bankrupt);
    assert(g3.find("Driving School Lane")->owner == "None" && g3.find("The Clarinet Shack Ln")->owner == "None");
    assert(g3.players()[0]->money == 10050);
    assert(g3.isOver() && g3.winner() == g3.players()[0] && g3.currentPlayer() == nullptr);
    assert(g3.playTurn() == "Game over.");
}

void testErrorHandling() {
    Game g;
    ASSERT_THROWS(g.addPlayer(""), std::invalid_argument);               // empty name
    g.addPlayer("P1");
    ASSERT_THROWS(g.addPlayer("P1"), std::invalid_argument);             // duplicate name
    ASSERT_THROWS(g.addPlayer("P2", -5), std::invalid_argument);         // negative money
    assert(g.players().size() == 1);                                     // failed adds changed nothing
    for (int i = 2; i <= MAX_PLAYERS; ++i) g.addPlayer("P" + std::to_string(i));
    ASSERT_THROWS(g.addPlayer("P7"), std::invalid_argument);             // too many players
    assert(g.players().size() == (size_t)MAX_PLAYERS);
    assert(!g.isOver() && g.winner() == nullptr);                        // not over until players are eliminated
    Game solo;
    solo.addPlayer("Only");
    assert(!solo.isOver());                                              // one player doesn't count as a finished game
}

void testFullRandomGames() {
    // Every random game must finish with exactly one winner.
    for (unsigned seed = 1; seed <= 30; ++seed) {
        srand(seed);
        Game g;
        int players = MIN_PLAYERS + (int)(seed % (MAX_PLAYERS - MIN_PLAYERS + 1));
        for (int i = 1; i <= players; ++i) g.addPlayer("P" + std::to_string(i));
        int turns = 0;
        while (!g.isOver() && turns < 100000) { g.playTurn(); ++turns; }
        assert(g.isOver() && g.winner() != nullptr && !g.winner()->bankrupt);
        int alive = 0;
        for (size_t i = 0; i < g.players().size(); ++i) if (!g.players()[i]->bankrupt) ++alive;
        assert(alive == 1);
    }
}

void testPlayerCounts() {
    Game g4;
    for (int i = 1; i <= 4; ++i) g4.addPlayer("P" + std::to_string(i));
    for (int i = 0; i < 4; ++i) g4.playTurn(1);
    for (size_t i = 0; i < g4.players().size(); ++i) assert(g4.players()[i]->position->name == "Krusty Krab Ave");
    g4.playTurn(1);                         // back to P1, who lands on the bus stop
    assert(g4.players()[0]->position->name == "Goo Lagoon Ave");
    assert(g4.players()[1]->position->name == "Krusty Krab Ave");
}

int main() {
    testCircularBoard();
    testQueueStackList();
    testHashTable();
    testHeapBstSort();
    testGraph();
    testGameRules();
    testForcedSaleAndBankruptcy();
    testErrorHandling();
    testFullRandomGames();
    testPlayerCounts();
    std::cout << "All tests passed (10 test groups)\n";
    return 0;
    
}
