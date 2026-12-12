
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <string>
#include "Game.h"

using namespace std;

const int TURNS_TO_PLAY = 10;   // TODO: replace with: while (!game.isOver()) { ... }

int askNumberOfPlayers() {
    int n = 0;
    while (n < 2 || n > 6) {
        cout << "How many players (2-6)? ";
        if (!(cin >> n)) {
            if (cin.eof()) return 2;        // no input available: use the default
            cin.clear();
            cin.ignore(10000, '\n');
            n = 0;
        }
    }
    return n;
}

int main() {
    srand((unsigned)time(0));

    Game game;
    cout << "SpongeBob Monopoly\n\nBoard:\n";
    game.printBoard();
    cout << "\n";

    int numPlayers = askNumberOfPlayers();
    for (int i = 1; i <= numPlayers; ++i) game.addPlayer("Player " + to_string(i));

    cout << "\n--- " << TURNS_TO_PLAY << " turns ---\n";
    for (int turn = 1; turn <= TURNS_TO_PLAY; ++turn) {
        cout << "Turn " << turn << ": " << game.playTurn() << "\n";
    }

    cout << "\n--- Ownership (alphabetical) ---\n";
    game.printOwnership();

    cout << "\n--- Ranking by net worth ---\n";
    game.printRanking();

    cout << "\n--- Turn log (last 20) ---\n";
    game.printLog(20);
    return 0;
}
