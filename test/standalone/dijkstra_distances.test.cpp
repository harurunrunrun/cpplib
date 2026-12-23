// competitive-verifier: STANDALONE

#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <type_traits>
#include <vector>

#include "../../src/algorithm/graph/shortest_path/source/dijkstra_distances.hpp"

namespace{

struct Edge{
    int from;
    int to;
    long long cost;
};

struct WideEndpoint{
    long long from;
    int to;
    long long cost;
};

static_assert(!std::is_constructible_v<
    DijkstraGraph<long long>, int, const std::vector<WideEndpoint>&
>);

template<class F>
void expect_invalid(F test){
    bool thrown = false;
    try{
        test();
    }catch(const std::runtime_error&){
        thrown = true;
    }
    assert(thrown);
}

void self_test(){
    using Graph = std::vector<std::vector<DijkstraEdge<long long>>>;
    {
        // Cross multiple bucket boundaries and replace an enqueued distance.
        const Graph graph{
            {{1, 63}, {2, 62}}, {{3, 63}}, {{1, 0}, {3, 61}}, {{4, 63}}, {}, {}
        };
        const DijkstraGraph<long long> prepared(graph);
        const auto result = prepared.distances(0, 1);
        assert((result.dist == std::vector<long long>{0, 62, 62, 123, 186, 1}));
        assert(!result.reachable[5] && !prepared.distance(0, 5));
        assert(prepared.distance(0, 4) == 186);
        assert(prepared.distance(2, 2) == 0);
        assert(prepared.count_within(0, -1) == 0);
        assert(prepared.count_within(0, 62) == 3);
        assert(prepared.count_within(1, 63) == 2);
    }
    {
        using Small = std::uint8_t;
        const std::vector<std::vector<DijkstraEdge<Small>>> graph{
            {{1, 255}, {2, 199}}, {{2, 1}}, {{1, 57}}, {}
        };
        const auto result = dijkstra_distances(graph, 0, Small{1});
        assert(result.dist[1] == 255 && result.dist[2] == 199 && !result.reachable[3]);
    }
    {
        const auto high = std::numeric_limits<long long>::max();
        const std::vector<Edge> edges{{0, 1, high}, {1, 2, 1}, {2, 1, 0}};
        const DijkstraGraph<long long> prepared(3, edges);
        assert(prepared.distance(0, 1) == high);
        assert(!prepared.distance(0, 2));
        assert(prepared.count_within(0, high) == 2);
    }
    {
        const std::vector<std::vector<DijkstraEdge<double>>> graph{
            {{1, 0.75}, {2, 0.25}}, {}, {{1, 0.125}}
        };
        const DijkstraGraph<double> prepared(graph);
        assert(prepared.distance(0, 1) == 0.375);
        assert(dijkstra_distances(graph, 0).dist[1] == 0.375);
    }
    expect_invalid([]{ (void)dijkstra_distances<long long>({{}, {{1, -1}}}, 0); });
    expect_invalid([]{ (void)DijkstraGraph<long long>(Graph{{{1, 0}}}); });
    expect_invalid([]{ (void)DijkstraGraph<long long>(-1, std::vector<Edge>{}); });
    expect_invalid([]{ (void)DijkstraGraph<long long>(2, std::vector<Edge>{{2, 1, 0}}, true); });
    expect_invalid([]{ (void)DijkstraGraph<long long>(Graph{}).distances(0); });
    expect_invalid([]{ (void)DijkstraGraph<long long>(Graph(1)).distance(0, -1); });

    std::mt19937 rng(9212026);
    for(int bound: {0, 1, 2, 7, 63, 64, 1000000}){
        for(int trial = 0; trial < 100; ++trial){
            const int n = 2 + static_cast<int>(rng() % 24);
            Graph graph(static_cast<std::size_t>(n));
            std::vector<Edge> edges;
            const int m = static_cast<int>(rng() % (n * 6));
            for(int j = 0; j < m; ++j){
                const int from = static_cast<int>(rng() % n);
                const int to = static_cast<int>(rng() % n);
                const auto cost = static_cast<long long>(rng() % (bound + 1));
                edges.push_back({from, to, cost});
                graph[from].push_back({to, cost});
            }
            const DijkstraGraph<long long> prepared(n, edges);
            const DijkstraGraph<long long> reversed(n, edges, true);
            for(int source: {0, n - 1}){
                const int target = static_cast<int>(rng() % n);
                const auto reference = dijkstra(graph, source, 1LL);
                const auto direct = dijkstra_distances(graph, source, 1LL);
                const auto result = prepared.distances(source, 1LL);
                assert(result.reachable == reference.reachable && result.dist == reference.dist);
                assert(direct.reachable == result.reachable && direct.dist == result.dist);
                const auto distance = prepared.distance(source, target);
                assert(distance == reversed.distance(target, source));
                assert(distance.has_value() == static_cast<bool>(reference.reachable[target]));
                if(distance) assert(*distance == reference.dist[target]);
                int count = 0;
                for(int v = 0; v < n; ++v){
                    if(reference.reachable[v] && reference.dist[v] <= bound) ++count;
                }
                assert(prepared.count_within(source, bound) == count);
            }
        }
    }
}

} // namespace

int main(){
    self_test();
    int n, m, source;
    if(!(std::cin >> n >> m >> source)) return 0;
    std::vector<Edge> edges(static_cast<std::size_t>(m));
    for(auto& edge: edges) std::cin >> edge.from >> edge.to >> edge.cost;
    const DijkstraGraph<long long> graph(n, edges);
    const auto shortest = graph.distances(source, 1LL);
    for(int v = 0; v < n; ++v){
        if(v) std::cout << ' ';
        std::cout << (shortest.reachable[v] ? shortest.dist[v] : -1LL);
    }
    std::cout << '\n';
}
