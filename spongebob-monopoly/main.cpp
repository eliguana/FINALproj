// Spongebopoly - console version.
// Plays a full game until one player is left:
//   board (circular list) -> players (2-6) -> turns (queue, hash tables, stack, log)
//   -> reports using a BST (ownership), heap (ranking), merge sort + binary search, and BFS (routes).
//
// Build:  g++ -std=c++17 main.cpp -o monopoly
// Usage:  ./monopoly [players 2-6] [seed]     (with no arguments it asks for the number of players)
#include <cstdlib>
#include <ctime>
#include <exception>
#include <iostream>
#include <string>
#include <vector>
#include "Game.h"

using namespace std;

const int SHOW_ALL_TURNS = 10;     // print every turn up to here, then only key events
const int STANDINGS_EVERY = 100;   // print the live ranking every N turns
const int MAX_TURNS = 20000;       // safety cap so a game can never run forever
const int LOG_LINES_AT_END = 20;

// Reads a whole number from text. Returns false if it isn't one.
bool parseInt(const char* text, int& out) {
    char* end = nullptr;
    long v = strtol(text, &end, 10);
    if (end == text || *end != '\0' || v < -1000000 || v > 1000000) return false;
    out = (int)v;
    return true;
}

int askNumberOfPlayers() {
    int n = 0;
    while (n < MIN_PLAYERS || n > MAX_PLAYERS) {
        cout << "How many players (" << MIN_PLAYERS << "-" << MAX_PLAYERS << ")? ";
        if (!(cin >> n)) {
            if (cin.eof()) return MIN_PLAYERS;   // no input available: use the default
            cin.clear();
            cin.ignore(10000, '\n');
            n = 0;
        }
    }
    return n;
}

int main(int argc, char** argv) {
    try {
        int numPlayers = 0;
        unsigned seed = (unsigned)time(0);

        if (argc > 1) {
            if (!parseInt(argv[1], numPlayers) || numPlayers < MIN_PLAYERS || numPlayers > MAX_PLAYERS) {
                cerr << "Error: the number of players must be a whole number from " << MIN_PLAYERS
                     << " to " << MAX_PLAYERS << ".\nUsage: " << argv[0] << " [players] [seed]\n";
                return 1;
            }
        } else {
            numPlayers = askNumberOfPlayers();
        }
        if (argc > 2) {
            int s = 0;
            if (!parseInt(argv[2], s) || s < 0) {
                cerr << "Error: the seed must be a non-negative whole number.\n";
                return 1;
            }
            seed = (unsigned)s;
        }
        srand(seed);

        Game game;
        cout << "Spongebopoly (seed " << seed << ")\n\nBoard:\n";
        game.printBoard();
        cout << "\nBus routes (land on the first space to ride to the second):\n";
        for (size_t i = 0; i < game.busRoutes().size(); ++i)
            cout << "  " << game.busRoutes()[i].first << " => " << game.busRoutes()[i].second << "\n";

        for (int i = 1; i <= numPlayers; ++i) game.addPlayer("Player " + to_string(i));

        cout << "\nEveryone starts with $" << STARTING_MONEY << ". Rent is " << RENT_PERCENT
             << "% of a property's cost. If you can't pay, you sell your most recently bought property\n"
             << "(for " << SALE_PERCENT << "% of its cost) until you can; with nothing left to sell, you're bankrupt.\n"
             << "Last player standing wins.\n";

        cout << "\n--- Game start (first " << SHOW_ALL_TURNS << " turns in full; after that only sales, "
             << "bankruptcies and standings) ---\n";
        int turn = 0;
        while (!game.isOver() && turn < MAX_TURNS) {
            ++turn;
            string msg = game.playTurn();
            bool keyEvent = msg.find("SOLD") != string::npos || msg.find("BANKRUPT") != string::npos;
            if (turn <= SHOW_ALL_TURNS || keyEvent) cout << "Turn " << turn << ": " << msg << "\n";
            if (turn % STANDINGS_EVERY == 0 && !game.isOver()) {
                cout << "\n  Standings after " << turn << " turns:\n";
                game.printRanking();
                cout << "\n";
            }
        }

        cout << "\n--- Result after " << turn << " turns ---\n";
        if (game.winner() != nullptr) cout << "Winner: " << game.winner()->name << "\n";
        else cout << "No winner within " << MAX_TURNS << " turns; the richest player leads.\n";

        cout << "\n--- Ownership (BST, alphabetical) ---\n";
        game.printOwnership();

        cout << "\n--- Final ranking (heap, by net worth) ---\n";
        game.printRanking();

        cout << "\n--- Properties by cost (merge sort) ---\n";
        game.printPropertiesByCost();

        cout << "\n--- Searching ---\n";
        Property* found = game.searchByName("Bikini Bottom Ln");
        cout << "Binary search for \"Bikini Bottom Ln\": "
             << (found ? "found, cost $" + to_string(found->cost) : string("not found")) << "\n";
        cout << "Binary search for \"Nowhere Rd\": " << (game.searchByName("Nowhere Rd") ? "found" : "not found") << "\n";

        vector<string> path;
        if (game.route("JAIL", "Goo Lagoon Ave", path)) {
            cout << "BFS route JAIL -> Goo Lagoon Ave (" << path.size() - 1 << " hops): ";
            for (size_t i = 0; i < path.size(); ++i) cout << (i ? " > " : "") << path[i];
            cout << "\n";
        }

        int total = game.logSize();
        cout << "\n--- Turn log (last " << (total < LOG_LINES_AT_END ? total : LOG_LINES_AT_END) << " of " << total << ") ---\n";
        game.printLog(LOG_LINES_AT_END);
        return 0;
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}
