// Manual benchmark for yukicoder No.3863. Pass the number of seeds starting
// at zero for the small and large cases separately. Zero skips a case.
// g++ -std=c++20 -O3 -DNDEBUG test/tools/benchmark_small_core.cpp -o /tmp/bench_core
// /tmp/bench_core 128 3
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "../../src/approximate/graph/randomized_general_matching.hpp"

namespace{
using Clock = std::chrono::steady_clock;

// Split the right vertices into A,B,C,D (width w) and E,F (width k).
// Each left pair links two blocks of d consecutive right vertices.
// AB, CD and EF alone give a perfect matching: in each complete block
// grid, take d distinct cyclic diagonals, one per offset within a block.
// Keep the internal edge of every unused pair. BC, AE and DE tempt the
// greedy seed away from this solution and concentrate alternating paths.
void benchmark(bool large, int trials){
    if(!trials) return;
    const int w = large ? 60 : 32, k = large ? 120 : 66;
    const int d = large ? 3 : 1;
    std::vector<std::pair<int, int>> pairs;
    auto complete = [&](int a, int b, int h, int width){
        for(int i = 0; i < h; i += d)
            for(int j = 0; j < width; j += d) pairs.emplace_back(a+i,b+j);
    };
    auto decoys = [&]{
        complete(0, 4*w+d, w, k-d);
        complete(3*w, 4*w+d, w, k-d);
    };
    for(int i = 0; i < 3; ++i) complete(i*w, (i+1)*w, w, w);
    complete(4*w, 4*w+k, k, k);
    decoys();
    if(large){
        const int prefix = 3*int(pairs.size());
        for(int i = 0; i < 100; ++i){
            complete(w, 2*w, w, w);
            decoys();
        }
        const auto pattern = pairs;
        pairs.resize(600000);
        for(int i = prefix; i < int(pairs.size()); ++i){
            if(i%3 == 1){
                pairs[i] = pattern[i%pattern.size()];
            }else{
                int x = (i%2 ? 0 : 3*w) + 13*i%w;
                int y = 4*w+d + 17*i%(k-d);
                pairs[i] = {x-x%d, y-y%d};
            }
        }
    }

    const int left = 2*int(pairs.size()), right = 4*w+2*k, n = left+right;
    approximate::graph::RandomizedGeneralMatching graph(n);
    for(int i = 0; i < left; i += 2) graph.add_edge(i, i+1);
    auto start_of_block = [&](int i){
        return left + (i%2 ? pairs[i/2].second : pairs[i/2].first);
    };
    for(int i = 0; i < left; ++i)
        for(int j = 0; j < d; ++j) graph.add_edge(i, start_of_block(i)+j);

    int exact = 0, worst = 0, first_miss = -1;
    double total = 0;
    for(int seed = 0; seed < trials; ++seed){
        auto start = Clock::now();
        auto r = graph.solve(std::uint64_t(seed));
        auto end = Clock::now();
        total += std::chrono::duration<double, std::milli>(end-start).count();
        if(int(r.mate.size()) != n) throw std::logic_error("invalid mate size");
        int count = 0;
        for(int i = 0; i < n; ++i){
            int v = r.mate[i];
            if(v == -1) continue;
            if(v < 0 || v >= n || r.mate[v] != i || (i >= left && v >= left))
                throw std::logic_error("invalid matching");
            if(i < left && v != (i^1) && (v < start_of_block(i) || v >= start_of_block(i)+d))
                throw std::logic_error("missing edge");
            count += i < v;
        }
        if(count != r.cardinality) throw std::logic_error("inconsistent size");
        if(count == n/2) ++exact;
        else if(first_miss < 0) first_miss = seed;
        worst = std::max(worst, n/2-count);
    }
    std::cout << (large ? "large" : "small") << ',' << left/2 << ',' << right
              << ',' << graph.edge_count() << ',' << n/2 << ',' << trials << ',' << exact
              << ',' << worst << ',' << first_miss << ',' << total/trials << '\n';
}
}  // namespace

int main(int argc, char** argv){
    int small = argc > 1 ? std::stoi(argv[1]) : 128;
    int large = argc > 2 ? std::stoi(argv[2]) : 3;
    if(small < 0 || large < 0) throw std::invalid_argument("negative trial count");
    std::cout << std::fixed << std::setprecision(6)
              << "case,L,R,m,optimum,trials,exact,max_gap,first_miss_seed,mean_solve_ms\n";
    benchmark(false, small);
    benchmark(true, large);
}
