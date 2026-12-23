// competitive-verifier: STANDALONE

#include <cassert>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

#include "../../src/algorithm/graph/shortest_path/specialized/undirected_shortest_path_distance.hpp"

void self_test(){
    const std::vector<UndirectedShortestPathEdge<int>> edges{
        {0, 1, 5}, {1, 2, 6}, {0, 2, 20}
    };
    assert(undirected_shortest_path_distance(4, edges, 0, 2) == 11);
    assert(!undirected_shortest_path_distance(4, edges, 0, 3));

    // The first meeting at vertex 1 gives 12. The shortest path costs 10.
    assert(undirected_shortest_path_distance<int>(4, {
        {0, 1, 3}, {1, 3, 9}, {0, 2, 6}, {2, 3, 4}, {0, 3, 50}
    }, 0, 3) == 10);
    assert(undirected_shortest_path_distance<int>(4, {
        {0, 0, 0}, {0, 1, 4}, {0, 1, 0}, {1, 2, 0}, {2, 3, 0}
    }, 0, 3) == 0);
    assert(!undirected_shortest_path_distance<int>(4, {
        {0, 1, 0}, {2, 3, 0}
    }, 0, 3));
    assert(undirected_shortest_path_distance<int>(1, {}, 0, 0) == 0);

    constexpr long long high = std::numeric_limits<long long>::max();
    assert(undirected_shortest_path_distance<long long>(4, {
        {0, 1, high - 1}, {1, 3, 4}, {0, 2, 7}, {2, 3, high - 7}
    }, 0, 3) == high);
    assert(undirected_shortest_path_distance<unsigned char>(3, {
        {0, 1, 144}, {1, 2, 200}, {0, 2, 250}
    }, 0, 2) == 250);
    assert(!undirected_shortest_path_distance<long long>(3, {
        {0, 1, high}, {1, 2, 1}
    }, 0, 2));
    // Rounding in (large + 1) + 1 differs from large + (1 + 1).
    constexpr double large = 1e16;
    assert(undirected_shortest_path_distance<double>(4, {
        {0, 1, large}, {1, 2, 1.0}, {2, 3, 1.0}
    }, 0, 3) == (large + 1.0) + 1.0);

    bool thrown = false;
    try{
        (void)undirected_shortest_path_distance<int>(
            2, {{0, 1, -1}}, 0, 1
        );
    }catch(const std::runtime_error&){
        thrown = true;
    }
    assert(thrown);
    thrown = false;
    try{
        (void)undirected_shortest_path_distance<int>(2, {{0, 2, 0}}, 1, 1);
    }catch(const std::runtime_error&){
        thrown = true;
    }
    assert(thrown);
}

int main(){
    self_test();

    int vertex_count, edge_count, source, target;
    if(!(std::cin >> vertex_count >> edge_count >> source >> target)) return 0;
    std::vector<UndirectedShortestPathEdge<long long>> edges;
    edges.reserve(static_cast<std::size_t>(edge_count));
    while(edge_count-- > 0){
        int left, right;
        long long cost;
        std::cin >> left >> right >> cost;
        edges.push_back({left, right, cost});
    }
    const auto answer = undirected_shortest_path_distance(
        vertex_count, edges, source, target
    );
    if(answer) std::cout << *answer << '\n';
    else std::cout << "unreachable\n";
}
