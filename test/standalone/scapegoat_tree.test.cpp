// competitive-verifier: STANDALONE
#include <cassert>
#include <iostream>
#include <random>
#include <set>
#include "../../src/structure/bbst/set/scapegoat_tree.hpp"
int main() {
    ScapegoatTree<int> tree;
    for (int x = 0; x < 1000; ++x) assert(tree.insert(x));
    for (int x = 0; x < 1000; x += 2) assert(tree.erase(x));
    assert(tree.size() == 500 && tree.lower_bound(500) == 501);
    // Rebuild in both directions and remove every key, including internal nodes.
    ScapegoatTree<int, std::greater<int>> descending;
    std::set<int, std::greater<int>> expected;
    for (int x = 0; x < 2048; ++x) {
        const int key = x % 2 == 0 ? x : -x;
        assert(descending.insert(key));
        expected.insert(key);
    }
    std::mt19937 random(20261231);
    for (int i = 0; i < 20000; ++i) {
        const int key = static_cast<int>(random() % 4097) - 2048;
        if (random() % 2 == 0) {
            assert(descending.insert(key) == expected.insert(key).second);
        } else {
            assert(descending.erase(key) == (expected.erase(key) != 0));
        }
        assert(descending.size() == expected.size());
        assert(descending.contains(key) == expected.contains(key));
        const auto it = expected.lower_bound(key);
        const auto found = descending.lower_bound(key);
        assert(found.has_value() == (it != expected.end()));
        if (found) assert(*found == *it);
    }
    for (int key : expected) assert(descending.erase(key));
    assert(descending.empty());
    std::cout << "OK\n";
}
