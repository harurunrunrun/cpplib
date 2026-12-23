// competitive-verifier: STANDALONE

#include <algorithm>
#include <cstdint>
#include <numeric>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../src/approximate/graph/randomized_general_matching.hpp"

namespace{
using approximate::graph::RandomizedGeneralMatching;
using approximate::graph::RandomizedGeneralMatchingResult;
using Edges = std::vector<std::pair<int, int>>;

void require(bool ok){
    if(!ok) throw std::logic_error("randomized matching regression");
}

void validate(int n, const Edges& edges, const RandomizedGeneralMatchingResult& result,
              int expected){
    const auto& mate = result.mate;
    require(int(mate.size()) == n && result.cardinality == expected);
    std::vector<bool> seen(n);
    for(auto [u, v]: edges){
        if(u != v && mate[u] == v) seen[u] = seen[v] = true;
    }
    int count = 0;
    for(int u = 0; u < n; ++u){
        int v = mate[u];
        if(v == -1) continue;
        require(v >= 0 && v < n && u != v && mate[v] == u && seen[u]);
        count += u < v;
    }
    require(count == expected);
}

void check(int n, const Edges& edges, int expected, std::uint64_t seed){
    RandomizedGeneralMatching g(n);
    for(auto [u, v]: edges) g.add_edge(u, v);
    const auto& view = g;
    auto r = view.solve(seed);
    validate(n, edges, r, expected);
    require(view.solve(seed).mate == r.mate);
}

int oracle(int n, const Edges& e){
    std::vector<unsigned> adj(n);
    for(auto [x, y]: e) if(x != y){
        adj[x] |= 1U << y;
        adj[y] |= 1U << x;
    }
    std::vector<int> dp(1U << n);
    for(unsigned s = 1; s < dp.size(); ++s){
        unsigned t = s & (s-1);
        dp[s] = dp[t];
        for(unsigned u = t & adj[__builtin_ctz(s)]; u; u &= u-1)
            dp[s] = std::max(dp[s], 1 + dp[t ^ (u & -u)]);
    }
    return dp.back();
}

void boundary(){
    constexpr int limit = RandomizedGeneralMatching::exact_limit;
    std::mt19937_64 rng(713123);
    for(int k = 0; k < 180; ++k){
        int n = 1 + int(rng()%14);
        Edges e;
        for(int x = 0; x < n; ++x) for(int y = 0; y <= x; ++y){
            if(rng()%5 < 2) e.emplace_back(x,y);
            if(rng()%9 == 0) e.emplace_back(y,x);
        }
        int opt = oracle(n,e);
        check(n, e, opt, rng());
        // The same small core must also work above the randomized boundary.
        check(limit+1, e, opt, rng());
    }
    for(int n: {limit-1, limit, limit+1, limit+2}){
        Edges e;
        for(int i = 1; i < n; ++i) e.emplace_back(i-1,i);
        check(n, e, n/2, rng());
    }
}

void chains_and_blossoms(){
    // Parallel odd-length chains, an existing shortcut and a chain
    // returning to the same endpoint. Only one chain can use both ends.
    Edges e{{0,1}, {0,2}, {2,3}, {3,1}, {0,4}, {4,5}, {5,1},
            {0,6}, {6,7}, {7,0}, {5,4}, {3,3}};
    for(int seed = 0; seed < 40; ++seed) check(4111, e, 4, seed);

    constexpr int side = 4001;
    e.clear();
    for(int start: {0, side}){
        for(int v = 2; v < side; v += 2){
            e.emplace_back(start+v-1, start+v);
            e.emplace_back(start+v-1, start+(v == 2 ? 0 : v-3));
            e.emplace_back(start+v, start+v-2);
        }
    }
    check(2*side, e, side-1, 4747);
    e.emplace_back(side-1, 2*side-1);
    for(int seed = 0; seed < 12; ++seed) check(2*side, e, side, seed);
}

void large_sparse(){
    // In the byte-degree path a deleted vertex can reach -127. An
    // extra occurrence switches back to the full initialization.
    for(int copies: {127, 128}) check(65536, Edges(copies, {0,1}), 1, 79);

    // A cycle with extra chords includes a known perfect matching. Keep
    // a parallel edge and cross the sparse initialization threshold.
    for(int n: {65534, 65536}){
        Edges edges;
        std::mt19937 rng(5717);
        for(int v = 0; v < n; ++v){
            edges.emplace_back(v, (v+1)%n);
            edges.emplace_back(v, int(rng()%n));
        }
        edges.emplace_back(0,1);
        std::shuffle(edges.begin(), edges.end(), rng);
        check(n, edges, n/2, 39164);
    }
}

void augmented_cycles(){
    // Backward chords create long alternating paths. The diagonal is a
    // perfect matching of the cycle, even after relabeling all vertices.
    constexpr int side = 16384, t = 2*side;
    std::mt19937_64 rng(659948);
    for(int width: {0, 250, 1000}){
        Edges e;
        for(int i = 0; i < side; ++i){
            e.emplace_back(i, side+i);
            e.emplace_back(i, side+(i+1)%side);
            int lo = width ? std::max(0, i-2*width) : 0;
            int hi = width == 250 ? std::max(0, i-width) : i;
            int j = lo + int(rng()%(hi-lo+1));
            if(j != i && j != (i+1)%side) e.emplace_back(i, side+j);
        }
        // An odd component and two triangles joined by a bridge. The
        // latter have a perfect matching but no cover by even cycles.
        for(int x: {t, t+3, t+6}){
            e.emplace_back(x,x+1);
            e.emplace_back(x+1,x+2);
            e.emplace_back(x+2,x);
        }
        e.emplace_back(t+3,t+6);
        std::vector<int> p(3*side);
        std::iota(p.begin(), p.end(), 0);
        std::shuffle(p.begin(), p.end(), rng);
        std::shuffle(e.begin(), e.end(), rng);
        for(auto& [u,v]: e){
            u = p[u];
            v = p[v];
            if(rng() & 1) std::swap(u,v);
        }
        check(3*side, e, side+4, 0);
        e.push_back(e.front());
        check(65536, e, side+4, 137);
    }
    // Removing the star leaves isolates and an even cycle.
    check(65536, {{0,1},{0,2},{0,3},{4,5},{5,6},{6,7},{7,4}}, 3, 5);
}

// Every prefix is nearly tight. The dense ends remove the obvious
// degree-one starts, while the diagonal witnesses a perfect matching.
void triangular(){
    constexpr int half = 35293, ends = 12;
    Edges e;
    std::mt19937_64 rng(123771);
    for(int i = 0; i < half; ++i){
        e.emplace_back(i, half+i);
        for(int j = 0; j < 10; ++j) e.emplace_back(i, half+rng()%(i+1));
    }
    for(int i = 0; i < ends; ++i){
        for(int j = 0; j < ends; ++j){
            if(rng()%3){
                e.emplace_back(i, half+j);
                e.emplace_back(half-i-1, 2*half-j-1);
            }
        }
    }
    std::shuffle(e.begin(), e.end(), rng);
    check(2*half, e, half, 819546);
}

void small_core(){
    // One pair with two choices at each end still gives only one gain.
    // The one-sided pairs make 0..3 hubs without offering any gain.
    Edges e{{4,5},{0,4},{1,4},{2,5},{3,5}};
    for(int v = 0; v < 4; ++v) for(int j = 0; j < 4; ++j){
        int x = 6 + 8*v + 2*j;
        e.emplace_back(x,x+1);
        e.emplace_back(x,v);
    }
    check(4097, e, 18, 0);
    e.emplace_back(38,39);
    e.emplace_back(38,0);
    e.emplace_back(39,2);
    check(4097, e, 20, 1);

    // 500 low-degree centers with four two-edge arms apiece.
    // Only the inner edge of each arm is needed in an optimum.
    e.clear();
    for(int i = 0; i < 2000; ++i){
        e.emplace_back(2*i,2*i+1);
        e.emplace_back(2*i,4000+i/4);
    }
    check(4500, e, 2000, 2);

    // Include odd cycles, edges between hubs, parallel edges and
    // low-degree exceptions. Compare against the uncompressed graph.
    std::mt19937 rng(3863);
    for(int t = 0; t < 300; ++t){
        int l = 4 + int(rng()%32), r = 3 + int(rng()%24), n = 2*l+r;
        e.clear();
        for(int i = 0; i < l; ++i) e.emplace_back(2*i,2*i+1);
        for(int x = 0; x < 2*l; ++x){
            for(int j = int(rng()%4); j; --j) e.emplace_back(x,2*l+int(rng()%r));
        }
        for(int i = 0; i < t%6; ++i)
            e.emplace_back(2*l+int(rng()%r),2*l+int(rng()%r));
        GabowMatching exact(n);
        for(auto [x,y]: e) exact.add_edge(x,y);
        int optimum = exact.solve().cardinality;
        std::vector<int> p(n);
        std::iota(p.begin(), p.end(), 0);
        std::shuffle(p.begin(), p.end(), rng);
        std::shuffle(e.begin(), e.end(), rng);
        for(auto& [x,y]: e){
            x = p[x];
            y = p[y];
            if(rng()%2) std::swap(x,y);
        }
        check(4097, e, optimum, rng());
    }
}

// Subdivide every edge twice. Greedily filling BC blocks AB and CD.
// A perfect matching uses AB, CD and EF. The second case has more
// than 512 hubs and exercises exact matching after path suppression.
void subdivided_layers(){
    for(int w: {32, 64}){
        int k = 2*w+2, r = 4*w+2*k;
        Edges e;
        int n = r;
        auto complete = [&](int a, int b, int h, int width){
            for(int x = a; x < a+h; ++x) for(int y = b; y < b+width; ++y){
                e.emplace_back(n,n+1);
                e.emplace_back(x,n);
                e.emplace_back(y,n+1);
                n += 2;
            }
        };
        complete(w,2*w,w,w);
        complete(0,w,w,w);
        complete(2*w,3*w,w,w);
        complete(4*w,4*w+k,k,k);
        complete(0,4*w+1,w,k-1);
        complete(3*w,4*w+1,w,k-1);
        check(n, e, n/2, 0);
    }
}

void combine(){
    RandomizedGeneralMatchingResult a{2, {1,0,-1,-1,5,4,-1,-1}};
    RandomizedGeneralMatchingResult b{2, {-1,-1,3,2,-1,6,5,-1}};
    approximate::graph::randomized_matching_detail::combine(a,b);
    validate(8, {{0,1},{2,3},{4,5},{5,6}}, a, 3);
    RandomizedGeneralMatchingResult x{2, {-1,2,1,4,3,-1}};
    RandomizedGeneralMatchingResult y{3, {1,0,3,2,5,4}};
    approximate::graph::randomized_matching_detail::combine(x,y);
    require(x.cardinality == 3 && x.mate == y.mate);
}

template<class F> void expect_error(F fn){
    try{ fn(); }
    catch(const std::runtime_error&){ return; }
    throw std::logic_error("accepted invalid graph");
}

void api(){
    expect_error([]{ RandomizedGeneralMatching g(-1); });
    check(0, {}, 0, 5);
    RandomizedGeneralMatching g(4098);
    expect_error([&]{ g.add_edge(-1,0); });
    expect_error([&]{ g.add_edge(4098,4098); });
    g.add_edge(0,0);
    g.add_edge(0,1);
    g.add_edge(1,0);
    require(g.vertex_count() == 4098 && g.edge_count() == 2);
    validate(4098, {{0,1}}, g.solve(), 1);
    g.add_edge(2,3);
    validate(4098, {{0,1},{2,3}}, g.solve(), 2);
}
}  // namespace

int main(){
    api();
    boundary();
    chains_and_blossoms();
    large_sparse();
    augmented_cycles();
    triangular();
    small_core();
    subdivided_layers();
    combine();
}
