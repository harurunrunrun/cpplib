#ifndef CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_ASSIGNMENT_SUBSET_COUNT_PERFECT_ASSIGNMENTS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_ASSIGNMENT_SUBSET_COUNT_PERFECT_ASSIGNMENTS_HPP_INCLUDED

#include <array>
#include <bit>
#include <limits>
#include <stdexcept>
#include <vector>

inline long long count_perfect_assignments(
    const std::vector<std::vector<int>>& preferences
){
    if(preferences.size() >= 31)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: too many students (count_perfect_assignments)."
        );
    }
    const int n = static_cast<int>(preferences.size());
    std::array<unsigned int, 30> allowed;
    for(int student = 0; student < n; ++student){
        const auto& row = preferences[student];
        if(row.size() != preferences.size())[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: non-square preferences "
                "(count_perfect_assignments)."
            );
        }
        unsigned int topics = 0;
        for(int topic = 0; topic < n; ++topic){
            const int value = row[topic];
            if(value != 0 && value != 1)[[unlikely]]{
                throw std::runtime_error(
                    "library assertion fault: nonbinary preference "
                    "(count_perfect_assignments)."
                );
            }
            topics |= static_cast<unsigned int>(value) << topic;
        }
        allowed[student] = topics;
    }
    if(n == 1) return allowed[0];
    const unsigned int full = (1U << n) - 1;
    std::vector<long long> dp(full + 1);
    dp[0] = 1;
    for(unsigned int mask = 0; mask < full; ++mask){
        const long long ways = dp[mask];
        if(ways == 0) continue;
        unsigned int available = allowed[std::popcount(mask)] & ~mask;
        while(available != 0){
            const unsigned int bit = available & -available;
            available &= available - 1;
            auto& destination = dp[mask | bit];
            if(destination > std::numeric_limits<long long>::max() - ways)[[unlikely]]{
                throw std::overflow_error(
                    "library assertion fault: result overflow (count_perfect_assignments)."
                );
            }
            destination += ways;
        }
    }
    return dp.back();
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_ASSIGNMENT_SUBSET_COUNT_PERFECT_ASSIGNMENTS_HPP_INCLUDED
