// competitive-verifier: STANDALONE

#include <cassert>
#include <iostream>
#include <tuple>
#include <vector>
#include "../../src/algorithm/graph/shortest_path/all_pairs/floyd_warshall.hpp"

constexpr long long INF = (1LL << 60);

std::vector<long long> bellman_ford(
    int n,
    const std::vector<std::tuple<int, int, long long>>& edges,
    int s
){
    std::vector<long long> dist(static_cast<std::size_t>(n), INF);
    dist[static_cast<std::size_t>(s)] = 0;
    for(int iter = 0; iter < n - 1; iter++){
        bool updated = false;
        for(auto [u, v, w]: edges){
            if(dist[static_cast<std::size_t>(u)] == INF) continue;
            long long nd = dist[static_cast<std::size_t>(u)] + w;
            if(nd < dist[static_cast<std::size_t>(v)]){
                dist[static_cast<std::size_t>(v)] = nd;
                updated = true;
            }
        }
        if(!updated) break;
    }
    return dist;
}

void self_test(){
    {
        std::vector<std::vector<long long>> dist(4, std::vector<long long>(4, INF));
        dist[0][1] = 3;
        dist[0][2] = 10;
        dist[1][2] = -2;
        dist[2][3] = 4;
        auto res = floyd_warshall(dist, INF);
        assert(res.dist[0][3] == 5);
        assert((res.path(0, 3) == std::vector<int>{0, 1, 2, 3}));
        assert(!res.has_negative_cycle);
    }
    {
        std::vector<std::vector<long long>> dist(4, std::vector<long long>(4, INF));
        dist[0][1] = 2000000000000000000LL;
        dist[1][2] = 2000000000000000000LL;
        auto res = floyd_warshall(dist, INF);
        assert(res.reachable[0][2]);
        assert(res.dist[0][2] == 4000000000000000000LL);
        assert((res.path(0, 2) == std::vector<int>{0, 1, 2}));
        assert(!res.reachable[0][3]);
        assert(res.dist[0][3] == INF);
    }
    for(int n = 1; n <= 11; n++){
        std::vector<std::tuple<int, int, long long>> edges;
        std::vector<std::vector<long long>> dist(static_cast<std::size_t>(n), std::vector<long long>(static_cast<std::size_t>(n), INF));
        for(int u = 0; u < n; u++){
            for(int v = u + 1; v < n; v++){
                long long w = (u * 17 + v * 31) % 13 - 5;
                edges.push_back({u, v, w});
                dist[static_cast<std::size_t>(u)][static_cast<std::size_t>(v)] = w;
            }
        }
        auto res = floyd_warshall(dist, INF);
        for(int s = 0; s < n; s++){
            auto expected = bellman_ford(n, edges, s);
            assert(res.dist[static_cast<std::size_t>(s)] == expected);
        }
    }
    {
        std::vector<std::vector<long long>> dist(2, std::vector<long long>(2, INF));
        dist[0][1] = -1;
        dist[1][0] = -1;
        auto res = floyd_warshall(dist, INF);
        assert(res.has_negative_cycle);
        assert(res.negative[0] && res.negative[1]);
        assert(res.next[0][0] == -1 && res.next[1][1] == -1);
        assert(res.path(0, 1).empty());
    }
    {
        std::vector<std::vector<long long>> dist(5, std::vector<long long>(5, INF));
        dist[0][1] = 1;
        dist[1][1] = -1;
        dist[1][2] = 2;
        dist[0][3] = 3;
        dist[4][2] = 4;
        const auto res = floyd_warshall(dist, INF);
        assert(res.reachable[0][2] && res.next[0][2] == -1);
        assert(res.path(0, 2).empty() && res.path(1, 1).empty());
        assert(!res.reachable[2][0] && res.next[2][0] == -1);
        assert(res.path(2, 0).empty());
        assert((res.path(0, 0) == std::vector<int>{0}));
        assert((res.path(0, 3) == std::vector<int>{0, 3}));
        assert((res.path(4, 2) == std::vector<int>{4, 2}));
    }
    {
        const auto res = floyd_warshall<long long>({
            {INF, 2, 9},
            {4, INF, -1},
            {6, 8, INF},
        }, INF);
        assert(res.dist[0][2] == 1);
        assert(res.reachable == std::vector<std::vector<char>>(3, std::vector<char>(3, 1)));
        assert((res.path(0, 2) == std::vector<int>{0, 1, 2}));
        assert(!res.has_negative_cycle);
    }
}

int main(){
    self_test();
    int n, m;
    if(!(std::cin >> n >> m)) return 0;
    std::vector<std::vector<long long>> dist(static_cast<std::size_t>(n), std::vector<long long>(static_cast<std::size_t>(n), INF));
    for(int i = 0; i < m; i++){
        int u, v;
        long long w;
        std::cin >> u >> v >> w;
        auto& current = dist[static_cast<std::size_t>(u)][static_cast<std::size_t>(v)];
        if(current == INF || w < current) current = w;
    }
    auto res = floyd_warshall(dist, INF);
    for(int i = 0; i < n; i++){
        for(int j = 0; j < n; j++){
            if(j) std::cout << ' ';
            if(!res.reachable[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)]){
                std::cout << "INF";
            }else{
                std::cout << res.dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
            }
        }
        std::cout << '\n';
    }
}
