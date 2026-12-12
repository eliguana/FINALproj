// Simple tests. Build and run:  g++ -std=c++17 tests.cpp -o tests && ./tests
#include <cassert>
#include <iostream>
#include "Game.h"

int main() {
    // Circular board wraps around
    CircularBoard board;
    board.add("A", 10); board.add("B", 20); board.add("C", 30);
    assert(board.size() == 3);
    assert(board.advance(board.head(), 3) == board.head());
    assert(board.advance(board.head(), 4)->name == "B");

    // Queue is first in, first out. Stack is last in, first out.
    Queue<int> q; q.enqueue(1); q.enqueue(2);
    assert(q.dequeue() == 1 && q.dequeue() == 2 && q.empty());
    Stack<int> s; s.push(1); s.push(2);
    assert(s.pop() == 2 && s.pop() == 1 && s.empty());

    // Heap returns richest first
    Property start("Start", 0);
    Player a("A", &start, 1000), b("B", &start, 5000), c("C", &start, 3000);
    PlayerHeap heap;
    heap.push(&a); heap.push(&b); heap.push(&c);
    assert(heap.pop() == &b && heap.pop() == &c && heap.pop() == &a);

    // Game: hash lookup, buying, and the "can't buy an owned property" rule
    Game g;
    assert(g.find("Bikini Bottom Ln") != nullptr && g.find("Nope") == nullptr);
    g.addPlayer("P1");
    g.addPlayer("P2");
    g.playTurn(8);                                   // P1 -> Goo Lagoon Ave ($200), buys
    assert(g.find("Goo Lagoon Ave")->owner == "P1" && g.players()[0]->money == 5800);
    g.playTurn(8);                                   // P2 lands there: can't buy, pays $20 rent
    assert(g.find("Goo Lagoon Ave")->owner == "P1");
    assert(g.players()[1]->money == 5980 && g.players()[0]->money == 5820);

    // Bus route: Patrick's Rock Pt -> Goo Lagoon Ave
    Game bus;
    bus.addPlayer("P1");
    bus.playTurn(2);
    assert(bus.players()[0]->position->name == "Goo Lagoon Ave");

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
    assert(g3.isOver() && g3.winner() == g3.players()[0]);
    assert(g3.playTurn() == "Game over.");

    std::cout << "All tests passed\n";
    return 0;
}
