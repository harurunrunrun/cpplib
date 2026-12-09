// competitive-verifier: STANDALONE

#include <algorithm>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../src/algorithm/matching/general/dense_matching.hpp"
#include "../../src/algorithm/matching/general/gabow_matching.hpp"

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
        int u = __builtin_ctz(s);
        unsigned t = s & (s - 1);
        dp[s] = dp[t];
        for(unsigned x = t & adj[u]; x; x &= x - 1){
            dp[s] = std::max(dp[s], 1 + dp[t ^ (x & -x)]);
        }
    }
    return dp.back();
}

void validate(int n, const std::vector<Edge>& edges, const DenseMatchingResult& r, int expected){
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

void check(int n, const std::vector<Edge>& edges, int expected = -1){
    DenseMatching graph(n);
    GabowMatching ref(n);
    for(auto [u, v]: edges){
        graph.add_edge(u, v);
        if(expected < 0) ref.add_edge(u, v);
    }
    if(expected < 0) expected = ref.solve().cardinality;
    validate(n, edges, graph.solve(), expected);
}

void test_exhaustive(){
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
}

void test_random(){
    std::mt19937 rng(7813);
    for(int trial = 0; trial < 1500; ++trial){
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
    // Exercise word boundaries, nested blossoms, and graphs with a deficit.
    for(int n: {63, 64, 65, 127, 128, 129}){
        for(int trial = 0; trial < 80; ++trial){
            unsigned density = rng() % 101;
            std::vector<Edge> edges;
            for(int u = 0; u < n; ++u){
                for(int v = u + 1; v < n; ++v){
                    if(rng() % 100 < density) edges.emplace_back(u, v);
                }
            }
            check(n, edges);
        }
    }
}

void test_structured(){
    constexpr int k = 65;
    std::vector<Edge> edges;
    for(int u = 0; u < k; ++u){
        for(int v = k; v < 4 * k; ++v) edges.emplace_back(u, v);
    }
    check(4 * k + 1, edges, k);
    edges.clear();
    for(int u = 0; u < 2 * k; ++u){
        for(int v = u + 1; v < 2 * k; ++v) edges.emplace_back(u, v);
    }
    for(int u = 0; u < k; ++u) edges.emplace_back(2 * u, 2 * k + u);
    check(3 * k, edges, 3 * k / 2);
    edges.clear();
    // Many odd components sharing a small set of hubs.
    for(int i = 0; i < 31; ++i){
        int u = 3 * i;
        edges.emplace_back(u, u + 1);
        edges.emplace_back(u + 1, u + 2);
        edges.emplace_back(u + 2, u);
        for(int j = 0; j < 5; ++j) edges.emplace_back(u + (i + j) % 3, 93 + j);
    }
    check(98, edges, 36);
    edges.clear();
    constexpr int layers = 1024, root = 2 * layers;
    for(int i = 0; i < layers; ++i){
        edges.emplace_back(2 * i, 2 * i + 1);
        edges.emplace_back(i == 0 ? root : 2 * i - 1, 2 * i);
        edges.emplace_back(2 * i + 1, root);
    }
    edges.emplace_back(root - 1, root + 1);
    edges.emplace_back(root + 1, root + 2);
    edges.emplace_back(root + 2, root + 3);
    edges.emplace_back(root + 3, root + 1);
    check(root + 4, edges, layers + 2);
}

void test_api(){
    bool rejected = false;
    try{ DenseMatching graph(-1); }
    catch(const std::runtime_error&){ rejected = true; }
    require(rejected, "negative vertex count accepted");
    DenseMatching graph(4);
    rejected = false;
    try{ graph.add_edge(4, 4); }
    catch(const std::runtime_error&){ rejected = true; }
    require(rejected, "out-of-range loop accepted");
    graph.add_edge(0, 0);
    graph.add_edge(0, 1);
    graph.add_edge(1, 0);
    require(graph.vertex_count() == 4, "wrong vertex count");
    validate(4, {{0, 1}}, graph.solve(), 1);
    validate(4, {{0, 1}}, graph.solve(), 1);
    graph.add_edge(2, 3);
    validate(4, {{0, 1}, {2, 3}}, graph.solve(), 2);
}

}  // namespace

int main(){
    test_api();
    test_exhaustive();
    test_random();
    test_structured();
}
