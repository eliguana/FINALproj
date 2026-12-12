// SpongeBob Monopoly - end-to-end demo path:
// choose players -> load board (circular list) -> turns (queue turn order, hash lookups,
// linked-list log) -> undo a turn (stack) -> sorted ownership (BST) -> leaderboard (heap)
// -> fewest-hop route with shortcuts (graph + BFS).
//
// Usage: ./monopoly [seed] [numPlayers]
//   If numPlayers is omitted, the program asks for it.
#include <iostream>
#include <string>
//#include "Game.h"
//#include "ShortcutGraph.h"

static const int MIN_PLAYERS = 2;
static const int MAX_PLAYERS = 6;
static const int STARTING_MONEY = 6000;
static const int MIN_TURNS = 10;

// Asks until the user enters a whole number in [lo, hi]. On end of input, returns `fallback`.
static int askForInt(const std::string& prompt, int lo, int hi, int fallback) {
    std::string line;
    while (true) {
        std::cout << prompt << " (" << lo << "-" << hi << "): " << std::flush;
        if (!std::getline(std::cin, line)) { std::cout << "\n"; return fallback; }
        try {
            std::size_t used = 0;
            int v = std::stoi(line, &used);
            if (used == line.size() && v >= lo && v <= hi) return v;
        } catch (const std::exception&) {}
        std::cout << "Please enter a whole number from " << lo << " to " << hi << ".\n";
    }
}

// Returns the number of properties loaded. Throws if the file cannot be opened or a line is malformed.
int main(int argc, char** argv) {
    const unsigned seed = argc > 1 ? static_cast<unsigned>(std::stoul(argv[1])) : 42;

    int numPlayers;
    if (argc > 2) {
        numPlayers = std::stoi(argv[2]);
        if (numPlayers < MIN_PLAYERS || numPlayers > MAX_PLAYERS) {
            std::cerr << "Number of players must be " << MIN_PLAYERS << "-" << MAX_PLAYERS << ".\n";
            return 1;
        }
    } else {
        numPlayers = askForInt("How many players?", MIN_PLAYERS, MAX_PLAYERS, 2);
    }

    Game game(seed);
    try {
        std::cout << "Loaded " << game.loadBoard("data/board.txt") << " properties.\n";
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    // Names: press Enter to accept the default. (Skipped when the count came from the command line.)
    for (int i = 1; i <= numPlayers; ++i) {
        std::string name = "Player " + std::to_string(i);
        if (argc <= 2) {
            std::cout << "Name for player " << i << " [" << name << "]: " << std::flush;
            std::string typed;
            if (std::getline(std::cin, typed) && !typed.empty()) name = typed;
        }
        game.addPlayer(name, STARTING_MONEY);
    }

    std::cout << "\nBoard:\n";
    game.board().print(std::cout);

    // Whole rounds, so every player gets the same number of turns (at least MIN_TURNS total).
    const int rounds = (MIN_TURNS + numPlayers - 1) / numPlayers;
    const int totalTurns = rounds * numPlayers;
    std::cout << "\n--- " << totalTurns << " turns (" << rounds << " rounds, " << numPlayers << " players) ---\n";
    for (int t = 1; t <= totalTurns; ++t) std::cout << "Turn " << t << ": " << game.playTurn() << "\n";

    std::cout << "\n--- Undo last turn ---\n";
    game.undoLastTurn();
    std::cout << "Undone. Next up replays that turn.\n";
    std::cout << "Replay: " << game.playTurn() << "\n";

    std::cout << "\n--- Ownership (sorted by property) ---\n";
    for (const auto& [prop, owner] : game.ownershipReport()) std::cout << "  " << prop << " -> " << owner << "\n";

    std::cout << "\n--- Leaderboard (net worth) ---\n";
    for (const auto& [name, worth] : game.leaderboard()) std::cout << "  " << name << ": $" << worth << "\n";

    std::cout << "\n--- Route planner ---\n";
    ShortcutGraph graph(game.board());
    graph.addShortcut("Patrick's Rock Pt", "Goo Lagoon Ave");  // bus route
    std::vector<std::string> path;
    if (graph.route("JAIL", "Chum Bucket St", path)) {
        std::cout << "JAIL -> Chum Bucket St in " << path.size() - 1 << " hops (no shortcut: 9): ";
        for (std::size_t i = 0; i < path.size(); ++i) std::cout << (i ? " > " : "") << path[i];
        std::cout << "\n";
    }

    std::cout << "\n--- Event log ---\n";
    int n = 1;
    game.log().forEach([&](const std::string& s) { std::cout << "  " << n++ << ". " << s << "\n"; });
    return 0;
}
