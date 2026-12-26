#ifndef CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_COUNT_NONDECREASING_DIGIT_SUM_PARTITIONS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_COUNT_NONDECREASING_DIGIT_SUM_PARTITIONS_HPP_INCLUDED

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

inline unsigned long long count_nondecreasing_digit_sum_partitions(
    const std::string& digits
){
    if(digits.size() > static_cast<std::size_t>(
        std::numeric_limits<int>::max() / 9
    ))[[unlikely]]{
        throw std::length_error(
            "count_nondecreasing_digit_sum_partitions input is too long"
        );
    }
    const int n = static_cast<int>(digits.size());
    if(n == 0) return 1;
    for(char digit: digits){
        if(digit < '0' || digit > '9')[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: nondigit character "
                "(count_nondecreasing_digit_sum_partitions)."
            );
        }
    }
    using wide_type = __uint128_t;
    constexpr wide_type overflow =
        static_cast<wide_type>(std::numeric_limits<unsigned long long>::max()) + 1;
    const auto saturated_add = [overflow](wide_type lhs, wide_type rhs){
        return lhs >= overflow - rhs ? overflow : lhs + rhs;
    };
    std::vector<int> prefix(n + 1);
    for(int i = 0; i < n; ++i){
        prefix[i + 1] = prefix[i] + (digits[i] - '0');
    }

    // dp[end][begin] counts partitions ending in [begin, end).
    std::vector<std::vector<wide_type>> dp(n + 1);
    for(int end = 1; end <= n; ++end) dp[end].reserve(end);
    for(int cut = 0; cut < n; ++cut){
        int begin = cut;
        wide_type ways = cut == 0 ? 1 : 0;
        for(int end = cut + 1; end <= n; ++end){
            const int sum = prefix[end] - prefix[cut];
            // As end advances, the valid previous starts form a growing suffix.
            while(begin > 0 && prefix[cut] - prefix[begin - 1] <= sum){
                --begin;
                ways = saturated_add(ways, dp[cut][begin]);
            }
            dp[end].push_back(ways);
        }
    }
    wide_type answer = 0;
    for(const auto ways: dp.back()) answer = saturated_add(answer, ways);
    if(answer == overflow)[[unlikely]]{
        throw std::overflow_error(
            "library assertion fault: result overflow "
            "(count_nondecreasing_digit_sum_partitions)."
        );
    }
    return static_cast<unsigned long long>(answer);
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_COUNT_NONDECREASING_DIGIT_SUM_PARTITIONS_HPP_INCLUDED
