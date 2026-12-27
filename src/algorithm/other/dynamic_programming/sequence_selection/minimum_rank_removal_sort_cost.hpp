#ifndef CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_SEQUENCE_SELECTION_MINIMUM_RANK_REMOVAL_SORT_COST_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_SEQUENCE_SELECTION_MINIMUM_RANK_REMOVAL_SORT_COST_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

inline long long minimum_rank_removal_sort_cost(
    const std::vector<int>& permutation
){
    if(permutation.size() >
       static_cast<std::size_t>(std::numeric_limits<int>::max() - 2))[[unlikely]]{
        throw std::length_error(
            "library assertion fault: permutation is too long "
            "(minimum_rank_removal_sort_cost)."
        );
    }
    const int n = static_cast<int>(permutation.size());
    if(n == 0) return 0;

    std::vector<int> position(static_cast<std::size_t>(n + 1), -1);
    for(int index = 0; index < n; index++){
        const int value = permutation[static_cast<std::size_t>(index)];
        if(value < 1 ||
           value > n ||
           position[static_cast<std::size_t>(value)] != -1)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: input is not a permutation of [1, N] "
                "(minimum_rank_removal_sort_cost)."
            );
        }
        position[static_cast<std::size_t>(value)] = index;
    }

    // Sweep the left endpoint downward. Before updating cost[right],
    // it holds [left + 1, right], and cost[right - 1] holds [left, right - 1].
    std::vector<int> rank_right(position.size());
    std::vector<long long> cost(position.size());
    for(int left = n; left >= 1; --left){
        int rank_left = position[left] + 1;
        rank_right[left] = rank_left;
        cost[left] = rank_left;
        for(int right = left + 1; right <= n; ++right){
            // The newly included opposite endpoint reduces the rank by
            // one exactly when it precedes this endpoint in the permutation.
            rank_left -= position[right] < position[left];
            rank_right[right] -= position[left] < position[right];
            const __int128 length = right - left + 1;
            const __int128 best = std::min(
                cost[right] + rank_left * length,
                cost[right - 1] + rank_right[right] * length
            );
            if(best > std::numeric_limits<long long>::max())[[unlikely]]{
                throw std::overflow_error(
                    "library assertion fault: result overflow "
                    "(minimum_rank_removal_sort_cost)."
                );
            }
            cost[right] = static_cast<long long>(best);
        }
    }
    return cost[n];
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_SEQUENCE_SELECTION_MINIMUM_RANK_REMOVAL_SORT_COST_HPP_INCLUDED
