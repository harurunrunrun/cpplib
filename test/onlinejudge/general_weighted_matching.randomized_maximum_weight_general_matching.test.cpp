// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/general_weighted_matching

#include <iostream>

#include "../../src/approximate/graph/randomized_maximum_weight_general_matching.hpp"

int main(){
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, m;
    std::cin >> n >> m;
    approximate::graph::RandomizedMaximumWeightGeneralMatching graph(n);
    for(int i = 0; i < m; ++i){
        int u, v;
        long long weight;
        std::cin >> u >> v >> weight;
        graph.add_edge(u, v, weight);
    }
    const auto result = graph.solve(0);
    std::cout << result.cardinality << ' ' << result.weight << '\n';
    for(int u = 0; u < n; ++u){
        if(u < result.mate[u]) std::cout << u << ' ' << result.mate[u] << '\n';
    }
}
