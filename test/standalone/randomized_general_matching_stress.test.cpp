// competitive-verifier: STANDALONE
// With no arguments this is a silent regression test. For timings:
// g++ -std=c++20 -O3 -DNDEBUG test/standalone/randomized_general_matching_stress.test.cpp -o /tmp/stress
// /tmp/stress 4 8   # seeds [0,4), scale 8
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
struct Instance{
    std::string name;
    int n, optimum;
    std::vector<std::pair<int,int>> edges;

    Instance(std::string label, int size, int target = -1)
        : name(std::move(label)), n(size), optimum(target < 0 ? n/2 : target){}

    void edge(int a, int b){ edges.emplace_back(a,b); }
    void cycle(int start, int size){
        for(int i = 0; i < size; ++i) edge(start+i,start+(i+1)%size);
    }
    void clique(int a, int size){
        for(int i = 0; i < size; ++i)
            for(int j = 0; j < i; ++j) edge(a+i,a+j);
    }
    void complete(int a, int b, int h, int w){
        for(int i = 0; i < h; ++i)
            for(int j = 0; j < w; ++j) edge(a+i,b+j);
    }
    void reorder(){
        std::mt19937_64 rng(0x6fa2cb7a3694ULL+n);
        std::vector<int> p(n);
        std::iota(p.begin(),p.end(),0);
        std::shuffle(p.begin(),p.end(),rng);
        std::shuffle(edges.begin(),edges.end(),rng);
        for(auto& [x,y]: edges){
            x = p[x];
            y = p[y];
            if(rng() & 1) std::swap(x,y);
        }
    }
    void validate(int size, const std::vector<int>& mate) const{
        if(int(mate.size()) != n || size < 0 || size > optimum)
            throw std::logic_error(name + " invalid size");
        std::vector<char> seen(n);
        for(auto [x,y]: edges) if(mate[x] == y) seen[x] = seen[y] = 1;
        int count = 0;
        for(int x = 0; x < n; ++x){
            int y = mate[x];
            if(y == -1) continue;
            if(y < 0 || y >= n || y == x || mate[y] != x || !seen[x])
                throw std::logic_error(name + " invalid mate");
            count += x < y;
        }
        if(count != size) throw std::logic_error(name + " inconsistent count");
    }
};

// BC competes with AB and CD. The latter two plus EF (and GH if
// present) give a perfect matching. Sharing E creates odd cycles.
// With separate E and G, the entire graph is bipartite.
Instance decoys(int copies, bool connected, bool split, int triangles){
    constexpr int w = 64, k = 2*w+2;
    int block = 4*w+(split ? 4 : 2)*k;
    int base = copies*block;
    Instance c(triangles ? "deficient" : split ? "bipartite" :
               connected ? "connected" : "disjoint", base+3*triangles, base/2+triangles);
    for(int a = 0; a < base; a += block){
        int e = a+4*w, g = split ? e+2*k : e;
        c.complete(a+w,a+2*w,w,w);
        c.complete(a,a+w,w,w);
        c.complete(a+2*w,a+3*w,w,w);
        c.complete(e,e+k,k,k);
        if(split) c.complete(g,g+k,k,k);
        c.complete(a,e+1,w,k-1);
        c.complete(a+3*w,g+1,w,k-1);
        if(connected){
            if(!split) c.edge(e+1,e+2);
            if(a) c.edge(e+1,e+1-block);
        }
    }
    // Only one triangle can use the shared attachment. This also
    // removes one vertex from the even base, so no net gain is possible.
    for(int i = base; i < c.n; i += 3){
        c.cycle(i,3);
        c.edge(i,4*w+1);
    }
    return c;
}

// Disjoint cliques tempt the search away from the unique AB diagonal.
// Taking that diagonal leaves each EF block perfectly matchable.
Instance quartets(int s){
    constexpr int w = 96, k = 98, block = 2*w+2*k;
    Instance c("quartets",(10+s)*block);
    for(int a = 0; a < c.n; a += block){
        int b = a+w, e = b+w;
        for(int i = 0; i < w; i += 4) c.clique(b+i,4);
        for(int i = 0; i < w; ++i) c.edge(a+i,b+i);
        for(int i = 0; i < w; ++i)
            for(int j = 0; j < 5; ++j) c.edge(a+i,e+1+(i+j)%(k-1));
        c.complete(e,e+k,k,k);
    }
    return c;
}

// A common even clique touches every corridor. Match it internally,
// take the alternating perfect matching on each length-five path and
// match EF. BC and all edges to the clique can be avoided.
Instance bottleneck(int s){
    constexpr int w = 12, k = 42, h = 16, block = 12*w+2*k;
    Instance c("bottleneck",h+(19+s)*block);
    c.clique(0,h);
    for(int a = h; a < c.n; a += block){
        int e = a+4*w, t = e+2*k;
        c.complete(a,e+1,w,2*w);
        c.complete(a+3*w,e+1,w,2*w);
        c.complete(e,e+k,k,k);
        c.complete(0,a,h,4*w);
        c.complete(a+w,a+2*w,w,w);
        for(int start: {a,a+3*w}){
            int x = start;
            for(int j = 0; j < 4; ++j){
                c.complete(0,t,h,w);
                for(int i = 0; i < w; ++i) c.edge(x+i,t+i);
                x = t;
                t += w;
            }
            for(int i = 0; i < w; ++i) c.edge(x+i,start+(start == a ? w : -w)+i);
        }
    }
    return c;
}

// Each path has even order. Taking its alternating perfect matching
// leaves all shared pairs intact. Greedy takes the opposite parity,
// exposing paths of distinct lengths to the same shared pairs.
Instance shared_paths(int variant){
    constexpr int paths = 64;
    int h = variant == 0 ? 5 : 16;
    const bool chords = variant >= 3;
    int shift = variant == 0 || variant == 3 ? 0 : 2;
    int n = 4*h;
    const char* names[] = {"shared_clique", "shared_parallel", "shared_leaves",
                           "shared_chords", "repeated_chords"};
    Instance c(names[variant],0);
    std::vector<std::pair<int,int>> initial;
    for(int x = 0; x < n; x += 2) initial.emplace_back(x,x+1);
    for(int i = 0; i < paths; ++i){
        int len = chords ? 73+2*i : 21+2*(i+shift);
        for(int j = 0; j < len; ++j){
            if(j%2) initial.emplace_back(n+j,n+j+1);
            else c.edge(n+j,n+j+1);
        }
        for(int j = 0; j < h; ++j){
            int a = n+shift, b = n+len-shift;
            c.edge(a,2*j);
            c.edge(a+5,2*j+1);
            c.edge(b,2*h+2*j);
            c.edge(b-5,2*h+2*j+1);
        }
        // Interior vertices can branch as well, so a fixed degree
        // cutoff can hide the entire path along with the shared pairs.
        if(chords){
            for(int j = 2; j <= len; j += 2)
                for(int k = 1; k <= 20 && j-1-2*k >= 1; ++k)
                    c.edge(n+j,n+j-1-2*k);
        }
        n += len+1;
    }
    // Change the density without affecting the perfect matching.
    if(variant == 0){
        c.clique(n,600);
        n += 600;
    }else if(variant == 1 || variant == 4){
        for(int j = 1; j < 48; ++j)
            c.edges.insert(c.edges.end(),initial.begin(),initial.end());
    }else if(variant == 2){
        for(int j = 0; j < 48; ++j){
            int y = n+2*j;
            initial.emplace_back(y,y+1);
            c.edge(y,y+1);
            for(int x = 4*h; x < n; ++x) c.edge(x,y);
        }
        n += 96;
    }
    c.edges.insert(c.edges.begin(),initial.begin(),initial.end());
    c.n = n;
    c.optimum = n/2;
    return c;
}

// The two balanced complete bipartite graphs have to match internally
// in any perfect matching. This forces the diagonal of the band as well.
Instance band(int w){
    constexpr int p = 4096, d = 8, q = 2;
    int k = w+d+2*q, s = 4*k;
    Instance c("band_"+std::to_string(w),s+2*p);
    c.complete(0,k,k,k);
    c.complete(2*k,3*k,k,k);
    for(int i = w; i < p; ++i) c.edge(s+i,s+p+i-w);
    std::mt19937 rng(57);
    for(int i = 0; i < p; ++i){
        c.edge(s+i,s+p+i);
        for(int j = 0; j < d; ++j){
            int y = i-1-int(rng()%(2*w));
            if(y >= 0 && y != i-w) c.edge(s+i,s+p+y);
        }
        for(int j = 0; j < q+(i < w ? d : 0); ++j) c.edge(s+i,j);
        for(int j = 0; j < q+(i >= p-w ? d : 0); ++j) c.edge(s+p+i,2*k+j);
    }
    return c;
}

// Keep the diagonal of a chorded cycle. Pendants can use their own
// edges. Two triangles use their bridge and the edge opposite each
// bridge endpoint, while a single triangle leaves one vertex free.
Instance perturbed_cycle(int variant){
    constexpr int m = 16384;
    const char* names[] = {"pendant_pairs","one_triangle","triangle_pairs",
                           "open_cycle","extra_chords"};
    Instance c(names[variant],2*m);
    std::mt19937_64 rng(659948);
    for(int i = 0; i < m; ++i){
        c.edge(i,m+i);
        if(i+1 < m || variant != 3) c.edge(i,m+(i+1)%m);
        int lo = std::max(0,i-500), hi = std::max(0,i-250);
        int y = lo+int(rng()%(hi-lo+1));
        if(y != i && y != (i+1)%m) c.edge(i,m+y);
    }
    for(int i = 0; i < 2*m; i += 500){
        if(variant == 0){
            c.edge(i,c.n);
            c.edge(c.n,c.n+1);
            c.n += 2;
        }else if(variant == 1 || variant == 2){
            c.edge(i,c.n);
            c.cycle(c.n,3);
            c.n += 3;
            if(variant == 1) break;
            c.edge(c.n-1,c.n);
            c.cycle(c.n,3);
            c.n += 3;
        }else if(variant == 4) c.edge(i,(i+2)%(2*m));
    }
    c.optimum = c.n/2;
    return c;
}

// All edges touch a hub, and the first h outer vertices cover all hubs.
Instance hubs(int s){
    constexpr int h = 641;
    Instance c("skewed_degrees", h+8192*s, h);
    c.cycle(0,h);
    for(int x = h; x < c.n; ++x){
        c.edge(x,0);
        c.edge(x,1);
        c.edge(x,x%h);
        c.edge(x,(31*x+17)%h);
    }
    return c;
}

// Repeated edges point away from the unique diagonal perfect matching.
Instance duplicates(int s){
    int h = 2049*s;
    Instance c("parallel_path", 2*h);
    for(int x = 0; x < h; ++x){
        if(x) for(int j = 0; j < 16; ++j) c.edge(h+x-1,x);
        c.edge(x,h+x);
        c.edge(x,x);
    }
    return c;
}

// Deleting the h hubs leaves q odd cycles. At most h cycles can
// match externally, and each hub can take a different cycle.
Instance barrier(int s){
    int h = 552, q = 1024*s;
    Instance c("odd_barrier", h+7*q, h+3*q);
    for(int i = 0; i < q; ++i){
        int x = h+7*i;
        c.cycle(x,7);
        for(int j = 0; j < 7; ++j) c.edge(x+j,(i+j)%h);
    }
    return c;
}

// Nested odd cycles joined at their final endpoints. Taking the
// bridge leaves a path of even order on either side.
Instance nested(int s){
    int h = 4096*s+1;
    Instance c("nested_blossoms", 2*h);
    for(int start: {0,h}){
        for(int i = 1; i < h; ++i) c.edge(start+i-1,start+i);
        for(int i = 2; i < h; i += 2) c.edge(start,start+i);
    }
    c.edge(h-1,2*h-1);
    return c;
}

// A disjoint 3-, 5- and 7-cycle in every group of 15 vertices.
Instance components(int s){
    int q = 512*s;
    Instance c("many_odd_components", 15*q, 6*q);
    for(int i = 0; i < c.n; i += 15){
        c.cycle(i,3);
        c.cycle(i+3,5);
        c.cycle(i+8,7);
    }
    return c;
}

// Tight prefixes in both sparse and dense triangular regions.
// The diagonal remains a perfect matching.
Instance triangular(int s){
    int h = 4096*s;
    Instance c("triangular", 2*h);
    std::mt19937 rng(35293);
    for(int i = 0; i < h; ++i){
        for(int j = 0; j < 10; ++j) c.edge(i,h+int(rng()%(i+1)));
        c.edge(i,h+i);
    }
    c.complete(0,h,16,16);
    c.complete(h-16,2*h-16,16,16);
    return c;
}

// Two odd cliques force the alternating choice along the path.
Instance corridor(int s){
    Instance c("long_corridor",8192*s+10);
    for(int i = 4; i < c.n-5; ++i) c.edge(i,i+1);
    c.clique(0,5);
    c.clique(c.n-5,5);
    return c;
}

// The original even cycle witnesses the upper bound.
Instance cubic(int s){
    Instance c("cubic_cycle",8192*s);
    c.cycle(0,c.n);
    std::vector<int> p(c.n);
    std::iota(p.begin(),p.end(),0);
    std::shuffle(p.begin(),p.end(),std::mt19937(19843));
    for(int i = 0; i < c.n; i += 2) c.edge(p[i],p[i+1]);
    return c;
}

// The bridge between odd cliques makes the nonisolated core perfect.
Instance padded(int s){
    constexpr int k = 257;
    Instance c("padded_dense", 32768*s, k);
    c.clique(0,k);
    c.clique(k,k);
    c.edge(0,k);
    return c;
}

bool benchmark(Instance c, int trials, bool report){
    using Clock = std::chrono::steady_clock;
    bool passed = true;
    for(bool shuffle: {false,true}){
        if(shuffle) c.reorder();
        approximate::graph::RandomizedGeneralMatching graph(c.n);
        for(auto [x,y]: c.edges) graph.add_edge(x,y);
        int exact = 0, gap = 0, first = -1;
        double total = 0;
        for(int seed = 0; seed < trials; ++seed){
            auto start = Clock::now();
            auto r = graph.solve(std::uint64_t(seed));
            auto end = Clock::now();
            total += std::chrono::duration<double,std::milli>(end-start).count();
            c.validate(r.cardinality,r.mate);
            if(r.cardinality == c.optimum) ++exact;
            else if(first < 0) first = seed;
            gap = std::max(gap,c.optimum-r.cardinality);
        }
        if(report || first >= 0){
            std::cout << c.name << ',' << (shuffle ? "shuffle" : "natural")
                      << ',' << c.n << ',' << graph.edge_count() << ',' << c.optimum
                      << ',' << trials << ',' << exact << ',' << gap << ',' << first
                      << ',' << total/trials << '\n';
        }
        passed &= exact == trials;
    }
    return passed;
}
}  // namespace

int main(int argc, char** argv){
    int trials = argc > 1 ? std::stoi(argv[1]) : 1;
    int s = argc > 2 ? std::stoi(argv[2]) : 1;
    if(trials < 1 || s < 1 || s > 64)
        throw std::invalid_argument("expected positive trials and scale in [1,64]");
    bool report = argc > 1;
    if(report) std::cout << std::fixed << std::setprecision(6)
        << "case,layout,n,m,optimum,trials,exact,max_gap,first_miss_seed,mean_solve_ms\n";
    bool ok = true;
    for(bool connected: {false,true})
        ok &= benchmark(decoys(7+s,connected,false,0),trials,report);
    ok &= benchmark(decoys(5+s,true,true,0),trials,report);
    ok &= benchmark(decoys(7+s,true,false,128),trials,report);
    for(int variant = 0; variant < 5; ++variant){
        ok &= benchmark(shared_paths(variant),trials,report);
        ok &= benchmark(perturbed_cycle(variant),trials,report);
    }
    for(int w: {64,128}) ok &= benchmark(band(w),trials,report);
    for(auto generate: {quartets,bottleneck,hubs,duplicates,barrier,nested,components,
                        triangular,corridor,cubic,padded})
        ok &= benchmark(generate(s),trials,report);
    return ok ? 0 : 1;
}
