// competitive-verifier: STANDALONE

#include <algorithm>
#include <cassert>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>
#include "../../src/algorithm/graph/shortest_path/enumeration/shortest_path_edge_usage.hpp"

std::vector<char> brute_used_positive_cost(
    int n,
    const std::vector<ShortestPathEdgeUsageEdge<long long>>& edges,
    int s,
    int t
){
    long long best = (1LL << 60);
    std::vector<char> used_edge(edges.size(), 0), seen(static_cast<std::size_t>(n), 0);
    std::vector<int> path_edges;
    auto dfs = [&](auto&& self, int v, long long cost) -> void {
        if(cost > best) return;
        if(v == t){
            if(cost < best){
                best = cost;
                std::fill(used_edge.begin(), used_edge.end(), char{0});
            }
            if(cost == best){
                for(int id: path_edges) used_edge[static_cast<std::size_t>(id)] = 1;
            }
            return;
        }
        seen[static_cast<std::size_t>(v)] = 1;
        for(std::size_t i = 0; i < edges.size(); i++){
            const auto& e = edges[i];
            if(e.from != v || seen[static_cast<std::size_t>(e.to)]) continue;
            path_edges.push_back(static_cast<int>(i));
            self(self, e.to, cost + e.cost);
            path_edges.pop_back();
        }
        seen[static_cast<std::size_t>(v)] = 0;
    };
    dfs(dfs, s, 0);
    return used_edge;
}

void self_test(){
    {
        // An overflowing detour must not look like a tight edge.
        const std::vector<ShortestPathEdgeUsageEdge<unsigned int>> edges{
            {0, 1, std::numeric_limits<unsigned int>::max()}, {0, 2, 0}, {1, 2, 1}
        };
        const auto result = shortest_path_edge_usage(3, edges, 0, 2);
        assert((result.used == std::vector<char>{0, 1, 0}));
    }
    {
        // Only the two cheaper parallel edges lie on shortest walks.
        // The branch through 3 has no tight continuation to 2.
        const std::vector<ShortestPathEdgeUsageEdge<int>> edges = {
            {0, 1, 2}, {0, 1, 2}, {0, 1, 3}, {1, 2, 0}, {2, 1, 0},
            {2, 2, 0}, {0, 3, 1}, {3, 3, 0}, {4, 2, 2},
        };
        const auto res = shortest_path_edge_usage(5, edges, 0, 2, 1);
        assert((res.used == std::vector<char>{1, 1, 0, 1, 1, 1, 0, 0, 0}));
        assert((res.unused == std::vector<char>{0, 0, 1, 0, 0, 0, 1, 1, 1}));
        const auto loop = shortest_path_edge_usage(5, edges, 2, 2);
        assert((loop.used == std::vector<char>{0, 0, 0, 1, 1, 1, 0, 0, 0}));
    }
    {
        std::vector<ShortestPathEdgeUsageEdge<long long>> edges = {
            {0, 1, 1},
            {1, 3, 2},
            {0, 2, 1},
            {2, 3, 2},
            {0, 3, 4},
        };
        auto res = shortest_path_edge_usage<long long>(4, edges, 0, 3);
        assert(res.shortest == 3);
        assert((res.used == std::vector<char>{1, 1, 1, 1, 0}));
        assert(res.unused[4]);
    }
    {
        constexpr long long INF = 1LL << 60;
        std::vector<ShortestPathEdgeUsageEdge<long long>> edges = {
            {0, 1, INF},
            {1, 2, 2000000000000000000LL},
            {0, 2, 4000000000000000000LL},
        };
        auto res = shortest_path_edge_usage<long long>(3, edges, 0, 2, INF);
        assert(res.reachable);
        assert(res.shortest == INF + 2000000000000000000LL);
        assert((res.used == std::vector<char>{1, 1, 0}));
    }
    {
        std::vector<ShortestPathEdgeUsageEdge<long long>> edges = {
            {0, 1, 0},
            {1, 0, 0},
            {0, 2, 1},
        };
        auto res = shortest_path_edge_usage<long long>(3, edges, 0, 2);
        assert(res.reachable);
        assert(res.shortest == 1);
        assert((res.used == std::vector<char>{1, 1, 1}));
        assert((res.unused == std::vector<char>{0, 0, 0}));
    }
    {
        constexpr long long INF = 1LL << 60;
        auto res = shortest_path_edge_usage<long long>(2, {}, 0, 1, INF);
        assert(!res.reachable);
        assert(res.shortest == INF);
    }
    {
        std::vector<ShortestPathEdgeUsageEdge<long long>> edges = {{1, 1, -1}};
        bool thrown = false;
        try{
            (void)shortest_path_edge_usage<long long>(2, edges, 0, 0);
        }catch(const std::runtime_error&){
            thrown = true;
        }
        assert(thrown);
    }

    std::mt19937 rng(20260802);
    for(int n = 1; n <= 8; n++){
        for(int step = 0; step < 200; step++){
            std::vector<ShortestPathEdgeUsageEdge<long long>> edges;
            for(int u = 0; u < n; u++){
                for(int v = 0; v < n; v++){
                    if(u != v && rng() % 5 == 0){
                        edges.push_back({u, v, 1 + static_cast<int>(rng() % 8)});
                    }
                }
            }
            int s = static_cast<int>(rng() % n);
            int t = static_cast<int>(rng() % n);
            auto res = shortest_path_edge_usage<long long>(n, edges, s, t, 1LL << 60);
            assert(res.used == brute_used_positive_cost(n, edges, s, t));
        }
    }
}

int main(){
    int n, m, s, t;
    if(!(std::cin >> n >> m >> s >> t)){
        self_test();
        return 0;
    }
    std::vector<ShortestPathEdgeUsageEdge<long long>> edges;
    edges.reserve(static_cast<std::size_t>(m));
    for(int i = 0; i < m; i++){
        int u, v;
        long long w;
        std::cin >> u >> v >> w;
        edges.push_back({u, v, w});
    }
    auto res = shortest_path_edge_usage<long long>(n, edges, s, t, 1LL << 60);
    for(int i = 0; i < m; i++){
        if(i) std::cout << ' ';
        std::cout << static_cast<int>(res.used[static_cast<std::size_t>(i)]);
    }
    std::cout << '\n';
}
