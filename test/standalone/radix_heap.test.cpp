// competitive-verifier: STANDALONE
#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include "../../src/structure/heap/priority_queue/radix_heap.hpp"

static void test_bucket_transitions() {
    RadixHeap<std::uint64_t, int> heap;
    constexpr auto max_key = std::numeric_limits<std::uint64_t>::max();
    heap.push(max_key, 7);
    heap.push(8, 1);
    assert(heap.pop().first == 8);
    assert(heap.last_popped_key() == 8 && !heap.has_current_key());
    bool rejected = false;
    try { heap.push(7, 0); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);

    heap.push(8, 2);
    heap.push(9, 3);
    heap.push(9, 4);
    assert(heap.pop().second == 2);
    assert(heap.top().first == 9 && heap.has_current_key());
    assert(heap.pop().second == 4);
    assert(heap.pop().second == 3);
    assert(!heap.has_current_key());
    assert(heap.pop().first == max_key);
    assert(heap.empty() && heap.last_popped_key() == max_key);
    heap.push(max_key, 8);
    assert(heap.pop().second == 8);
}

int main() {
    test_bucket_transitions();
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
