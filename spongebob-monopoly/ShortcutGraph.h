#pragma once
#include <string>
#include <vector>

// Bus routes between board spaces. Landing on the "from" space takes you to the "to" space.
//
// SCAFFOLD ONLY: for now this is just a list of edges, enough for the game to use shortcuts.
// TODO (final project): make it a real graph and add breadth-first search:
//   - one node per board space, with an edge from each space to the next one
//   - addShortcut adds one more edge
//   - route(from, to) uses BFS (with a Queue) to find the path with the fewest hops

class ShortcutGraph {
    std::vector<std::string> from_;
    std::vector<std::string> to_;
public:

    // Adds a bus route from `from` to `to`.  The route is one-way; there is no route back unless you add one.
    void addShortcut(const std::string& from, const std::string& to) {
        from_.push_back(from);
        to_.push_back(to);
    }

    // Returns where the bus goes from `name`, or "" if it isn't a bus stop.
    std::string shortcutFrom(const std::string& name) const {
        for (size_t i = 0; i < from_.size(); ++i) {
            if (from_[i] == name) return to_[i];
        }
        return "";
    }
};
