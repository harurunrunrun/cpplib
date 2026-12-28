#ifndef CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_INTERVAL_PARTITION_MAXIMUM_TIME_WEIGHTED_ENDPOINT_REMOVAL_SCORE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_INTERVAL_PARTITION_MAXIMUM_TIME_WEIGHTED_ENDPOINT_REMOVAL_SCORE_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

inline long long maximum_time_weighted_endpoint_removal_score(
    const std::vector<long long>& values
){
    if(values.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: sequence is too large "
            "(maximum_time_weighted_endpoint_removal_score)."
        );
    }
    const int n = static_cast<int>(values.size());
    if(n == 0) return 0;
    if(n == 1) return values.front();
    auto checked_score = [](long long multiplier, long long value, long long suffix){
        const __int128 result =
            static_cast<__int128>(multiplier) * value + suffix;
        if(result < std::numeric_limits<long long>::min() ||
           result > std::numeric_limits<long long>::max())[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: score overflow "
                "(maximum_time_weighted_endpoint_removal_score)."
            );
        }
        return static_cast<long long>(result);
    };
    std::vector<long long> dp(static_cast<std::size_t>(n));
    // Every intermediate score is bounded in absolute value by n * sum(|x|).
    // Widen before negation so even LLONG_MIN can be handled.
    __int128 bound = 0;
    for(int left = 0; left < n; ++left){
        dp[left] = checked_score(n, values[left], 0);
        const __int128 weighted = dp[left];
        bound += weighted < 0 ? -weighted : weighted;
    }

    const auto solve = [&](auto score){
        for(int day = n - 1; day > 0; --day){
            const int offset = n - day;
            for(int left = 0; left < day; ++left){
                dp[left] = std::max(
                    score(day, values[left], dp[left + 1]),
                    score(day, values[left + offset], dp[left])
                );
            }
        }
        return dp.front();
    };
    if(bound <= std::numeric_limits<long long>::max()){
        return solve([](long long day, long long value, long long suffix){
            return day * value + suffix;
        });
    }
    return solve(checked_score);
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_INTERVAL_PARTITION_MAXIMUM_TIME_WEIGHTED_ENDPOINT_REMOVAL_SCORE_HPP_INCLUDED
