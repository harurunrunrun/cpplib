// competitive-verifier: STANDALONE

#include <algorithm>
#include <cstdint>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>

#include "../../src/approximate/graph/randomized_maximum_weight_general_matching.hpp"

namespace{
using Graph = approximate::graph::RandomizedMaximumWeightGeneralMatching;
struct Edge{ int u, v; long long w; };
using Edges = std::vector<Edge>;

void require(bool ok){
    if(!ok) throw std::logic_error("randomized weighted matching regression");
}

long long check(int n, const Edges& edges, std::uint64_t seed){
    Graph g(n);
    for(auto [u,v,w]: edges) g.add_edge(u,v,w);
    const auto& view = g;
    const auto r = view.solve(seed);
    require(int(r.mate.size()) == n && view.solve(seed).mate == r.mate);
    std::vector<long long> best(n, -1);
    for(auto [u,v,w]: edges){
        if(u != v && r.mate[u] == v){
            int x = std::min(u,v);
            best[x] = std::max(best[x], w);
        }
    }
    int count = 0;
    long long total = 0;
    for(int u = 0; u < n; ++u){
        int v = r.mate[u];
        if(v == -1) continue;
        require(v >= 0 && v < n && u != v && r.mate[v] == u);
        if(u > v) continue;
        require(best[u] >= 0 && best[u] <= std::numeric_limits<long long>::max()-total);
        total += best[u];
        ++count;
    }
    require(count == r.cardinality && total == r.weight);
    return total;
}

long long oracle(int n, const Edges& edges){
    std::vector<long long> dp(1U << n);
    for(unsigned s = 1; s < dp.size(); ++s){
        for(auto [u,v,w]: edges){
            unsigned pair = (1U << u) | (1U << v);
            if(u != v && w > 0 && (s & pair) == pair)
                dp[s] = std::max(dp[s], dp[s ^ pair]+w);
        }
    }
    return dp.back();
}

void small_graphs(){
    std::mt19937_64 rng(596537);
    for(int n = 0; n <= 12; ++n){
        for(int rep = 0; rep < 20; ++rep){
            Edges edges;
            for(int u = 0; u < n; ++u) for(int v = 0; v <= u; ++v){
                if(rng()%2) edges.push_back({u,v,int(rng()%41)-20});
                if(rng()%5 == 0) edges.push_back({v,u,int(rng()%41)-20});
            }
            require(check(n, edges, rng()) == oracle(n, edges));
        }
    }
}

long long greedy(int n, Edges edges){
    std::stable_sort(edges.begin(), edges.end(),
        [](Edge a, Edge b){ return a.w > b.w; });
    std::vector<bool> used(n);
    long long total = 0;
    for(auto [u,v,w]: edges) if(w > 0 && u != v && !used[u] && !used[v]){
        used[u] = used[v] = true;
        total += w;
    }
    return total;
}

void large_graphs(){
    // A sparse component above the full blossom limit. The heavy
    // disjoint edges attain the upper bound of 100 per pair.
    Edges sparse;
    for(int i = 0; i < 2200; ++i){
        sparse.push_back({i,(i+1)%2200,i%2 ? 1 : 100});
        sparse.push_back({i,(i+2)%2200,5});
    }
    require(check(2200, sparse, 91) == 110000);

    constexpr int n = 16384;
    // A greedy choice of 6 blocks two edges of weight 5 in every group.
    Edges edges;
    constexpr int weights[] = {5,6,5,1};
    for(int i = 0; i < n; ++i) edges.push_back({i,(i+1)%n,weights[i%4]});
    // Vertex prices (2,3,3,2) dominate each edge and sum to 10 per group.
    require(greedy(n, edges) == 7LL*(n/4));
    require(check(n, edges, 11) == 10LL*(n/4));
    edges.pop_back();
    require(check(n, edges, 12) == 10LL*(n/4));
    for(auto& e: edges) e.w = 17;
    require(check(n, edges, 13) == 17LL*(n/2));
    // Closing an odd cycle with a heavy edge forces its inclusion.
    Edges odd = edges;
    odd.push_back({n-1,n,17});
    odd.push_back({n,0,100});
    odd.push_back({0,n,9});
    require(check(n+1, odd, 14) == 100+17LL*(n/2-1));

    // Equal weights on a connected nonbipartite graph.
    for(int i = 0; i < n; ++i) edges.push_back({i,(i+2)%n,17});
    require(check(n, edges, 17) == 17LL*(n/2));

    // A connected nonbipartite graph with tied weights and parallel edges.
    std::mt19937_64 rng(751);
    for(int u = 0; u < n; ++u){
        edges.push_back({u,(u+2)%n,int(rng()%100)});
        edges.push_back({(u+1)%n,u,int(rng()%100)-20});
        edges.push_back({u,int(rng()%n),int(rng()%100)});
    }
    const auto baseline = greedy(n, edges);
    for(int seed = 0; seed < 3; ++seed) require(check(n, edges, seed) >= baseline);
}

void dense_component(){
    // The light edge (5,0) is outside both endpoint shortlists, yet it
    // completes the optimum with (1,2) and (3,4). The other vertices
    // are paired by edges of weight 1000.
    constexpr int n = 514;
    Edges edges{{0,1,70},{1,2,130},{2,3,150},{3,4,130},{4,5,70},{5,0,65}};
    for(int i = 6; i < n; i += 2) edges.push_back({i,i+1,1000});
    for(int i = 6; i < n; ++i)
        for(int j = 1; j <= 14; ++j) edges.push_back({i,6+(i-6+j)%(n-6),1});
    for(int i = 6; i < 20; ++i){
        edges.push_back({0,i,67});
        edges.push_back({5,i,67});
    }
    require(check(n, edges, 0) == 254325);
}

template<class Error, class F> void expect_error(F fn){
    try{ fn(); }
    catch(const Error&){ return; }
    throw std::logic_error("expected weighted matching error");
}

void api(){
    expect_error<std::runtime_error>([]{ Graph g(-1); });
    constexpr auto high = std::numeric_limits<long long>::max();
    constexpr auto low = std::numeric_limits<long long>::lowest();
    for(int n: {4, Graph::exact_limit+1}){
        Graph g(n);
        expect_error<std::runtime_error>([&]{ g.add_edge(-1,0,1); });
        expect_error<std::runtime_error>([&]{ g.add_edge(0,n,0); });
        g.add_edge(0,0,high);
        g.add_edge(0,1,low);
        g.add_edge(1,0,0);
        require(g.vertex_count() == n && g.edge_count() == 2);
        require(g.solve().weight == 0);
        // The higher cardinality alternative has strictly smaller weight.
        require(check(n, {{0,1,100},{0,2,60},{1,3,1}}, 0) == 100);
        g.add_edge(0,1,high);
        g.add_edge(1,0,high-1);
        require(g.solve().weight == high);
        g.add_edge(2,3,1);
        expect_error<std::overflow_error>([&]{ g.solve(0); });
    }
}
}  // namespace

int main(){
    api();
    small_graphs();
    dense_component();
    large_graphs();
    return 0;
}
