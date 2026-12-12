// Manual benchmark from the repository root. The optional argument sets
// the number of consecutive seeds starting at zero.
// g++ -std=c++20 -O3 -DNDEBUG test/tools/benchmark_randomized_general_matching.cpp -o /tmp/bench_random
// /tmp/bench_random 16
// Add -DGABOW_BASELINE to time the exact reference on the same inputs.
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "../../src/approximate/graph/randomized_general_matching.hpp"

namespace{
using Edge = std::pair<int, int>;
using Clock = std::chrono::steady_clock;

struct Instance{
    std::string name;
    int n, optimum;
    std::vector<Edge> edges;

    Instance(std::string name, int n, int optimum = -1)
        : name(std::move(name)), n(n), optimum(optimum < 0 ? n/2 : optimum){}

    void edge(int a, int b){ edges.emplace_back(a, b); }
    void clique(int a, int k){
        for(int i = 0; i < k; ++i)
            for(int j = 0; j < i; ++j) edge(a+i, a+j);
    }
    void complete(int a, int b, int h, int w){
        for(int i = 0; i < h; ++i)
            for(int j = 0; j < w; ++j) edge(a+i, b+j);
    }
    void reorder(){
        std::mt19937_64 rng(0xd317763dca1497a9ULL+n);
        std::vector<int> p(n);
        std::iota(p.begin(), p.end(), 0);
        std::shuffle(p.begin(), p.end(), rng);
        std::shuffle(edges.begin(), edges.end(), rng);
        for(auto& [u, v]: edges){
            u = p[u];
            v = p[v];
            if(rng() & 1) std::swap(u, v);
        }
    }
    void validate(int size, const std::vector<int>& mate) const{
        if(int(mate.size()) != n || size < 0 || size > optimum)
            throw std::logic_error(name + " invalid size");
        std::vector<bool> found(n);
        for(auto [u, v]: edges) if(mate[u] == v) found[u] = found[v] = true;
        int count = 0;
        for(int u = 0; u < n; ++u){
            int v = mate[u];
            if(v == -1) continue;
            if(v < 0 || v >= n || v == u || mate[v] != u || !found[u])
                throw std::logic_error(name + " invalid matching");
            count += u < v;
        }
        if(count != size) throw std::logic_error(name + " inconsistent size");
    }
};

void benchmark(Instance c, int trials){
    for(bool shuffled: {false, true}){
        if(shuffled) c.reorder();
#ifdef GABOW_BASELINE
        GabowMatching graph(c.n);
#else
        approximate::graph::RandomizedGeneralMatching graph(c.n);
#endif
        for(auto [u, v]: c.edges) graph.add_edge(u, v);
        int exact = 0, worst = 0, first_miss = -1;
        double total = 0;
        for(int seed = 0; seed < trials; ++seed){
            auto start = Clock::now();
#ifdef GABOW_BASELINE
            auto r = graph.solve();
#else
            auto r = graph.solve(std::uint64_t(seed));
#endif
            auto end = Clock::now();
            total += std::chrono::duration<double, std::milli>(end-start).count();
            c.validate(r.cardinality, r.mate);
            if(r.cardinality == c.optimum) ++exact;
            else if(first_miss < 0) first_miss = seed;
            worst = std::max(worst, c.optimum-r.cardinality);
        }
        std::cout << c.name << ',' << (shuffled ? "shuffle" : "natural")
                  << ',' << c.n << ',' << c.edges.size() << ',' << c.optimum
                  << ',' << trials << ',' << exact << ',' << 100.0*exact/trials
                  << ',' << worst << ',' << first_miss << ',' << total/trials << '\n';
    }
}

// Every layer prefix is tight. Diagonal edges give a perfect matching.
Instance layered(){
    constexpr int width = 24, depth = 96, half = width*depth;
    Instance c("layered", 2*half);
    for(int i = 0; i < depth; ++i){
        int a = i*width, b = half+a;
        if(i) c.complete(a, b-width, width, width);
        if(!i || i+1 == depth) c.complete(a, b, width, width);
        else for(int j = 0; j < width; ++j) c.edge(a+j, b+j);
        c.clique(a, width);
    }
    return c;
}

// At most 2a edges can touch the two smaller sides. All other matching
// edges must be bridges. Taking all bridges still leaves both sides matchable.
Instance hall(int bridges){
    constexpr int a = 128, b = 96, side = 2*a+b;
    // Six copies keep the whole input above the exact-solver threshold.
    constexpr int copies = 6;
    Instance c("hall_" + std::to_string(bridges), copies*2*side, copies*(2*a+bridges));
    for(int z = 0; z < copies; ++z){
        int base = z*2*side;
        for(int x: {base, base+side}){
            c.complete(x, x+a+b, a+b, a);
            c.clique(x+a+b, a);
        }
        for(int j = 0; j < bridges; ++j) c.edge(base+j, base+side+j);
    }
    return c;
}

// Every lane is an even path with extra edges. The independent half of
// the core needs all its neighbors, so lanes must be matched internally.
Instance sink(bool growing){
    const int h = 192, lanes = growing ? 96 : 240;
    int a = 2*h;
    Instance c(growing ? "sink_growing" : "sink_equal", a+lanes*(growing ? lanes+7 : 28));
    c.complete(0, h, h, h);
    c.clique(0, h);
    for(int i = 0; i < lanes; ++i){
        int b = a+6+2*(growing ? i+1 : 11);
        c.clique(a, 3);
        c.clique(b-3, 3);
        for(int v = a+2; v < b-3; ++v) c.edge(v, v+1);
        for(int v = a; v < b; ++v){
            c.edge(v, v%h);
            c.edge(v, (v+7)%h);
        }
        a = b;
    }
    return c;
}

// Diagonal matchings solve both cores and every banded corridor.
Instance two_cores(){
    constexpr int h = 160, lanes = 96;
    Instance c("two_cores", 4*h+lanes*(lanes+15));
    c.complete(0, h, h, h);
    c.complete(2*h, 3*h, h, h);
    c.clique(h, h);
    c.clique(2*h, h);
    int x = 4*h;
    for(int t = 0; t < lanes; ++t){
        int k = 8+t;
        for(int i = 0; i < k; ++i){
            c.edge(x+i, h+(i+t)%h);
            c.edge(x+k+i, 2*h+(t+3*i)%h);
            if(i) c.edge(x+i-1, x+i);
            int right = i < 3 ? 3 : (i >= k-3 ? k : i+1);
            for(int j = std::max(0, i-3); j < right; ++j) c.edge(x+i, x+k+j);
        }
        x += 2*k;
    }
    return c;
}

// One central odd clique competes for all gates. Only one vertex of it
// needs to be exposed, since the other clique and all lanes have even order.
Instance turnstile(){
    constexpr int lanes = 64, core = 20, k = 7;
    int a = core+k;
    Instance c("turnstile", a+lanes*(2*k+10+6*(lanes+1)));
    c.clique(0, core);
    c.clique(core, k);
    for(int i = 1; i <= lanes; ++i){
        int left = 3*i+1, l = a+k-1, r = l+2*(2*left+3)+1;
        c.clique(a, k);
        c.clique(r, k);
        for(int x = l; x < r; ++x) c.edge(x, x+1);
        for(int x = l+2; x < r; ++x) c.edge(x, x == l+2*left+1 ? core : 0);
        a = r+k;
    }
    return c;
}

// Multiple length-three links lead into the same corridors. Match each
// link's internal pair, each four-vertex path, each lane and the even core.
Instance wire(int extra){
    constexpr int lanes = 128, hubs = 32, core = 20, k = 7, len = 15;
    constexpr int chain = 4*len+2;
    int a = core+4*hubs, e = a+lanes*(2*k+chain+2*extra);
    Instance c("wire_128_32_" + std::to_string(extra), e+6*lanes*hubs);
    c.clique(0, core);
    for(int i = 0; i < hubs; ++i){
        int x = core+4*i;
        for(int j = 0; j < 3; ++j) c.edge(x+j, x+j+1);
        c.edge(x+1, 0);
        c.edge(x+2, 0);
    }
    auto link = [&](int x, int y, int& next){
        c.edge(x, next);
        c.edge(next, next+1);
        c.edge(next+1, y);
        next += 2;
    };
    std::vector<int> gates;
    for(int i = 0; i < lanes; ++i){
        int l = a+k-1, r = l+chain+1, p = l+2*len+1;
        gates.push_back(p);
        c.clique(a, k);
        c.clique(r, k);
        for(int x = l; x < r; ++x) c.edge(x, x+1);
        for(int x = l+2; x < r-1; ++x) if(x != p) c.edge(x, 0);
        for(int j = 0; j < hubs; ++j){
            link(core+4*j, l, e);
            link(core+4*j, r, e);
            link(core+4*j+3, p, e);
        }
        a = r+k;
    }
    for(int i = 0; i < lanes; ++i)
        for(int j = 1; j <= extra; ++j) link(gates[i]+1, gates[(i+j)%lanes], a);
    return c;
}
}  // namespace

int main(int argc, char** argv){
    int trials = argc > 1 ? std::stoi(argv[1]) : 16;
    if(trials < 1) throw std::invalid_argument("expected a positive trial count");
    std::cout << std::fixed << std::setprecision(6)
              << "case,layout,n,m,optimum,trials,exact,exact_pct,max_gap,first_miss_seed,mean_solve_ms\n";
    for(auto c: {layered(), hall(96), hall(48), sink(false), sink(true), two_cores(),
                 turnstile(), wire(8), wire(32), wire(64)}) benchmark(std::move(c), trials);
}
