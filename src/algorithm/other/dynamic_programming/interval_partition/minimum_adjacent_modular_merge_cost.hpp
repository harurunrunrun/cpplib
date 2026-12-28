#ifndef CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_INTERVAL_PARTITION_MINIMUM_ADJACENT_MODULAR_MERGE_COST_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_INTERVAL_PARTITION_MINIMUM_ADJACENT_MODULAR_MERGE_COST_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

inline long long minimum_adjacent_modular_merge_cost(
    const std::vector<long long>& values,
    long long modulus
){
    if(modulus <= 0)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: nonpositive modulus "
            "(minimum_adjacent_modular_merge_cost)."
        );
    }
    if(values.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: sequence is too large "
            "(minimum_adjacent_modular_merge_cost)."
        );
    }
    if(values.empty()) return 0;
    constexpr long long limit = std::numeric_limits<long long>::max();
    const auto overflow = []{
        throw std::runtime_error(
            "library assertion fault: result overflow "
            "(minimum_adjacent_modular_merge_cost)."
        );
    };
    // Zero can be merged into a neighbor at no cost and changes no residue.
    std::vector<long long> prefix;
    prefix.reserve(values.size() + 1);
    prefix.push_back(0);
    bool wrapped = false;
    __int128 pair_sum = 0;
    for(long long value: values){
        if(value < 0 || value >= modulus)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: residue out of range "
                "(minimum_adjacent_modular_merge_cost)."
            );
        }
        if(value == 0) continue;
        const long long previous = prefix.back();
        if(previous >= modulus - value){
            wrapped = true;
            prefix.push_back(previous - (modulus - value));
        }else{
            if(!wrapped) pair_sum += static_cast<__int128>(previous) * value;
            prefix.push_back(previous + value);
        }
    }
    // Without a wrap, every pair contributes its product exactly once.
    if(!wrapped){
        if(pair_sum >= limit) overflow();
        return static_cast<long long>(pair_sum);
    }

    const std::size_t n = prefix.size() - 1;
    std::vector<long long> dp;
    if(n > dp.max_size() / n) throw std::length_error("merge table too large");
    dp.resize(n * n);
    std::vector<long long> left_residue(n);
    const auto residue = [&](std::size_t left, std::size_t right){
        const long long difference = prefix[right] - prefix[left];
        return difference + (difference < 0 ? modulus : 0);
    };
    const auto solve = [&]<class Cost>(){
        for(std::size_t left = n; left-- > 0;){
            auto* row = dp.data() + left * n;
            for(std::size_t right = left + 1; right < n; ++right){
                left_residue[right] = residue(left, right);
                auto* column = dp.data() + right * n;
                Cost best = limit;
                for(std::size_t split = left + 1; split <= right; ++split){
                    const Cost candidate = static_cast<Cost>(row[split - 1])
                        + column[split]
                        + static_cast<Cost>(left_residue[split]) * residue(split, right + 1);
                    best = std::min(best, candidate);
                }
                if(best == limit)[[unlikely]] overflow();
                // Mirror the interval cost so both split ranges are contiguous.
                row[right] = column[left] = static_cast<long long>(best);
            }
        }
        return dp[n - 1];
    };
    // Each merge costs at most (modulus - 1)^2, with n - 1 merges in total.
    if(static_cast<__int128>(modulus - 1) * (modulus - 1) <=
       limit / static_cast<long long>(n - 1)){
        return solve.template operator()<long long>();
    }
    return solve.template operator()<__int128>();
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_INTERVAL_PARTITION_MINIMUM_ADJACENT_MODULAR_MERGE_COST_HPP_INCLUDED
