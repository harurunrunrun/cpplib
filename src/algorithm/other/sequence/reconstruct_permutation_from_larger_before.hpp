#ifndef CPPLIB_SRC_ALGORITHM_OTHER_SEQUENCE_RECONSTRUCT_PERMUTATION_FROM_LARGER_BEFORE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_SEQUENCE_RECONSTRUCT_PERMUTATION_FROM_LARGER_BEFORE_HPP_INCLUDED

#include "../../../structure/array/static_or_vector.hpp"

#include <bit>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

namespace permutation_reconstruction_detail{

// Fenwick counts for the initially full set of positions [0, size).
class RemainingPositions{
    std::vector<unsigned int> counts;
    std::size_t top_step;

public:
    explicit RemainingPositions(std::size_t size):
        counts(size + 1), top_step(std::bit_floor(size)){
        for(std::size_t i = 1; i <= size; ++i){
            counts[i] = static_cast<unsigned int>(i & -i);
        }
    }

    // Precondition: rank is zero-based and smaller than the remaining count.
    int take(unsigned int rank){
        std::size_t skipped = 0;
        for(std::size_t step = top_step; step != 0; step >>= 1){
            const std::size_t next = skipped + step;
            if(next >= counts.size()) continue;
            if(counts[next] <= rank){
                rank -= counts[next];
                skipped = next;
            }else{
                // This block contains the selected position. Removing it now
                // leaves every smaller block examined later unchanged.
                --counts[next];
            }
        }
        return static_cast<int>(skipped);
    }
};

} // namespace permutation_reconstruction_detail

template<int MAX_SIZE = -1>
std::vector<int> reconstruct_permutation_from_larger_before(
    const std::vector<unsigned int>& larger_before
){
    const int size = cpplib_detail::checked_int_size(larger_before.size());
    if(MAX_SIZE >= 0 && size > MAX_SIZE)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: size exceeds MAX_SIZE "
            "(reconstruct_permutation_from_larger_before)."
        );
    }
    if(size == 0) return {};
    if(size == std::numeric_limits<int>::max())[[unlikely]]{
        throw std::runtime_error("library assertion fault: range violation (insert).");
    }
    permutation_reconstruction_detail::RemainingPositions available(larger_before.size());
    std::vector<int> answer(larger_before.size());
    for(int index = size - 1; index >= 0; --index){
        const auto larger = larger_before[static_cast<std::size_t>(index)];
        if(larger > static_cast<unsigned int>(index))[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: invalid inversion sequence "
                "(reconstruct_permutation_from_larger_before)."
            );
        }
        const auto rank = static_cast<unsigned int>(index) - larger;
        answer[static_cast<std::size_t>(index)] = available.take(rank) + 1;
    }
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_SEQUENCE_RECONSTRUCT_PERMUTATION_FROM_LARGER_BEFORE_HPP_INCLUDED
