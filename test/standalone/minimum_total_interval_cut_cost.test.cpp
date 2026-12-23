// competitive-verifier: STANDALONE

#include <algorithm>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

#include "../../src/algorithm/other/dynamic_programming/interval_partition/minimum_total_interval_cut_cost.hpp"

namespace {
long long reference(long long length, const std::vector<long long>& cuts){
    std::vector<long long> positions{0};
    positions.insert(positions.end(), cuts.begin(), cuts.end());
    positions.push_back(length);
    const auto n = positions.size();
    std::vector<std::vector<long long>> dp(n, std::vector<long long>(n));
    for(std::size_t span = 2; span < n; ++span){
        for(std::size_t i = 0; i + span < n; ++i){
            const auto j = i + span;
            long long best = std::numeric_limits<long long>::max();
            for(std::size_t k = i + 1; k < j; ++k){
                best = std::min(best, dp[i][k] + dp[k][j]);
            }
            dp[i][j] = best + positions[j] - positions[i];
        }
    }
    return dp.front().back();
}

bool regressions(){
    for(int length = 1; length <= 13; ++length){
        for(int mask = 0; mask < (1 << (length - 1)); ++mask){
            std::vector<long long> cuts;
            for(int i = 1; i < length; ++i){
                if(mask & (1 << (i - 1))) cuts.push_back(i);
            }
            if(minimum_total_interval_cut_cost(length, cuts) != reference(length, cuts)){
                return false;
            }
        }
    }
    constexpr auto limit = std::numeric_limits<long long>::max();
    if(minimum_total_interval_cut_cost(limit, {1}) != limit) return false;
    if(minimum_total_interval_cut_cost(limit - 2, {1, 2}) != limit) return false;
    try{
        (void)minimum_total_interval_cut_cost(limit, {1, 2});
        return false;
    }catch(const std::overflow_error&){}
    auto rejected = [](long long length, const std::vector<long long>& cuts){
        try{
            (void)minimum_total_interval_cut_cost(length, cuts);
        }catch(const std::runtime_error&){
            return true;
        }
        return false;
    };
    if(!rejected(0, {}) || !rejected(7, {3, 2}) || !rejected(7, {2, 2}) ||
       !rejected(7, {0}) || !rejected(7, {7})) return false;

    // The complete binary tree on 2^16 unit intervals has every leaf at depth 16.
    constexpr int n = 1 << 16;
    std::vector<long long> cuts;
    for(int i = 1; i < n; ++i) cuts.push_back(i);
    return minimum_total_interval_cut_cost(n, cuts) == 16LL * n;
}
}  // namespace

int main(){
    if(!regressions()) return 1;
    long long interval_length;
    int cut_count;
    while(std::cin >> interval_length >> cut_count){
        std::vector<long long> cut_positions(
            static_cast<std::size_t>(cut_count)
        );
        for(auto& position: cut_positions){
            std::cin >> position;
        }
        std::cout << minimum_total_interval_cut_cost(
            interval_length, cut_positions
        ) << '\n';
    }
}
