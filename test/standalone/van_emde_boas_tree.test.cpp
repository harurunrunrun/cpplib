// competitive-verifier: STANDALONE
#include <cassert>
#include <iostream>
#include "../../src/structure/ordered_set/integer/van_emde_boas_tree.hpp"
int main() {
    VanEmdeBoasTree<16> tree;
    for (auto x : {1U, 9U, 300U, 65535U}) assert(tree.insert(x));
    assert(tree.minimum() == 1 && tree.maximum() == 65535);
    assert(tree.successor(9) == 300 && tree.predecessor(300) == 9);
    assert(tree.erase(9) && !tree.contains(9));
    assert(!tree.insert(300) && !tree.erase(301) && tree.size() == 3);
    assert(tree.insert(299) && tree.insert(0));
    for (auto x : {0U, 1U, 299U, 300U, 65535U}) {
        assert(tree.minimum() == x);
        assert(tree.erase(x) && !tree.erase(x));
    }
    assert(tree.empty());

    VanEmdeBoasTree<6> small;
    assert(small.insert(63) && !small.insert(63));
    assert(small.insert(0) && !small.erase(32));
    assert(small.erase(63) && small.maximum() == 0);

    VanEmdeBoasTree<63> sparse;
    constexpr auto limit = std::uint64_t{1} << 63;
    for (auto x : {limit - 1, limit / 2, limit / 2 + 2, limit / 4}) {
        assert(sparse.insert(x));
    }
    assert(!sparse.insert(limit / 2 + 2) && !sparse.erase(limit / 2 + 1));
    assert(sparse.erase(limit / 4) && sparse.minimum() == limit / 2);
    assert(sparse.erase(limit - 1) && sparse.maximum() == limit / 2 + 2);
    assert(sparse.size() == 2 && sparse.successor(limit / 2) == limit / 2 + 2);
    std::cout << "OK\n";
}
