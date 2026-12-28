#ifndef CPPLIB_SRC_ALGORITHM_OTHER_SEQUENCE_COUNT_UNDOMINATED_RANK_TRIPLES_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_SEQUENCE_COUNT_UNDOMINATED_RANK_TRIPLES_HPP_INCLUDED

#include "../../../structure/array/static_or_vector.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <vector>

template<int MAX_SIZE = -1>
int count_undominated_rank_triples(
    const std::vector<std::array<int, 3>>& ranks
){
    const int size = cpplib_detail::checked_int_size(ranks.size());
    static_assert(MAX_SIZE == -1 || MAX_SIZE > 0);
    std::vector<std::array<int, 3>> ordered(ranks.size(), {-1, 0, 0});
    bool duplicate = false;
    for(const auto& rank: ranks){
        for(int value: rank){
            if(value < 0 || size <= value)[[unlikely]]{
                throw std::runtime_error(
                    "library assertion fault: rank out of range "
                    "(count_undominated_rank_triples)."
                );
            }
        }
        auto& slot = ordered[static_cast<std::size_t>(rank[0])];
        if(slot[0] != -1) duplicate = true;
        slot = rank;
    }
    if(duplicate)[[unlikely]]{
        // Preserve the previous lexicographic order even for tied first ranks.
        ordered = ranks;
        std::sort(ordered.begin(), ordered.end());
    }
    if(MAX_SIZE >= 0 && size > MAX_SIZE)[[unlikely]]{
        throw std::runtime_error("library assertion fault: range violation (constructor).");
    }

    // Zero-based Fenwick tree of minima, indexed by the second rank.
    auto minimum = std::make_unique<cpplib_detail::StaticOrVector<int, MAX_SIZE>>(ranks.size());
    minimum->fill(size);
    int answer = 0;
    for(const auto& rank: ordered){
        const auto second = static_cast<std::size_t>(rank[1]);
        std::size_t end = second;
        while(end > 0 && (*minimum)[end - 1] >= rank[2]) end &= end - 1;
        // A dominating point also dominates every point this one could exclude.
        if(end != 0) continue;
        ++answer;
        for(std::size_t i = second; i < ranks.size(); i |= i + 1){
            if((*minimum)[i] <= rank[2]) break;
            (*minimum)[i] = rank[2];
        }
    }
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_SEQUENCE_COUNT_UNDOMINATED_RANK_TRIPLES_HPP_INCLUDED
