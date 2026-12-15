#pragma once
#include <string>
#include <vector>
#include "Property.h"

// ---- Sorting ----------------------------------------------------------------

// Merge sort. less(a, b) is true when a should come before b.
// O(n log n) time, O(n) extra space, and stable (equal items keep their order).
template <typename T, typename Less>
void mergeSortRange(std::vector<T>& a, std::vector<T>& tmp, int lo, int hi, Less less) {  // sorts a[lo, hi)
    if (hi - lo < 2) return;
    int mid = (lo + hi) / 2;
    mergeSortRange(a, tmp, lo, mid, less);
    mergeSortRange(a, tmp, mid, hi, less);

    int i = lo, j = mid, k = lo;
    while (i < mid && j < hi) {
        if (less(a[j], a[i])) tmp[k++] = a[j++];   // take from the right only if strictly smaller
        else tmp[k++] = a[i++];
    }
    while (i < mid) tmp[k++] = a[i++];
    while (j < hi) tmp[k++] = a[j++];
    for (k = lo; k < hi; ++k) a[k] = tmp[k];
}

template <typename T, typename Less>
void mergeSort(std::vector<T>& items, Less less) {
    if (items.size() < 2) return;
    std::vector<T> tmp(items.size());
    mergeSortRange(items, tmp, 0, (int)items.size(), less);
}

struct CostLess {
    bool operator()(const Property* a, const Property* b) const { return a->cost < b->cost; }
};
struct NameLess {
    bool operator()(const Property* a, const Property* b) const { return a->name < b->name; }
};

// ---- Searching --------------------------------------------------------------

// Binary search on a list sorted by cost (ascending): how many properties cost at most `limit`?
// O(log n).
inline int countAtMostCost(const std::vector<Property*>& sortedByCost, int limit) {
    int lo = 0, hi = (int)sortedByCost.size();
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        if (sortedByCost[mid]->cost <= limit) lo = mid + 1;
        else hi = mid;
    }
    return lo;
}

// Binary search on a list sorted by name: returns the property or nullptr. O(log n).
inline Property* binarySearchByName(const std::vector<Property*>& sortedByName, const std::string& name) {
    int lo = 0, hi = (int)sortedByName.size() - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        const std::string& m = sortedByName[mid]->name;
        if (m == name) return sortedByName[mid];
        if (m < name) lo = mid + 1;
        else hi = mid - 1;
    }
    return nullptr;
}
