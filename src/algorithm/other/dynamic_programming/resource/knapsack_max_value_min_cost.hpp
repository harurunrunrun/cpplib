#ifndef CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_RESOURCE_KNAPSACK_MAX_VALUE_MIN_COST_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_RESOURCE_KNAPSACK_MAX_VALUE_MIN_COST_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <numeric>
#include <type_traits>
#include <stdexcept>
#include <utility>
#include <vector>

struct KnapsackItem {
    int cost;
    int value;
};

struct KnapsackOptimum {
    int minimum_cost;
    int maximum_value;
};

inline KnapsackOptimum knapsack_max_value_min_cost(
    int capacity,
    const std::vector<KnapsackItem>& items
){
    if(capacity < 0)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: negative capacity (knapsack_max_value_min_cost)."
        );
    }
    constexpr long long value_limit = std::numeric_limits<int>::max();
    const auto capacity_limit = static_cast<long long>(capacity) + 1;
    long long free_value = 0, paid_value = 0, total_cost = 0;
    int cost_gcd = 0;
    for(const auto& item: items){
        if(item.cost < 0 || item.value < 0)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: negative item cost or value "
                "(knapsack_max_value_min_cost)."
            );
        }
        if(item.cost > capacity || item.value == 0) continue;
        if(item.cost == 0){
            free_value = std::min(value_limit + 1, free_value + item.value);
        }else{
            paid_value = std::min(value_limit + 1, paid_value + item.value);
            total_cost = std::min(capacity_limit, total_cost + item.cost);
            cost_gcd = std::gcd(cost_gcd, item.cost);
        }
    }
    const auto make_result = [&](int cost, long long value){
        if(value > value_limit - free_value)[[unlikely]]{
            throw std::overflow_error("knapsack value exceeds int range");
        }
        return KnapsackOptimum{cost, static_cast<int>(value + free_value)};
    };
    if(total_cost <= capacity) return make_result(static_cast<int>(total_cost), paid_value);
    if(free_value > value_limit) return make_result(0, 0);

    const int limit = capacity / cost_gcd;
    const auto eligible = [capacity](const KnapsackItem& item){
        return item.cost > 0 && item.cost <= capacity && item.value > 0;
    };

    if(paid_value < limit){
        // Track the cheapest cost for each exact value when this axis is smaller.
        const int value_count = static_cast<int>(paid_value);
        const unsigned unreachable = static_cast<unsigned>(limit) + 1;
        std::vector<unsigned> minimum_cost(static_cast<std::size_t>(value_count) + 1, unreachable);
        minimum_cost[0] = 0;
        int end = 0;
        for(const auto& item: items){
            if(!eligible(item)) continue;
            const auto weight = static_cast<unsigned>(item.cost / cost_gcd);
            const auto previous_limit = static_cast<unsigned>(limit) - weight;
            for(int value = end; value >= 0; --value){
                const auto previous = minimum_cost[value];
                if(previous > previous_limit) continue;
                auto& next = minimum_cost[value + item.value];
                next = std::min(next, previous + weight);
            }
            end += item.value;
        }
        while(minimum_cost[end] == unreachable) --end;
        return make_result(static_cast<int>(minimum_cost[end]) * cost_gcd, end);
    }

    const auto solve_by_cost = [&]<class Value>(){
        std::vector<Value> best(static_cast<std::size_t>(limit) + 1);
        int end = 0;
        for(const auto& item: items){
            if(!eligible(item)) continue;
            const int weight = item.cost / cost_gcd;
            const int next_end = end + std::min(weight, limit - end);
            const auto value_with_item = [&](int cost){
                const Value candidate = best[cost - weight] + item.value;
                if constexpr(std::is_same_v<Value, long long>){
                    if(candidate > value_limit - free_value)[[unlikely]]{
                        throw std::overflow_error("knapsack value exceeds int range");
                    }
                }
                return candidate;
            };
            if(end < next_end){
                const int first_new_with_item = std::max(end + 1, weight);
                for(int cost = next_end; cost >= first_new_with_item; --cost){
                    best[cost] = std::max(best[end], value_with_item(cost));
                }
                std::fill(best.begin() + end + 1, best.begin() + first_new_with_item, best[end]);
            }
            for(int cost = end; cost >= weight; --cost){
                best[cost] = std::max(best[cost], value_with_item(cost));
            }
            end = next_end;
        }
        const auto minimum = std::lower_bound(best.begin(), best.begin() + end + 1, best[end]);
        const int best_cost = static_cast<int>(minimum - best.begin()) * cost_gcd;
        return make_result(best_cost, best[end]);
    };
    if(paid_value <= value_limit - free_value) return solve_by_cost.template operator()<int>();
    return solve_by_cost.template operator()<long long>();
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_RESOURCE_KNAPSACK_MAX_VALUE_MIN_COST_HPP_INCLUDED
