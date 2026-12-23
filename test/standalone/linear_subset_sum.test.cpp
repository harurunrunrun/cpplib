// competitive-verifier: STANDALONE

#include <limits>
#include <numeric>
#include <stdexcept>
#include <vector>

#include "../../src/algorithm/other/dynamic_programming/resource/linear_subset_sum.hpp"

namespace{

void check(const std::vector<int>& weights){
    const int n = static_cast<int>(weights.size());
    const int sum = std::accumulate(weights.begin(), weights.end(), 0);
    std::vector<int> expected(sum + 1, n + 1);
    expected[0] = 0;
    for(int i = 0; i < n; ++i){
        for(int s = sum; s >= weights[i]; --s){
            if(expected[s] == n + 1 && expected[s - weights[i]] != n + 1){
                expected[s] = i + 1;
            }
        }
    }
    if(linear_subset_sum(weights) != expected){
        throw std::runtime_error("earliest prefix differs from 0/1 DP");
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
    check({1, 2, 4, 8, 16, 32, 64, 128, 256, 512});

    // An odd weight after many twos creates one long progression of odd sums.
    constexpr int count = 50000;
    weights.assign(count, 2);
    weights.push_back(1);
    const auto first = linear_subset_sum(weights);
    for(int i = 0; i <= count; ++i){
        if(first.at(2 * i) != i || first.at(2 * i + 1) != count + 1){
            throw std::runtime_error("incorrect long progression");
        }
    }

    try{
        (void)linear_subset_sum({4, -1});
        throw std::runtime_error("negative weight accepted");
    }catch(const std::invalid_argument&){}
    try{
        (void)linear_subset_sum({std::numeric_limits<int>::max(), 1});
        throw std::runtime_error("overflowing weight sum accepted");
    }catch(const std::overflow_error&){}
}
