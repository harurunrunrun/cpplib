// competitive-verifier: STANDALONE
#include <cassert>
#include <iostream>
#include <utility>
#include "../../src/structure/heap/meldable/binomial_heap.hpp"
int main() {
    BinomialHeap<int> heap;
    for (int x : {4, 8, 1, 6, 3}) heap.push(x);
    for (int x : {1, 3, 4, 6, 8}) { assert(heap.top() == x); heap.pop(); }
    BinomialHeap<int> other;
    for (int i = 0; i < 31; ++i) heap.push(2 * i);
    for (int i = 0; i < 15; ++i) other.push(2 * i + 1);
    heap.meld(std::move(other));
    assert(heap.size() == 46 && other.empty());
    for (int i = 15; i < 31; ++i) other.push(2 * i + 1);
    heap.meld(std::move(other));
    for (int i = 0; i < 62; ++i) {
        assert(heap.top() == i);
        heap.pop();
    }
    assert(heap.empty());
    heap.push(5);
    BinomialHeap<int> moved(std::move(heap));
    heap.push(2);
    assert(heap.top() == 2 && moved.top() == 5);
    other = std::move(moved);
    moved.push(7);
    assert(other.top() == 5 && moved.top() == 7);
    std::cout << "OK\n";
}
