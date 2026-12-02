// competitive-verifier: STANDALONE
#include <cassert>
#include <cstdint>
#include <iostream>
#include <memory>
#include "../../src/structure/heap/priority_queue/radix_heap.hpp"
int main() {
    RadixHeap<std::uint64_t, int> heap;
    for (std::uint64_t x : {0, 9, 2, 2, 100}) heap.push(x, int(x));
    std::uint64_t last = 0;
    while (!heap.empty()) { auto x = heap.pop(); assert(last <= x.first); last = x.first; }

    RadixHeap<std::uint16_t, std::unique_ptr<int>> small;
    small.push(40, std::make_unique<int>(1));
    small.push(40, std::make_unique<int>(2));
    small.push(43, std::make_unique<int>(3));
    assert(small.top().first == 40 && *small.top().second == 2);
    assert(*small.pop().second == 2);
    assert(*small.pop().second == 1);
    assert(*small.pop().second == 3);
    small.push(60, std::make_unique<int>(4));
    small.push(60, std::make_unique<int>(5));
    assert(*small.pop().second == 5 && *small.pop().second == 4);
    assert(small.empty());
    std::cout << "OK\n";
}
