#pragma once
#include <string>
#include <utility>
#include <vector>
#include "HashTable.h"
#include "Queue.h"

// Directed graph of board spaces (adjacency list).
//   - one vertex per space, in board order
//   - an edge from each space to the next one (the last connects back to the first)
//   - extra one-way edges for bus routes: landing on a bus stop sends you along its route
// Roles: players ride the bus routes, and route() uses breadth-first search to find the
// path with the fewest hops between any two spaces.
// Space: O(V + E).
class ShortcutGraph {
    std::vector<std::string> names_;            // vertex id -> space name
    std::vector<std::vector<int> > adj_;        // adjacency list: adj_[v] = vertices v points to
    std::vector<int> busTo_;                    // busTo_[v] = destination of v's bus route, or -1
    HashTable<int> idOf_;                       // space name -> vertex id
public:
    // Adds the next space on the board and links the previous space to it.
    void addSpace(const std::string& name) {
        int id = (int)names_.size();
        names_.push_back(name);
        adj_.push_back(std::vector<int>());
        busTo_.push_back(-1);
        idOf_.put(name, id);
        if (id > 0) adj_[id - 1].push_back(id);
    }

    // Call once after the last space: links the last space back to the first.
    void closeLoop() {
        if (names_.size() > 1) adj_.back().push_back(0);
    }

    // Adds a one-way bus route. Returns false if a name is unknown, from == to,
    // or `from` already has a bus route.
    bool addShortcut(const std::string& from, const std::string& to) {
        if (!idOf_.contains(from) || !idOf_.contains(to) || from == to) return false;
        int f = idOf_.get(from), t = idOf_.get(to);
        if (busTo_[f] != -1) return false;
        busTo_[f] = t;
        adj_[f].push_back(t);
        return true;
    }

    // Where the bus goes from `name`, or "" if it isn't a bus stop.
    std::string shortcutFrom(const std::string& name) const {
        if (!idOf_.contains(name)) return "";
        int b = busTo_[idOf_.get(name)];
        return b == -1 ? "" : names_[b];
    }

    int vertexCount() const { return (int)names_.size(); }

    // Breadth-first search. Fills `path` with the space names from `from` to `to`
    // (both included) using the fewest hops. Returns false if either name is unknown.
    // O(V + E) time.
    bool route(const std::string& from, const std::string& to, std::vector<std::string>& path) const {
        path.clear();
        if (!idOf_.contains(from) || !idOf_.contains(to)) return false;
        int start = idOf_.get(from), goal = idOf_.get(to);

        std::vector<int> parent(names_.size(), -1);
        std::vector<char> seen(names_.size(), 0);
        Queue<int> frontier;
        seen[start] = 1;
        frontier.enqueue(start);

        while (!frontier.empty()) {
            int v = frontier.dequeue();
            if (v == goal) break;
            for (size_t i = 0; i < adj_[v].size(); ++i) {
                int next = adj_[v][i];
                if (!seen[next]) {
                    seen[next] = 1;
                    parent[next] = v;
                    frontier.enqueue(next);
                }
            }
        }
        if (!seen[goal]) return false;

        for (int v = goal; v != -1; v = parent[v]) path.push_back(names_[v]);
        // path was built goal -> start, so reverse it
        for (size_t i = 0, j = path.size() - 1; i < j; ++i, --j) std::swap(path[i], path[j]);
        return true;
    }
};
