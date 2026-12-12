// g++ -std=c++20 -O3 -DNDEBUG test/tools/benchmark_randomized_maximum_weight_general_matching.cpp -o /tmp/weighted
// /tmp/weighted 8   # seeds 0 through 7
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "../../src/algorithm/matching/general/maximum_weight_general_matching.hpp"
#include "../../src/approximate/graph/randomized_maximum_weight_general_matching.hpp"

namespace{
using Edge = MaximumWeightGeneralMatchingEdge<long long>;
using Clock = std::chrono::steady_clock;

long long greedy(int n, std::vector<Edge> edges){
    std::stable_sort(edges.begin(), edges.end(), [](const Edge& a, const Edge& b){
        return a.weight > b.weight;
    });
    std::vector<bool> used(n);
    long long total = 0;
    for(auto [u,v,w]: edges) if(!used[u] && !used[v]){
        used[u] = used[v] = true;
        total += w;
    }
    return total;
}

void benchmark(const std::string& name, int n, const std::vector<Edge>& edges, int trials,
               long long optimum = 0){
    approximate::graph::RandomizedMaximumWeightGeneralMatching graph(n);
    for(auto [u,v,w]: edges) graph.add_edge(u,v,w);
    double reference_ms = 0;
    if(!optimum){
        auto start = Clock::now();
        optimum = maximum_weight_general_matching(n, edges).weight;
        reference_ms = std::chrono::duration<double, std::milli>(Clock::now()-start).count();
    }
    auto greedy_start = Clock::now();
    long long baseline = greedy(n, edges), worst = optimum;
    double greedy_ms = std::chrono::duration<double, std::milli>(Clock::now()-greedy_start).count();
    int hits = 0;
    double total = 0, ms = 0;
    for(int seed = 0; seed < trials; ++seed){
        auto start = Clock::now();
        auto r = graph.solve(seed);
        ms += std::chrono::duration<double, std::milli>(Clock::now()-start).count();
        if(int(r.mate.size()) != n) throw std::logic_error(name + ": invalid length");
        std::vector<long long> weight(n);
        for(auto [u,v,w]: edges) if(r.mate[u] == v)
            weight[u] = weight[v] = std::max(weight[u],w);
        long long sum = 0;
        int count = 0;
        for(int u = 0; u < n; ++u){
            int v = r.mate[u];
            if(v == -1) continue;
            if(v < 0 || v >= n || v == u || r.mate[v] != u || !weight[u])
                throw std::logic_error(name + ": invalid pair");
            if(u < v){ sum += weight[u]; ++count; }
        }
        if(sum != r.weight || count != r.cardinality || sum > optimum || sum < baseline)
            throw std::logic_error(name + ": invalid weight or size");
        hits += sum == optimum;
        worst = std::min(worst, sum);
        total += sum;
    }
    std::cout << name << ',' << n << ',' << edges.size() << ',' << optimum << ','
              << baseline << ',' << trials << ',' << hits << ',' << 100.0*worst/optimum
              << ',' << 100.0*total/trials/optimum << ',' << ms/trials << ','
              << 100.0*baseline/optimum << ',' << greedy_ms << ',';
    if(reference_ms) std::cout << reference_ms;
    std::cout << '\n';
}

void random_graph(const std::string& name, int degree, int base, int range, int trials, int n = 800){
    std::mt19937_64 rng(167819+degree);
    std::vector<Edge> edges;
    for(int u = 0; u < n; ++u) for(int v = 0; v < u; ++v)
        if(int(rng()%(n-1)) < degree) edges.push_back({u,v,base+int(rng()%range)});
    std::shuffle(edges.begin(), edges.end(), rng);
    benchmark(name, n, edges, trials);
}

// Each edge weighs at most the sum of its endpoint prices. A perfect
// matching of tight edges attains the sum of all prices in both cases.
void planted(bool cycles, int trials){
    constexpr int n = 100000;
    std::mt19937_64 rng(436251);
    std::vector<int> price(n), p(n);
    std::vector<Edge> edges;
    auto tight = [&](int u, int v){ edges.push_back({u,v,price[u]+price[v]}); };
    if(cycles){
        // Two pentagons: the bridge of weight 90 and four edges of
        // weight 100 beat the greedy choices of weight 120 at both roots.
        constexpr int values[] = {45,75,25,25,75};
        for(int i = 0; i < n; ++i) price[i] = values[i%5];
        for(int i = 0; i < n; i += 5)
            for(int j = 0; j < 5; ++j) tight(i+j, i+(j+1)%5);
        for(int i = 0; i < n; i += 10) tight(i,i+5);
    }else{
        for(int& x: price) x = 1 + int(rng()%1000);
        for(int i = 0; i < n; i += 2) tight(i,i+1);
    }
    while(edges.size() < 3*n){
        int u = int(rng()%n), v = int(rng()%n);
        if(u == v) continue;
        int bound = price[u]+price[v];
        int w = cycles ? 1+int(rng()%20) : bound-1-int(rng()%((bound+3)/4));
        edges.push_back({u,v,w});
    }
    std::iota(p.begin(), p.end(), 0);
    std::shuffle(p.begin(), p.end(), rng);
    std::shuffle(edges.begin(), edges.end(), rng);
    for(auto& edge: edges){
        edge.from = p[edge.from];
        edge.to = p[edge.to];
    }
    benchmark(cycles ? "pentagons" : "prices", n, edges, trials,
              std::accumulate(price.begin(), price.end(), 0LL));
}
}  // namespace

int main(int argc, char** argv){
    int trials = argc > 1 ? std::stoi(argv[1]) : 8;
    if(trials < 1) throw std::invalid_argument("expected a positive trial count");
    std::cout << std::fixed << std::setprecision(6)
              << "case,n,m,optimum,greedy,trials,exact,min_pct,mean_pct,mean_solve_ms,"
                 "greedy_pct,greedy_ms,blossom_ms\n";
    random_graph("sparse", 6, 1, 1000000, trials);
    random_graph("ties", 8, 1, 4, trials);
    random_graph("near_equal", 10, 10000, 50, trials);
    random_graph("complete", 799, 1, 1000000, trials);
    random_graph("large_sparse", 6, 1, 1000000, trials, 3200);
    random_graph("large_ties", 8, 1, 4, trials, 3200);
    random_graph("large_near_equal", 10, 10000, 50, trials, 3200);
    random_graph("wide_sparse", 6, 1, 1000000, trials, 6400);
    random_graph("wide_ties", 8, 1, 4, trials, 6400);
    random_graph("wide_near_equal", 10, 10000, 50, trials, 6400);
    planted(false, trials);
    planted(true, trials);
}
