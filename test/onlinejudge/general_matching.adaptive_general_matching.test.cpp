// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/general_matching

#include <iostream>

#include "../../src/algorithm/matching/general/adaptive_general_matching.hpp"

int main(){
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, m;
    std::cin >> n >> m;
    AdaptiveGeneralMatching graph(n);
    graph.reserve_edges(m);
    for(int i = 0; i < m; ++i){
        int u, v;
        std::cin >> u >> v;
        graph.add_edge(u, v);
    }
    const auto [cardinality, mate] = graph.solve();
    std::cout << cardinality << '\n';
    for(int u = 0; u < n; ++u){
        if(u < mate[u]) std::cout << u << ' ' << mate[u] << '\n';
    }
}
