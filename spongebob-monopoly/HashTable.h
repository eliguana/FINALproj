#pragma once
#include <string>
#include <utility>
#include <vector>

// A simple hash table implementation that maps strings to values of type V.  This is
// used to implement the various maps in the game, such as the map from property names to Property objects, and the map from player names to Player objects.  The hash table
// is implemented as an array of buckets, where each bucket is a vector of key-value pairs.

template <typename V>
class HashTable {
    enum { NUM_BUCKETS = 16 };
    std::vector<std::pair<std::string, V> > buckets_[NUM_BUCKETS];

    static int hashOf(const std::string& key) {
        unsigned int h = 0;
        for (size_t i = 0; i < key.size(); ++i) h = h * 31 + (unsigned char)key[i];
        return (int)(h % (unsigned int)NUM_BUCKETS);
    }
public:
    // Inserts or updates the value for the given key.
    void put(const std::string& key, V value) {
        std::vector<std::pair<std::string, V> >& bucket = buckets_[hashOf(key)];
        for (size_t i = 0; i < bucket.size(); ++i) {
            if (bucket[i].first == key) { bucket[i].second = value; return; }
        }
        bucket.push_back(std::make_pair(key, value));
    }

    // Returns the value, or V() (nullptr for pointers) if the key isn't there.
    V get(const std::string& key) const {
        const std::vector<std::pair<std::string, V> >& bucket = buckets_[hashOf(key)];
        for (size_t i = 0; i < bucket.size(); ++i) {
            if (bucket[i].first == key) return bucket[i].second;
        }
        return V();
    }
};
