#ifndef CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_RESOURCE_MINIMUM_EXACT_WEIGHT_COST_WITH_ITEM_LIMIT_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_RESOURCE_MINIMUM_EXACT_WEIGHT_COST_WITH_ITEM_LIMIT_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

inline long long minimum_exact_weight_cost_with_item_limit(
    int target_weight,
    int maximum_item_count,
    const std::vector<long long>& cost_by_weight
){
    if(target_weight < 0 || maximum_item_count < 0)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: negative target or item limit "
            "(minimum_exact_weight_cost_with_item_limit)."
        );
    }
    if(cost_by_weight.size() >
       static_cast<std::size_t>(std::numeric_limits<int>::max()))[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: cost table is too large "
            "(minimum_exact_weight_cost_with_item_limit)."
        );
    }
    for(long long cost: cost_by_weight){
        if(cost < -1)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: invalid item cost "
                "(minimum_exact_weight_cost_with_item_limit)."
            );
        }
    }
    if(target_weight == 0) return 0;
    if(maximum_item_count == 0) return -1;
    const auto target = static_cast<std::size_t>(target_weight);
    if(maximum_item_count == 1 || target_weight == 1){
        return target <= cost_by_weight.size() ? cost_by_weight[target - 1] : -1;
    }
    std::vector<std::size_t> weights;
    weights.reserve(std::min(target, cost_by_weight.size()));
    for(std::size_t w = 1; w <= std::min(target, cost_by_weight.size()); ++w){
        if(cost_by_weight[w - 1] >= 0) weights.push_back(w);
    }
    if(weights.empty()) return -1;
    const auto limit = static_cast<std::size_t>(maximum_item_count);
    if(limit <= (target - 1) / weights.back()) return -1;

    // Leave room for adding two unreachable states in the doubling step.
    constexpr __int128 infinity = static_cast<__int128>(1) << 125;
    std::vector<__int128> dp(target + 1, infinity);
    dp[0] = 0;
    const auto extend = [&](std::size_t total){
        for(const auto w: weights){
            if(w > total) break;
            dp[total] = std::min(dp[total], dp[total - w] + cost_by_weight[w - 1]);
        }
    };
    if(limit >= target / weights.front()){
        // The target cannot accommodate more than 'limit' items.
        for(std::size_t total = weights.front(); total <= target; ++total) extend(total);
    }else{
        for(const auto w: weights) dp[w] = cost_by_weight[w - 1];
        // dp[t] is the minimum cost with at most count items. Descending
        // totals keep the smaller entries at their previous count limit.
        const auto add_one = [&](){
            for(std::size_t t = target; t > 0; --t) extend(t);
        };
        const auto solve = [&](auto&& self, std::size_t count) -> void{
            if(count <= target / weights.size()){
                // For sparse tables, individual steps can be cheaper than squaring.
                for(std::size_t i = 1; i < count; ++i) add_one();
                return;
            }
            self(self, count / 2);
            // Split up to 2k items into two groups of at most k each.
            // The empty group is already represented by dp[t].
            for(std::size_t t = target; t > 0; --t){
                for(std::size_t w = 1; w <= t / 2; ++w){
                    dp[t] = std::min(dp[t], dp[w] + dp[t - w]);
                }
            }
            if(count % 2 != 0) add_one();
        };
        solve(solve, limit);
    }
    const __int128 answer = dp[target];
    if(answer == infinity) return -1;
    if(answer > std::numeric_limits<long long>::max())[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: result overflow "
            "(minimum_exact_weight_cost_with_item_limit)."
        );
    }
    return static_cast<long long>(answer);
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_RESOURCE_MINIMUM_EXACT_WEIGHT_COST_WITH_ITEM_LIMIT_HPP_INCLUDED
