// competitive-verifier: STANDALONE

#include <algorithm>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../src/algorithm/matching/general/adaptive_general_matching.hpp"

namespace{
using Edge = std::pair<int, int>;

void require(bool condition, const char* message){
    if(!condition) throw std::runtime_error(message);
}

int oracle(int n, const std::vector<Edge>& edges){
    std::vector<unsigned> adj(n);
    for(auto [u, v]: edges){
        if(u == v) continue;
        adj[u] |= 1U << v;
        adj[v] |= 1U << u;
    }
    std::vector<int> dp(1U << n);
    for(unsigned s = 1; s < dp.size(); ++s){
        unsigned t = s & (s - 1);
        dp[s] = dp[t];
        for(unsigned x = t & adj[__builtin_ctz(s)]; x; x &= x - 1){
            dp[s] = std::max(dp[s], 1 + dp[t ^ (x & -x)]);
        }
    }
    return dp.back();
}

void validate(int n, const std::vector<Edge>& edges, const AdaptiveGeneralMatchingResult& r, int expected){
    require(r.mate.size() == static_cast<std::size_t>(n), "wrong mate size");
    require(r.cardinality == expected, "wrong cardinality");
    std::vector<bool> found(n);
    for(auto [u, v]: edges){
        if(u != v && r.mate[u] == v) found[u] = found[v] = true;
    }
    int count = 0;
    for(int u = 0; u < n; ++u){
        int v = r.mate[u];
        if(v == -1) continue;
        require(v >= 0 && v < n && v != u, "invalid endpoint");
        require(r.mate[v] == u && found[u], "invalid matching edge");
        if(u < v) ++count;
    }
    require(count == expected, "inconsistent mate");
}

void check(int n, const std::vector<Edge>& edges, int expected){
    AdaptiveGeneralMatching graph(n);
    for(auto [u, v]: edges) graph.add_edge(u, v);
    std::vector<unsigned char> barrier(n + 1, 2);
    auto result = graph.solve(&barrier);
    validate(n, edges, result, expected);

    // Independently count the odd components of G-S, including singletons.
    require(barrier.size() == static_cast<std::size_t>(n), "wrong barrier size");
    for(auto b: barrier) require(b <= 1, "invalid barrier bit");
    int removed = std::count(barrier.begin(), barrier.end(), 1);
    std::vector<std::vector<int>> adj(n);
    for(auto [u, v]: edges){
        if(u == v || barrier[u] || barrier[v]) continue;
        adj[u].push_back(v);
        adj[v].push_back(u);
    }
    std::vector<int> queue;
    int odd = 0;
    for(int start = 0; start < n; ++start){
        if(barrier[start]) continue;
        queue.assign(1, start);
        barrier[start] = 1;
        for(std::size_t i = 0; i < queue.size(); ++i){
            for(int v: adj[queue[i]]){
                if(barrier[v]) continue;
                barrier[v] = 1;
                queue.push_back(v);
            }
        }
        odd += queue.size() % 2;
    }
    require(odd - removed == n - 2 * result.cardinality, "invalid Tutte-Berge certificate");
}

void test_small(){
    for(int n = 0; n <= 6; ++n){
        std::vector<Edge> possible;
        for(int u = 0; u < n; ++u){
            for(int v = u + 1; v < n; ++v) possible.emplace_back(u, v);
        }
        for(unsigned s = 0; s < (1U << possible.size()); ++s){
            std::vector<Edge> edges;
            for(unsigned x = s; x; x &= x - 1) edges.push_back(possible[__builtin_ctz(x)]);
            check(n, edges, oracle(n, edges));
        }
    }
    std::mt19937 rng(9187);
    for(int trial = 0; trial < 1000; ++trial){
        int n = 1 + rng() % 14;
        unsigned density = rng() % 101;
        std::vector<Edge> edges;
        for(int u = 0; u < n; ++u){
            for(int v = u; v < n; ++v){
                if(rng() % 100 >= density) continue;
                edges.emplace_back(u, v);
                if(rng() % 8 == 0) edges.emplace_back(v, u);
            }
        }
        std::shuffle(edges.begin(), edges.end(), rng);
        check(n, edges, oracle(n, edges));
    }
}

void test_structured(){
    // One extra edge on the larger side invalidates the original vertex cover.
    std::vector<Edge> edges;
    for(int u = 0; u < 113; ++u){
        for(int v = 113; v < 325; ++v) edges.emplace_back(u, v);
    }
    check(326, edges, 113);
    edges.emplace_back(130, 312);
    check(326, edges, 114);

    // A sample can certify the two odd components separately. The bridge
    // invalidates that upper bound, even when it was absent from the sample.
    edges.clear();
    for(int base: {0, 151}){
        for(int u = base; u < base+151; ++u)
            for(int v = u+1; v < base+151; ++v) edges.emplace_back(u, v);
    }
    check(302, edges, 150);
    edges.emplace_back(27, 209);
    check(302, edges, 151);

    // Contracting each triangle exposes another one, one layer at a time.
    edges.clear();
    constexpr int layers = 1024, root = 2 * layers;
    for(int v = 0; v < root; v += 2){
        edges.emplace_back(v, v + 1);
        edges.emplace_back(v, v == 0 ? root : v - 2);
        edges.emplace_back(v + 1, v == 0 ? root : v - 1);
    }
    check(root + 1, edges, layers);
    edges.emplace_back(root - 1, root + 1);
    edges.emplace_back(root + 1, root + 2);
    edges.emplace_back(root + 2, root + 3);
    edges.emplace_back(root + 3, root + 1);
    check(root + 4, edges, layers + 2);
}

void test_large_sparse(){
    // Repeated edges with a common XOR difference do not certify a
    // perfect matching if just one pair is missing.
    {
        constexpr int n = 32768;
        std::vector<Edge> pairs;
        for(int i = 0; i < n-2; i += 2){
            pairs.emplace_back(i, i+1);
            pairs.emplace_back(i+1, i);
            pairs.emplace_back(i, i+1);
        }
        check(n, pairs, n/2-1);
        pairs.emplace_back(n-2, n-1);
        check(n, pairs, n/2);
    }

    // Each hub joins three K5s. Every second block also has a bridge between
    // two K5s. Removing all hubs proves that 7 and 8 edges per block are tight.
    constexpr int blocks = 2049;
    std::vector<Edge> edges;
    for(int u = 0; u < 5; ++u){
        for(int v = u + 1; v < 5; ++v){
            for(int i = 0; i < blocks; ++i){
                for(int j = 0; j < 3; ++j){
                    int base = 16 * i + 5 * j;
                    edges.emplace_back(base + u, base + v);
                }
            }
        }
    }
    for(int i = 0; i < blocks; ++i){
        int base = 16 * i, hub = base + 15;
        for(int j = 0; j < 3; ++j) edges.emplace_back(hub, base + 5 * j);
        if(i % 2) edges.emplace_back(base, base + 5);
        if(i) edges.emplace_back(hub - 16, hub);
    }
    check(16 * blocks, edges, 7 * blocks + blocks / 2);
}

template<class F>
void expect_error(F f){
    try{ f(); }
    catch(const std::runtime_error&){ return; }
    throw std::runtime_error("invalid argument accepted");
}

void test_api(){
    expect_error([]{ AdaptiveGeneralMatching graph(-1); });
    AdaptiveGeneralMatching graph(4);
    expect_error([&]{ graph.add_edge(-1, 0); });
    expect_error([&]{ graph.add_edge(0, 4); });
    expect_error([&]{ graph.add_edge(4, 4); });
    graph.add_edge(0, 0);
    graph.add_edge(0, 1);
    graph.add_edge(1, 0);
    const auto& view = graph;
    require(view.vertex_count() == 4 && view.edge_count() == 2, "wrong graph size");
    validate(4, {{0, 1}}, view.solve(), 1);
    validate(4, {{0, 1}}, view.solve(), 1);
    graph.add_edge(2, 3);
    validate(4, {{0, 1}, {2, 3}}, view.solve(), 2);
}
}  // namespace

int main(){
    test_api();
    test_small();
    test_structured();
    test_large_sparse();
}
