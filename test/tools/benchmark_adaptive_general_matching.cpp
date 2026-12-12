// Manual benchmark. Run from the repository root:
// g++ -O3 -DNDEBUG -std=c++20 test/tools/benchmark_adaptive_general_matching.cpp -o /tmp/bench_adaptive
// /tmp/bench_adaptive
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../src/algorithm/matching/general/adaptive_general_matching.hpp"
#include "../../src/algorithm/matching/general/dense_matching.hpp"
#include "../../src/algorithm/matching/general/gabow_matching.hpp"
#include "../../src/algorithm/matching/general/general_matching.hpp"
#include "../../src/algorithm/matching/general/micali_vazirani_matching.hpp"

using Edges = std::vector<std::pair<int, int>>;
using Clock = std::chrono::steady_clock;

template<class Graph>
double measure(int n, const Edges& edges, int& expected){
    const auto begin = Clock::now();
    Graph graph(n);
    for(auto [u, v]: edges) graph.add_edge(u, v);
    auto [size, mate] = graph.solve();
    const auto end = Clock::now();

    if(int(mate.size()) != n) throw std::logic_error("wrong mate length");
    std::vector<char> found(n);
    for(auto [u, v]: edges){
        if(mate[u] == v) found[u] = found[v] = 1;
    }
    int pairs = 0;
    for(int u = 0; u < n; ++u){
        const int v = mate[u];
        if(v == -1) continue;
        if(v < 0 || v >= n || v == u || mate[v] != u || !found[u])
            throw std::logic_error("invalid matching");
        pairs += u < v;
    }
    if(expected < 0) expected = pairs;
    if(size != pairs || pairs != expected) throw std::logic_error("cardinality mismatch");
    return std::chrono::duration<double, std::milli>(end - begin).count();
}

void benchmark(const char* name, int n, const Edges& edges, int expected = -1){
    struct Method{
        const char* name;
        double (*run)(int, const Edges&, int&);
    };
    std::vector<Method> methods = {
        {"AdaptiveGeneralMatching", measure<AdaptiveGeneralMatching>},
        {"GabowMatching", measure<GabowMatching>},
        {"MicaliVaziraniMatching", measure<MicaliVaziraniMatching>}
    };
    // Avoid quadratic bit matrices and expensive repeated searches on large cases.
    if(n <= 4096){
        methods.push_back({"DenseMatching", measure<DenseMatching>});
        methods.push_back({"GeneralMatching", measure<GeneralMatching>});
    }
    constexpr int rounds = 5;
    const int k = int(methods.size());
    std::vector<std::vector<double>> times(k);
    // One warm-up, then rotate the order of the solvers each round.
    for(int r = 0; r <= rounds; ++r){
        for(int i = 0; i < k; ++i){
            const int j = (i + r) % k;
            double ms = methods[j].run(n, edges, expected);
            if(r) times[j].push_back(ms);
        }
    }
    for(int i = 0; i < k; ++i){
        std::sort(times[i].begin(), times[i].end());
        std::cout << name << ',' << methods[i].name << ',' << n << ',' << edges.size()
                  << ',' << expected << ',' << times[i][rounds / 2] << '\n';
    }
}

int main(){
    std::mt19937 rng(20261212);
    auto permute = [&](int n, Edges& edges){
        std::vector<int> p(n);
        std::iota(p.begin(), p.end(), 0);
        std::shuffle(p.begin(), p.end(), rng);
        for(auto& [u, v]: edges){ u = p[u]; v = p[v]; }
        std::shuffle(edges.begin(), edges.end(), rng);
    };
    std::cout << "case,algorithm,n,m,cardinality,median_build_solve_ms\n"
              << std::fixed << std::setprecision(6);
    constexpr int n = 1200;
    for(int degree: {4, n / 2}){
        Edges edges;
        for(int u = 0; u < n; ++u)
            for(int v = u + 1; v < n; ++v)
                if(int(rng() % n) < degree) edges.emplace_back(u, v);
        permute(n, edges);
        benchmark(degree == 4 ? "sparse" : "dense", n, edges);
    }
    {
        // Two odd cliques prevent a perfect matching even at high density.
        Edges edges;
        for(int i: {0, 601})
            for(int u = i; u < i + 601; ++u)
                for(int v = u + 1; v < i + 601; ++v) edges.emplace_back(u, v);
        benchmark("odd-cliques", 1202, edges, 600);
    }
    {
        Edges edges;
        for(int u = 0; u < 320; ++u)
            for(int v = 320; v < 960; ++v) edges.emplace_back(u, v);
        benchmark("unbalanced-bipartite", 960, edges, 320);
    }
    {
        constexpr int count = 4000;
        Edges edges{{0, 1}};
        std::vector<int> urn{0, 1};
        for(int v = 2; v < count; ++v){
            int a = urn[rng() % urn.size()], b;
            do b = urn[rng() % urn.size()]; while(b == a);
            edges.emplace_back(v, a);
            edges.emplace_back(v, b);
            urn.insert(urn.end(), {v, v, a, b});
        }
        permute(count, edges);
        benchmark("preferential", count, edges);
    }
    {
        constexpr int count = 50000;
        // A Hamiltonian cycle and random chords, with duplicates removed.
        Edges edges{{0, count - 1}};
        for(int u = 0; u < count; ++u){
            if(u + 1 < count) edges.emplace_back(u, u + 1);
            for(int j = 0; j < 2; ++j){
                int v = int(rng() % count);
                if(u != v) edges.emplace_back(std::min(u, v), std::max(u, v));
            }
        }
        std::sort(edges.begin(), edges.end());
        edges.erase(std::unique(edges.begin(), edges.end()), edges.end());
        permute(count, edges);
        benchmark("shuffled-cycle-chords", count, edges, count / 2);
    }
    {
        constexpr int side = 200, count = side * side;
        Edges edges;
        for(int v = 0; v < count; ++v){
            if(v % side) edges.emplace_back(v - 1, v);
            if(v >= side) edges.emplace_back(v - side, v);
            if(v >= side && v % side) edges.emplace_back(v - side - 1, v);
        }
        permute(count, edges);
        benchmark("shuffled-triangular-grid", count, edges, count / 2);
    }
}
