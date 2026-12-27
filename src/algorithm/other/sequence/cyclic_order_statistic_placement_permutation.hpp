#ifndef CPPLIB_SRC_ALGORITHM_OTHER_SEQUENCE_CYCLIC_ORDER_STATISTIC_PLACEMENT_PERMUTATION_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_SEQUENCE_CYCLIC_ORDER_STATISTIC_PLACEMENT_PERMUTATION_HPP_INCLUDED

#include <cstddef>
#include <stdexcept>
#include <vector>

#include "reconstruct_permutation_from_larger_before.hpp"

template<int MAX_SIZE = -1>
std::vector<int> cyclic_order_statistic_placement_permutation(int size){
    static_assert(MAX_SIZE == -1 || 0 < MAX_SIZE);
    if(size < 0 || (MAX_SIZE >= 0 && MAX_SIZE < size))[[unlikely]]{
        throw std::out_of_range(
            "cyclic_order_statistic_placement_permutation size is out of range"
        );
    }

    if(size == 0) return {};
    permutation_reconstruction_detail::RemainingPositions available(
        static_cast<std::size_t>(size)
    );
    std::vector<int> permutation(static_cast<std::size_t>(size));
    unsigned int rank = 0;
    for(int remaining = size; remaining > 0; --remaining){
        const int value = size - remaining + 1;
        // Reducing after the previous removal can be deferred to this step.
        // The sum is at most size + 1, which fits in unsigned int.
        rank = (rank + static_cast<unsigned int>(value))
            % static_cast<unsigned int>(remaining);
        const int position = available.take(rank);
        permutation[static_cast<std::size_t>(position)] = value;
    }
    return permutation;
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_SEQUENCE_CYCLIC_ORDER_STATISTIC_PLACEMENT_PERMUTATION_HPP_INCLUDED
