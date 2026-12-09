// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/general_matching

#include <iostream>

#include "../../src/algorithm/matching/general/gabow_matching.hpp"

int main(){
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, m;
    std::cin >> n >> m;
    GabowMatching graph(n);
    for(int i = 0; i < m; ++i){
        int u, v;
        std::cin >> u >> v;
        graph.add_edge(u, v);
    }
    const auto result = graph.solve();
    std::cout << result.cardinality << '\n';
    for(int u = 0; u < n; ++u){
        if(u < result.mate[u]) std::cout << u << ' ' << result.mate[u] << '\n';
    }
}
