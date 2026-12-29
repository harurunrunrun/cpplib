// competitive-verifier: STANDALONE
#include <cassert>
#include <iostream>
#include "../../src/structure/ordered_set/integer/detail/y_fast_trie_implementation.hpp"
#include "../../src/structure/ordered_set/integer/y_fast_trie.hpp"
int main() {
    YFastTrie<16> tree;
    for (auto x : {1U, 9U, 300U, 65535U}) assert(tree.insert(x));
    assert(tree.successor(9) == 300 && tree.predecessor(300) == 9);
    assert(tree.erase(9) && !tree.contains(9));

    YFastTrie<6> dense;
    for (unsigned x = 0; x < 64; ++x) assert(dense.insert(x));
    for (unsigned x = 1; x < 64; x += 2) assert(dense.erase(x));
    for (unsigned x = 1; x < 63; x += 2) {
        assert(dense.predecessor(x) == x - 1 && dense.successor(x) == x + 1);
        assert(dense.lower_bound(x) == x + 1 && !dense.contains(x));
    }
    assert(!dense.lower_bound(63) && !dense.successor(62));
    for (unsigned x = 0; x < 62; x += 2) {
        assert(dense.erase(x) && dense.minimum() == x + 2);
        assert(!dense.predecessor(x + 2) && dense.lower_bound(x) == x + 2);
    }
    assert(dense.erase(62) && dense.empty());
    std::cout << "OK\n";
}
