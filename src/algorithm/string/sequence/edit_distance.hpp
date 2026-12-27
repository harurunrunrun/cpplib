#ifndef CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_EDIT_DISTANCE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_EDIT_DISTANCE_HPP_INCLUDED

#include <algorithm>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include "longest_common_subsequence.hpp"
#include "myers_edit_distance.hpp"

template<class Sequence>
int edit_distance(
    const Sequence& a,
    const Sequence& b,
    int insert_cost = 1,
    int erase_cost = 1,
    int replace_cost = 1
){
    const int n = static_cast<int>(a.size());
    const int m = static_cast<int>(b.size());
    if constexpr(std::is_same_v<Sequence, std::string> || std::is_same_v<Sequence, std::string_view>){
        if(insert_cost >= 0 && erase_cost >= 0 && replace_cost >= 0){
            if(replace_cost == 0){
                return n < m ? (m - n) * insert_cost : (n - m) * erase_cost;
            }
            if(std::min(n, m) >= 4 && static_cast<long long>(n) * m >= 256){
                if(insert_cost == erase_cost && erase_cost == replace_cost){
                    return static_cast<int>(myers_bit_parallel_edit_distance(a, b)) * insert_cost;
                }
                // If deletion plus insertion is no more expensive than a
                // substitution, an optimal alignment can keep an LCS.
                if(replace_cost >= insert_cost && replace_cost - insert_cost >= erase_cost){
                    const int kept = static_cast<int>(longest_common_subsequence_length_bytes(a, b));
                    return (n - kept) * erase_cost + (m - kept) * insert_cost;
                }
            }
        }
    }
    std::vector<int> dp(m + 1), next(m + 1);
    for(int j = 0; j <= m; j++) dp[j] = j * insert_cost;
    for(int i = 0; i < n; i++){
        next[0] = (i + 1) * erase_cost;
        for(int j = 0; j < m; j++){
            int best = std::min(dp[j + 1] + erase_cost, next[j] + insert_cost);
            best = std::min(best, dp[j] + (a[i] == b[j] ? 0 : replace_cost));
            next[j + 1] = best;
        }
        dp.swap(next);
    }
    return dp[m];
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_EDIT_DISTANCE_HPP_INCLUDED
