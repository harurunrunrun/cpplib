#ifndef CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_SHORTEST_UNCOMMON_SUBSEQUENCE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_SHORTEST_UNCOMMON_SUBSEQUENCE_HPP_INCLUDED

#include <algorithm>
#include <vector>

template<class SourceSequence, class ForbiddenSequence>
int shortest_uncommon_subsequence_length(
    const SourceSequence& source,
    const ForbiddenSequence& forbidden
){
    const int n = static_cast<int>(source.size());
    const int m = static_cast<int>(forbidden.size());
    if(n == 0) return -1;
    if(m == 0) return 1;
    if(n <= m){
        // If the entire source matches, every subsequence matches too.
        int matched = 0;
        for(int j = 0; j < m; ++j){
            if(source[matched] == forbidden[j]){
                if(++matched == n) return -1;
            }
        }
        if(matched == 0) return 1;
    }

    const unsigned infinity = static_cast<unsigned>(n) + 1;
    std::vector<unsigned> dp(m, infinity);
    for(int i = n - 1; i >= 0; --i){
        unsigned diagonal = i == n - 1 ? infinity : 1;
        unsigned take = 1;
        for(int j = m - 1; j >= 0; --j){
            // Taking source[i] uses the first matching position at or after j.
            // Keep its cost until a closer match appears.
            if(source[i] == forbidden[j]){
                // Even infinity + 1 fits in unsigned and loses to dp[j].
                take = diagonal + 1;
            }
            diagonal = dp[j];
            dp[j] = std::min(diagonal, take);
        }
        if(dp[0] == 1) return 1;
    }
    return dp[0] < infinity ? static_cast<int>(dp[0]) : -1;
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_SHORTEST_UNCOMMON_SUBSEQUENCE_HPP_INCLUDED
