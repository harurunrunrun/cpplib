// competitive-verifier: STANDALONE

#include <algorithm>
#include <cassert>
#include <iostream>
#include <limits>
#include <random>
#include <utility>
#include <vector>
#include "../../src/algorithm/graph/shortest_path/source/bellman_ford.hpp"
#include "../../src/algorithm/graph/shortest_path/source/negative_sssp.hpp"

void check_negative_sssp(
    int n,
    const std::vector<BellmanFordEdge<long long>>& edges,
    int source,
    const BellmanFordResult<long long>& expected
){
    std::vector<std::vector<std::pair<int, long long>>> graph(static_cast<std::size_t>(n));
    for(const auto& e: edges) graph[e.from].emplace_back(e.to, e.cost);
    const NegativeSSSP result(graph, source);
    assert(result.has_negative_cycle == expected.has_negative_cycle);
    if(result.has_negative_cycle){
        assert(result.dist.empty() && result.path_to(source).empty());
        return;
    }
    const auto& dist = result.dist;
    assert(dist.size() == expected.dist.size());
    for(int v = 0; v < n; ++v){
        const auto path = result.path_to(v);
        if(!expected.reachable[v]){
            assert(dist[v] == NegativeSSSP::INF && path.empty());
            continue;
        }
        assert(dist[v] == expected.dist[v]);
        assert(!path.empty() && path.size() <= dist.size());
        assert(path.front() == source && path.back() == v);
        for(std::size_t i = 1; i < path.size(); ++i){
            const int u = path[i - 1], to = path[i];
            assert(std::any_of(graph[u].begin(), graph[u].end(), [&](const auto& e){
                return e.first == to && dist[u] + e.second == dist[to];
            }));
        }
    }
}

struct BruteDistance{
    bool reachable;
    long long value;
};

BruteDistance brute_force_dist(
    int n,
    const std::vector<BellmanFordEdge<long long>>& edges,
    int s,
    int t
){
    std::vector<long long> dist(static_cast<std::size_t>(n));
    std::vector<char> reachable(static_cast<std::size_t>(n), 0);
    dist[static_cast<std::size_t>(s)] = 0;
    reachable[static_cast<std::size_t>(s)] = 1;
    for(int iter = 0; iter < n - 1; iter++){
        auto next_dist = dist;
        auto next_reachable = reachable;
        for(auto e: edges){
            if(!reachable[static_cast<std::size_t>(e.from)]) continue;
            long long candidate = dist[static_cast<std::size_t>(e.from)] + e.cost;
            if(!next_reachable[static_cast<std::size_t>(e.to)] ||
               candidate < next_dist[static_cast<std::size_t>(e.to)]){
                next_dist[static_cast<std::size_t>(e.to)] = candidate;
                next_reachable[static_cast<std::size_t>(e.to)] = 1;
            }
        }
        dist.swap(next_dist);
        reachable.swap(next_reachable);
    }
    return {static_cast<bool>(reachable[static_cast<std::size_t>(t)]),
            dist[static_cast<std::size_t>(t)]};
}

int main(){
    {
        // Use the largest allowed weight for six vertices and five edges.
        constexpr auto high = std::numeric_limits<long long>::max();
        constexpr auto w = high / 6;
        static_assert(NegativeSSSP::INF == high);
        NegativeSSSP::Solver graph(6, 42);
        graph.add(0, 1, -w);
        graph.add(1, 2, -w);
        graph.add(0, 3, w);
        graph.add(3, 4, w);
        graph.add(5, 5, -1);
        const std::vector<long long> dist = graph.run(0);
        assert(dist.size() == 6 && dist[5] == NegativeSSSP::INF);
        assert(dist[2] == -2*w && dist[4] == 2*w);
        assert((graph.path_to(2) == std::vector<int>{0, 1, 2}));
        assert(graph.path_to(5).empty());
    }
    {
        // Even with zero relaxation passes, the source itself can be affected.
        const auto result = bellman_ford<int>(1, {{0, 0, -1}}, 0);
        assert(result.has_negative_cycle && result.negative[0]);
    }
    {
        // Two reachable cycles merge downstream. The costly exits cannot
        // relax vertices 3 and 4 directly, so propagation must follow the edges.
        const std::vector<BellmanFordEdge<int>> edges = {
            {5, 6, 0}, {6, 5, 0}, {3, 5, 0}, {4, 5, 0},
            {1, 3, 100}, {2, 4, 100}, {1, 1, -1}, {2, 2, -1},
            {0, 1, 0}, {0, 2, 0}, {0, 3, 0}, {0, 4, 0},
            {0, 7, 42}, {7, 3, 0}, {8, 8, -1}, {8, 9, 0},
        };
        const auto result = bellman_ford(10, edges, 0);
        assert(result.has_negative_cycle);
        assert((result.negative == std::vector<char>{0, 1, 1, 1, 1, 1, 1, 0, 0, 0}));
        assert(result.dist[7] == 42 && result.parent[7] == 0);
        assert(!result.reachable[8] && !result.reachable[9]);
    }

    {
        // Ordering edges by tail parity forces the SCC pass.
        // The first part is a DAG, then a non-negative SCC with two entries,
        // a signed SCC without a negative cycle, and a separate negative SCC.
        std::vector<BellmanFordEdge<int>> edges;
        for(int parity = 0; parity < 2; ++parity){
            for(int v = parity; v < 100; v += 2) edges.push_back({v, v + 1, 1});
        }
        edges.insert(edges.end(), {
            {100, 101, 10}, {100, 102, -5}, {102, 101, 2}, {101, 102, 1},
            {101, 103, 3}, {103, 104, -7}, {104, 103, 8},
            {104, 105, 0}, {105, 106, -2}, {106, 105, 1}, {106, 107, 100},
            {108, 108, -1}, {108, 101, 0},
        });
        const auto result = bellman_ford(109, edges, 0, 1);
        assert(result.dist[101] == 97 && result.parent[101] == 102);
        assert(result.dist[104] == 93 && !result.negative[104]);
        assert(result.has_negative_cycle && result.negative[105]);
        assert(result.negative[106] && result.negative[107] && result.reachable[107]);
        assert(!result.negative[108] && !result.reachable[108]);
    }
    {
        // Long DAG with an unfavourable edge order.
        constexpr int n = 50000;
        std::vector<BellmanFordEdge<int>> edges;
        for(int parity = 0; parity < 2; ++parity){
            for(int v = parity; v + 1 < n; v += 2) edges.push_back({v, v + 1, -1});
        }
        const auto result = bellman_ford(n, edges, 0);
        assert(!result.has_negative_cycle && result.dist.back() == 1 - n);
    }

    {
        // Long shortest path on a bidirectional grid. The potential hides the cheap edges.
        constexpr int k = 12, n = k*k;
        std::vector<int> order, rank(n);
        for(int l = 0, r = k - 1; l < r; ++l, --r){
            for(int j = l; j < r; ++j) order.push_back(l*k + j);
            for(int i = l; i < r; ++i) order.push_back(i*k + r);
            for(int j = r; j > l; --j) order.push_back(r*k + j);
            for(int i = r; i > l; --i) order.push_back(i*k + l);
        }
        for(int i = 0; i < n; ++i) rank[order[i]] = i;
        for(long long step: {1000LL, 3000000000LL}){
            auto potential = [&](int v){ return step*(v % 2); };
            std::vector<BellmanFordEdge<long long>> edges;
            auto add = [&](int u, int v){
                long long cost = rank[v] == rank[u] + 1 ? 1 : n;
                edges.push_back({u, v, cost + potential(v) - potential(u)});
            };
            for(int v = 0; v < n; ++v){
                if(v >= k){
                    add(v - k, v);
                    add(v, v - k);
                }
                if(v % k){
                    add(v - 1, v);
                    add(v, v - 1);
                }
            }
            const auto expected = bellman_ford(n, edges, 0);
            check_negative_sssp(n, edges, 0, expected);
            NegativeSSSP::Solver solver(n, 42);
            for(auto e: edges) solver.add(e.from, e.to, e.cost);
            const auto dist = solver.run_integer(0);
            assert(dist == expected.dist);
            assert(solver.path_to(order.back()) == order);

            // A cheap shortcut invalidates the original order.
            edges.push_back({0, order.back(), potential(order.back())});
            edges.push_back({order.back(), order[2], potential(order[2]) - potential(order.back())});
            check_negative_sssp(n, edges, 0, bellman_ford(n, edges, 0));
            edges.push_back({order.back(), 0, -potential(order.back()) - 1});
            check_negative_sssp(n, edges, 0, bellman_ford(n, edges, 0));
        }
    }
    {
        // All rows have six edges. A finite distance can exceed INT_MAX.
        constexpr int n = 80;
        std::vector<BellmanFordEdge<long long>> edges;
        for(int u = 0; u < n; ++u){
            for(int j = 1; j <= 6; ++j){
                long long cost = j == 1 ? (u % 2 ? -1 : 200000000LL) : 2000000000LL;
                edges.push_back({u, (u + j) % n, cost});
            }
        }
        const auto expected = bellman_ford(n, edges, 0);
        assert(expected.dist.back() > std::numeric_limits<int>::max());
        check_negative_sssp(n, edges, 0, expected);
    }
    {
        // The positive edges between successive pairs belong to the shortest path.
        constexpr int n = 65;
        std::vector<BellmanFordEdge<long long>> edges;
        for(int v = 1; v < n; v++){
            edges.push_back({0, v, 0});
            edges.push_back({v, 0, n});
        }
        for(int v = 2; v < n; v += 2){
            edges.push_back({v - 1, v, -2});
            if(v + 2 < n){
                edges.push_back({v, v + 1, 1});
                edges.push_back({v, v + 2, 0});
            }
        }
        edges.push_back({n - 1, 1, 64});
        edges.push_back({n - 1, 0, 33});
        const auto expected = bellman_ford(n, edges, 0);
        assert(!expected.has_negative_cycle && expected.dist.back() == -33);
        check_negative_sssp(n, edges, 0, expected);
        edges.back().cost--;
        const auto negative = bellman_ford(n, edges, 0);
        assert(negative.has_negative_cycle);
        check_negative_sssp(n, edges, 0, negative);

        // Keep a nonnegative cycle after pruning.
        edges.pop_back();
        edges.back().cost--;
        check_negative_sssp(n, edges, 0, expected);
    }
    int test_count;
    if(std::cin >> test_count){
        constexpr long long INF = 1LL << 60;
        while(test_count--){
            int n, m, source;
            std::cin >> n >> m >> source;
            std::vector<BellmanFordEdge<long long>> edges(static_cast<std::size_t>(m));
            for(auto& edge: edges){
                std::cin >> edge.from >> edge.to >> edge.cost;
            }
            const auto result = bellman_ford<long long>(n, edges, source, INF);
            check_negative_sssp(n, edges, source, result);
            for(int v = 0; v < n; v++){
                if(v != 0) std::cout << ' ';
                if(result.negative[static_cast<std::size_t>(v)]){
                    std::cout << "NEG";
                }else if(!result.reachable[static_cast<std::size_t>(v)]){
                    std::cout << "INF";
                }else{
                    std::cout << result.dist[static_cast<std::size_t>(v)];
                }
            }
            std::cout << '\n';
        }
        return 0;
    }

    constexpr long long INF = 1LL << 60;
    {
        std::vector<BellmanFordEdge<long long>> edges = {
            {0, 1, 2},
            {1, 2, -5},
            {0, 2, 10},
        };
        auto res = bellman_ford<long long>(3, edges, 0);
        assert(res.reachable[2]);
        assert(res.dist[2] == -3);
        assert(!res.has_negative_cycle);
        assert(!res.negative[2]);
    }
    {
        std::vector<BellmanFordEdge<long long>> edges = {
            {0, 1, 1},
            {1, 2, -3},
            {2, 1, 1},
            {2, 3, 1},
        };
        auto res = bellman_ford<long long>(4, edges, 0);
        check_negative_sssp(4, edges, 0, res);
        assert(res.has_negative_cycle);
        assert(res.negative[1]);
        assert(res.negative[2]);
        assert(res.negative[3]);
    }
    {
        std::vector<BellmanFordEdge<long long>> edges = {
            {0, 1, INF},
            {1, 2, 2000000000000000000LL},
            {3, 3, -1},
        };
        auto res = bellman_ford<long long>(4, edges, 0, INF);
        assert(res.reachable[1] && res.dist[1] == INF);
        assert(res.reachable[2] && res.dist[2] == INF + 2000000000000000000LL);
        assert(!res.reachable[3] && res.dist[3] == INF);
        assert(!res.has_negative_cycle);
    }

    std::mt19937 rng(20260726);
    for(int n = 1; n <= 8; n++){
        for(int step = 0; step < 200; step++){
            std::vector<BellmanFordEdge<long long>> edges;
            for(int u = 0; u < n; u++){
                for(int v = 0; v < n; v++){
                    if(rng() % 3 == 0){
                        edges.push_back({u, v, static_cast<int>(rng() % 11)});
                    }
                }
            }
            int s = static_cast<int>(rng() % n);
            auto res = bellman_ford<long long>(n, edges, s, INF);
            check_negative_sssp(n, edges, s, res);
            assert(!res.has_negative_cycle);
            for(int v = 0; v < n; v++){
                auto expected = brute_force_dist(n, edges, s, v);
                assert(static_cast<bool>(res.reachable[static_cast<std::size_t>(v)]) == expected.reachable);
                if(expected.reachable){
                    assert(res.dist[static_cast<std::size_t>(v)] == expected.value);
                }
            }
        }
    }
}
