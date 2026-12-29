// competitive-verifier: STANDALONE
#include <cassert>
#include <iostream>
#include <string>
#include "../../src/structure/hash/robin_hood_hash_table.hpp"

struct CountingHash {
    static inline int calls = 0;
    std::size_t operator()(int key) const {
        ++calls;
        return static_cast<std::size_t>(key);
    }
};

static void test_growth_boundary() {
    RobinHoodHashTable<int, std::string, CountingHash> table(8);
    // 末尾をまたぐ衝突を作り、拡張直前の上書きと新規追加を区別する。
    for (int key : {7, 15, 23, 0, 1, 2}) table.insert_or_assign(key, std::to_string(key));
    CountingHash::calls = 0;
    const bool added = table.insert_or_assign(23, "updated");
    assert(!added && table.size() == 6);
    assert(CountingHash::calls == 1);
    table.insert_or_assign(31, table.at(23));
    assert(table.size() == 7 && table.at(31) == "updated");
    table.erase(7);
    for (int key : {15, 0, 1, 2}) assert(table.at(key) == std::to_string(key));
    assert(table.at(23) == "updated");
}

int main() {
    test_growth_boundary();
    RobinHoodHashTable<int, int> table;
    for (int x = 0; x < 1000; ++x) assert(table.insert_or_assign(x, x * x));
    for (int x = 0; x < 1000; x += 3) assert(table.erase(x));
    assert(table.at(10) == 100 && !table.contains(12));
    std::cout << "OK\n";
}
