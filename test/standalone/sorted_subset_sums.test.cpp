// competitive-verifier: STANDALONE

#include <limits>
#include <numeric>
#include <stdexcept>
#include <vector>

#include "../../src/algorithm/other/dynamic_programming/resource/sorted_subset_sums.hpp"

namespace{

void check(const std::vector<int>& weights){
    const int total = std::accumulate(weights.begin(), weights.end(), 0);
    std::vector<unsigned char> reachable(total + 1);
    reachable[0] = 1;
    int prefix = 0;
    for(int w: weights){
        for(int s = prefix; s >= 0; --s) reachable[s + w] |= reachable[s];
        prefix += w;
    }

    std::vector<int> expected;
    for(int s = 0; s <= total; ++s){
        if(reachable[s]) expected.push_back(s);
    }
    if(sorted_subset_sums(weights) != expected){
        throw std::runtime_error("sorted sums differ from 0/1 DP");
    }
}

void enumerate(std::vector<int>& weights){
    check(weights);
    if(weights.size() == 6) return;
    for(int w = 0; w <= 5; ++w){
        weights.push_back(w);
        enumerate(weights);
        weights.pop_back();
    }
}

}  // namespace

int main(){
    std::vector<int> weights;
    enumerate(weights);
    check({0, 37, 0, 64, 128, 37, 0, 1, 0});
    check({14, 0, 28, 70, 70, 154, 154, 154});
    check({1, 2, 4, 8, 16, 32, 64, 128, 256, 512});

    // Fragmented sums on both sides of the packed DP threshold.
    for(int n: {63, 126, 128, 129, 150}){
        weights.clear();
        for(int i = 0; i < n; ++i) weights.push_back(513 + 2 * i);
        check(weights);
    }

    weights.assign(50000, 2);
    weights.push_back(1);
    std::vector<int> dense(100002);
    std::iota(dense.begin(), dense.end(), 0);
    if(sorted_subset_sums(weights) != dense){
        throw std::runtime_error("incorrect dense interval");
    }

    constexpr int max = std::numeric_limits<int>::max();
    if(sorted_subset_sums({max - 1, 0, 1}) != std::vector<int>{0, 1, max - 1, max}){
        throw std::runtime_error("incorrect sparse sums at the int boundary");
    }
    try{
        (void)sorted_subset_sums({4, -1});
        throw std::runtime_error("negative weight accepted");
    }catch(const std::invalid_argument&){}
    try{
        (void)sorted_subset_sums({max, 1});
        throw std::runtime_error("overflowing weight sum accepted");
    }catch(const std::overflow_error&){}
}
