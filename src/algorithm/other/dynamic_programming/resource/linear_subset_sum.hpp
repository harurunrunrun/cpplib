#ifndef CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_RESOURCE_LINEAR_SUBSET_SUM_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_RESOURCE_LINEAR_SUBSET_SUM_HPP_INCLUDED

#include <cstddef>
#include <initializer_list>
#include <limits>
#include <stdexcept>
#include <vector>

// first[s] is the shortest prefix realizing s, or n + 1 if none exists.
[[nodiscard]] inline std::vector<int> linear_subset_sum(const std::vector<int>& weights){
    constexpr int limit = std::numeric_limits<int>::max();
    if(weights.size() >= static_cast<std::size_t>(limit))[[unlikely]]{
        throw std::length_error("too many weights (linear_subset_sum)");
    }
    const int n = static_cast<int>(weights.size());
    int total = 0;
    for(int weight: weights){
        if(weight < 0)[[unlikely]]{
            throw std::invalid_argument("negative weight (linear_subset_sum)");
        }
        if(weight > limit - total)[[unlikely]]{
            throw std::overflow_error("weight sum exceeds int range (linear_subset_sum)");
        }
        total += weight;
    }

    std::vector<int> first(static_cast<std::size_t>(total) + 1, n + 1);
    first[0] = 0;
    if(total == 0) return first;

    int start = 0;
    while(weights[start] == 0) ++start;
    const int initial = weights[start];
    first[initial] = start + 1;
    std::vector<int> previous{initial}, current;
    // A candidate can exceed the total even when all reachable sums fit in int.
    long long step = initial, prefix = initial;
    for(int i = start + 1; i < n; ++i){
        const int weight = weights[i];
        if(weight == 0) continue;
        prefix += weight;
        current.clear();
        for(int p: previous){
            // A run starts one step past a previous discovery, or at its complement.
            for(long long x: {p + step, prefix - p}){
                while(weight <= x && x <= prefix && first[x] == n + 1
                      && first[x - weight] <= i){
                    first[x] = i + 1;
                    current.push_back(static_cast<int>(x));
                    x += step;
                }
            }
        }
        previous.swap(current);
        step = weight;
    }
    return first;
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_RESOURCE_LINEAR_SUBSET_SUM_HPP_INCLUDED
