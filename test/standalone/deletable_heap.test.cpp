// competitive-verifier: STANDALONE
#include <cassert>
#include <functional>
#include <iostream>
#include "../../src/structure/heap/priority_queue/deletable_heap.hpp"
int main() {
    DeletableHeap<int, std::greater<int>> heap;
    for (int x : {8, 2, 5, 1}) heap.push(x);
    heap.erase(1);
    assert(heap.top() == 2);
    heap.pop();
    assert(heap.top() == 5);
    // Pending deletions become visible only when all higher priorities leave.
    heap.erase(8);
    heap.push(5);
    heap.push(2);
    heap.erase(heap.top());
    assert(heap.size() == 2 && heap.top() == 5);
    heap.pop();
    assert(heap.top() == 5);
    heap.erase(5);
    assert(heap.empty());
    try {
        (void)heap.top();
        assert(false);
    } catch (const std::out_of_range&) {}

    const auto by_tens = [](int a, int b) { return a / 10 < b / 10; };
    DeletableHeap<int, decltype(by_tens)> groups(by_tens);
    groups.push(12);
    groups.push(27);
    groups.erase(19);
    assert(groups.top() == 27);
    groups.erase(20);
    assert(groups.empty());
    std::cout << "OK\n";
}
