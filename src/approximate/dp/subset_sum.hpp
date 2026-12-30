#ifndef CPPLIB_SRC_APPROXIMATE_DP_SUBSET_SUM_HPP_INCLUDED
#define CPPLIB_SRC_APPROXIMATE_DP_SUBSET_SUM_HPP_INCLUDED

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <stdexcept>
#include <type_traits>
#include <vector>

#include "knapsack.hpp"

namespace approximate::dp {

struct SubsetSumResult {
    std::vector<std::size_t> selected_indices;
    std::uint64_t sum = 0;
};

namespace detail {

struct SubsetTrace {
    std::size_t parent = 0;
    std::size_t item = 0;
};

struct SubsetState {
    std::uint64_t sum = 0;
    std::size_t trace = 0;
};

template<class Integer, class Capacity>
[[nodiscard]] std::pair<std::vector<std::uint64_t>, std::uint64_t> normalize_subset_sum(
    const std::vector<Integer>& values,
    Capacity capacity
){
    static_assert(std::is_integral_v<Integer> && !std::is_same_v<Integer, bool>);
    static_assert(std::is_integral_v<Capacity> && !std::is_same_v<Capacity, bool>);
    const std::uint64_t normalized_capacity = nonnegative_integer(
        capacity,
        "capacity must be nonnegative"
    );
    std::vector<std::uint64_t> normalized;
    normalized.reserve(values.size());
    for(const Integer value : values){
        normalized.push_back(nonnegative_integer(value, "subset values must be nonnegative"));
    }
    return {std::move(normalized), normalized_capacity};
}

[[nodiscard]] inline SubsetSumResult recover_subset_sum(
    const SubsetState& state,
    const std::vector<SubsetTrace>& traces
){
    SubsetSumResult result;
    result.sum = state.sum;
    std::size_t trace = state.trace;
    while(trace != 0){
        result.selected_indices.push_back(traces[trace].item);
        trace = traces[trace].parent;
    }
    std::reverse(result.selected_indices.begin(), result.selected_indices.end());
    return result;
}

template<bool Trim>
[[nodiscard]] SubsetSumResult subset_sum_merge_dp(
    const std::vector<std::uint64_t>& values,
    std::uint64_t capacity,
    long double delta = 0.0L
){
    std::vector<SubsetTrace> traces(1);
    std::vector<SubsetState> states{{0, 0}}, next;
    const auto keep = [delta](std::uint64_t last, std::uint64_t candidate){
        if constexpr(!Trim) return true;
        return static_cast<long double>(candidate) >
               static_cast<long double>(last) * (1.0L + delta);
    };
    for(std::size_t item = 0; item < values.size(); ++item){
        if constexpr(!Trim){
            // Ties keep the earlier trace. Trimming can still remove this sum.
            if(states.back().sum == capacity) break;
        }
        const std::uint64_t value = values[item];
        if(value == 0 || value > capacity) continue;
        next.clear();
        if(next.capacity() < states.size()) next.reserve(states.size() * 2);
        next.push_back(states.front());
        std::size_t plain = 1;
        std::size_t shifted = 0;
        std::uint64_t last = 0;
        while(shifted < states.size() && states[shifted].sum <= capacity - value){
            const std::uint64_t sum = states[shifted].sum + value;
            if(plain < states.size() && states[plain].sum <= sum){
                const auto state = states[plain++];
                if(state.sum == sum) ++shifted;
                if(!keep(last, state.sum)) continue;
                next.push_back(state);
                last = state.sum;
            }else{
                const auto parent = states[shifted++].trace;
                if(!keep(last, sum)) continue;
                traces.push_back({parent, item});
                next.push_back({sum, traces.size() - 1});
                last = sum;
            }
        }
        // Once the first remaining state survives, the rest are already spaced.
        while(plain < states.size() && !keep(last, states[plain].sum)) ++plain;
        next.insert(next.end(), states.begin() + plain, states.end());
        states.swap(next);
    }
    return recover_subset_sum(states.back(), traces);
}

}  // namespace detail

template<class Integer, class Capacity>
[[nodiscard]] SubsetSumResult sparse_subset_sum(
    const std::vector<Integer>& values,
    Capacity capacity
){
    auto [normalized, normalized_capacity] = detail::normalize_subset_sum(values, capacity);
    // The best attainable sum is a multiple of the common divisor.
    std::uint64_t divisor = 0;
    __uint128_t total = 0;
    for(const auto value : normalized){
        if(value > normalized_capacity) continue;
        if(divisor != 1) divisor = std::gcd(divisor, value);
        total += value;
        if(total > normalized_capacity && divisor == 1) break;
    }
    if(total <= normalized_capacity){
        SubsetSumResult result;
        for(std::size_t i = 0; i < normalized.size(); ++i){
            if(normalized[i] != 0 && normalized[i] <= normalized_capacity){
                result.selected_indices.push_back(i);
            }
        }
        result.sum = static_cast<std::uint64_t>(total);
        return result;
    }
    normalized_capacity -= normalized_capacity % divisor;
    return detail::subset_sum_merge_dp<false>(normalized, normalized_capacity);
}

template<class Integer, class Capacity>
[[nodiscard]] SubsetSumResult subset_sum_trimming_fptas(
    const std::vector<Integer>& values,
    Capacity capacity,
    long double epsilon
){
    if(!std::isfinite(epsilon) || !(epsilon > 0.0L && epsilon < 1.0L)){
        throw std::invalid_argument("epsilon must be finite and in (0, 1)");
    }
    auto [normalized, normalized_capacity] = detail::normalize_subset_sum(values, capacity);
    if(normalized.empty()) return {};
    const long double delta = epsilon /
        (2.0L * static_cast<long double>(normalized.size()));
    return detail::subset_sum_merge_dp<true>(normalized, normalized_capacity, delta);
}

}  // namespace approximate::dp

#endif  // CPPLIB_SRC_APPROXIMATE_DP_SUBSET_SUM_HPP_INCLUDED
