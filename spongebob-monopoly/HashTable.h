#pragma once
#include <string>
#include <utility>
#include <vector>

// Hash table with chaining (each bucket is a small vector of key/value pairs).
// Roles: look up a property by name, a player by name, and a graph vertex by name.
// The table doubles its number of buckets when it gets more than 75% full,
// so lookups stay O(1) on average no matter how many entries are added.
template <typename V>
class HashTable {
    typedef std::vector<std::pair<std::string, V> > Bucket;
    std::vector<Bucket> buckets_;
    int count_;

    static int hashOf(const std::string& key, int numBuckets) {
        unsigned int h = 0;
        for (size_t i = 0; i < key.size(); ++i) h = h * 31 + (unsigned char)key[i];
        return (int)(h % (unsigned int)numBuckets);
    }

    void grow() {
        std::vector<Bucket> bigger(buckets_.size() * 2);
        for (size_t b = 0; b < buckets_.size(); ++b) {
            for (size_t i = 0; i < buckets_[b].size(); ++i) {
                bigger[hashOf(buckets_[b][i].first, (int)bigger.size())].push_back(buckets_[b][i]);
            }
        }
        buckets_.swap(bigger);
    }
public:
    HashTable() : buckets_(16), count_(0) {}

    void put(const std::string& key, V value) {
        Bucket& bucket = buckets_[hashOf(key, (int)buckets_.size())];
        for (size_t i = 0; i < bucket.size(); ++i) {
            if (bucket[i].first == key) { bucket[i].second = value; return; }
        }
        if ((count_ + 1) * 4 > (int)buckets_.size() * 3) grow();
        buckets_[hashOf(key, (int)buckets_.size())].push_back(std::make_pair(key, value));
        ++count_;
    }

    bool contains(const std::string& key) const {
        const Bucket& bucket = buckets_[hashOf(key, (int)buckets_.size())];
        for (size_t i = 0; i < bucket.size(); ++i) {
            if (bucket[i].first == key) return true;
        }
        return false;
    }

    // Returns the value, or V() (nullptr for pointers, 0 for numbers) if the key isn't there.
    V get(const std::string& key) const {
        const Bucket& bucket = buckets_[hashOf(key, (int)buckets_.size())];
        for (size_t i = 0; i < bucket.size(); ++i) {
            if (bucket[i].first == key) return bucket[i].second;
        }
        return V();
    }

    int size() const { return count_; }
};
