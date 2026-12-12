// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/bipartitematching

#include <iostream>

#include "../../src/approximate/graph/randomized_general_matching.hpp"

int main(){
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int l, r, m;
    std::cin >> l >> r >> m;
    approximate::graph::RandomizedGeneralMatching graph(l+r);
    for(int i = 0; i < m; ++i){
        int u, v;
        std::cin >> u >> v;
        graph.add_edge(u, l+v);
    }
    const auto [cardinality, mate] = graph.solve(0);
    std::cout << cardinality << '\n';
    for(int u = 0; u < l; ++u){
        if(mate[u] >= 0) std::cout << u << ' ' << mate[u]-l << '\n';
    }
}
