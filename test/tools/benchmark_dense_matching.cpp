// Manual benchmark (not an online-judge verification).
// g++ -O3 -DNDEBUG -std=c++20 test/tools/benchmark_dense_matching.cpp -o /tmp/bench_dense
// /tmp/bench_dense 2400
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../src/algorithm/matching/general/dense_matching.hpp"
#include "../../src/algorithm/matching/general/general_matching.hpp"
#include "../../src/algorithm/matching/general/gabow_matching.hpp"
#include "../../src/algorithm/matching/general/micali_vazirani_matching.hpp"

using Edge = std::pair<int, int>;
using Clock = std::chrono::steady_clock;

template<class Graph, class Cardinality>
std::pair<int, std::pair<double, double>> measure(int n, const std::vector<Edge>& edges,
                                                Cardinality cardinality){
    double build = std::numeric_limits<double>::infinity();
    double solve = build;
    int result = -1;
    for(int repeat = 0; repeat < 3; ++repeat){
        auto begin = Clock::now();
        Graph graph(n);
        for(auto [u, v]: edges) graph.add_edge(u, v);
        auto ready = Clock::now();
        auto matching = graph.solve();
        auto end = Clock::now();
        int current = cardinality(matching);
        if(result != -1 && result != current) throw std::logic_error("inconsistent result");
        result = current;
        build = std::min(build, std::chrono::duration<double, std::milli>(ready - begin).count());
        solve = std::min(solve, std::chrono::duration<double, std::milli>(end - ready).count());
    }
    return {result, {build, solve}};
}

int main(int argc, char** argv){
    int n = argc > 1 ? std::atoi(argv[1]) : 2400;
    if(n < 12 || n % 12 != 0) throw std::runtime_error("n must be a positive multiple of 12");
    std::mt19937 rng(18);
    const char* names[] = {"random", "unbalanced-bipartite", "clique-leaves", "six-layers",
                           "two-cliques", "random-shuffled"};
    std::cout << "case,algorithm,n,m,cardinality,build_ms,solve_ms\n";
    std::cout << std::fixed << std::setprecision(3);
    for(int c = 0; c < 6; ++c){
        std::vector<Edge> edges;
        const int k = n / 6, core = n * 2 / 3;
        for(int u = 0; u < n; ++u){
            for(int v = u + 1; v < n; ++v){
                bool e = false;
                switch(c){
                    case 0: case 5: e = rng() % 2; break;
                    case 1: e = u < n / 4 && v >= n / 4; break;
                    case 2: e = v < core || (u < core && v >= core && u == 2 * (v - core)); break;
                    case 3: {
                        const int order[] = {1, 2, 3, 4, 0, 5};
                        e = std::abs(order[u / k] - order[v / k]) == 1;
                        break;
                    }
                    case 4: e = (u < n / 2) == (v < n / 2); break;
                }
                if(e) edges.emplace_back(u, v);
            }
        }
        if(c == 5) std::shuffle(edges.begin(), edges.end(), rng);
        auto get = [](const auto& r){ return r.cardinality; };
        auto d = measure<DenseMatching>(n, edges, get);
        auto g = measure<GeneralMatching>(n, edges, [](const auto& r){ return r.size; });
        auto b = measure<GabowMatching>(n, edges, get);
        auto m = measure<MicaliVaziraniMatching>(n, edges, get);
        if(d.first != g.first || d.first != b.first || d.first != m.first){
            throw std::logic_error("cardinality mismatch");
        }
        auto print = [&](const char* name, const auto& r){
            std::cout << names[c] << ',' << name << ',' << n << ',' << edges.size() << ','
                      << r.first << ',' << r.second.first << ',' << r.second.second << '\n';
        };
        print("DenseMatching", d);
        print("GeneralMatching", g);
        print("GabowMatching", b);
        print("MicaliVaziraniMatching", m);
    }
}
