#ifndef CPPLIB_SRC_ALGORITHM_MATCHING_BIPARTITE_MAXIMUM_NONATTACKING_ROOKS_WITH_BLOCKERS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATCHING_BIPARTITE_MAXIMUM_NONATTACKING_ROOKS_WITH_BLOCKERS_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "maximum_bipartite_pair_count.hpp"

inline int maximum_nonattacking_rooks_with_blockers(
    const std::vector<std::string>& grid,
    char placeable_cell = '.',
    char blocker_cell = '#'
){
    if(placeable_cell == blocker_cell)[[unlikely]]{
        throw std::invalid_argument(
            "maximum_nonattacking_rooks_with_blockers "
            "cell symbols must be distinct"
        );
    }
    if(grid.size() > static_cast<std::size_t>(
        std::numeric_limits<int>::max()
    ))[[unlikely]]{
        throw std::length_error(
            "maximum_nonattacking_rooks_with_blockers grid is too large"
        );
    }
    const int row_count = static_cast<int>(grid.size());
    const std::size_t raw_column_count =
        grid.empty() ? 0 : grid.front().size();
    if(raw_column_count > static_cast<std::size_t>(
        std::numeric_limits<int>::max()
    ))[[unlikely]]{
        throw std::length_error(
            "maximum_nonattacking_rooks_with_blockers grid is too large"
        );
    }
    const int column_count = static_cast<int>(raw_column_count);
    for(const auto& row: grid){
        if(row.size() != raw_column_count)[[unlikely]]{
            throw std::invalid_argument(
                "maximum_nonattacking_rooks_with_blockers grid is ragged"
            );
        }
    }
    if(row_count != 0 && column_count != 0 &&
       static_cast<std::size_t>(row_count) >
           static_cast<std::size_t>(std::numeric_limits<int>::max()) /
               static_cast<std::size_t>(column_count))[[unlikely]]{
        throw std::length_error(
            "maximum_nonattacking_rooks_with_blockers grid is too large"
        );
    }

    std::size_t candidates = 0;
    for(const auto& row: grid){
        candidates += static_cast<std::size_t>(
            std::count(row.begin(), row.end(), placeable_cell)
        );
    }
    if(candidates == 0) return 0;
    if(candidates == grid.size() * raw_column_count){
        return std::min(row_count, column_count);
    }

    // Only segments containing a placeable cell need a matching vertex.
    std::vector<int> vertical_segment(raw_column_count, -1);
    std::vector<std::pair<int, int>> allowed_placements;
    allowed_placements.reserve(candidates);
    int horizontal_count = 0, vertical_count = 0;
    for(const auto& row: grid){
        int horizontal = -1;
        for(std::size_t column = 0; column < raw_column_count; ++column){
            int& vertical = vertical_segment[column];
            if(row[column] == blocker_cell){
                horizontal = vertical = -1;
            }else if(row[column] == placeable_cell){
                if(horizontal == -1) horizontal = horizontal_count++;
                if(vertical == -1) vertical = vertical_count++;
                allowed_placements.emplace_back(horizontal, vertical);
            }
        }
    }
    return maximum_bipartite_pair_count(
        horizontal_count, vertical_count, allowed_placements
    );
}

#endif  // CPPLIB_SRC_ALGORITHM_MATCHING_BIPARTITE_MAXIMUM_NONATTACKING_ROOKS_WITH_BLOCKERS_HPP_INCLUDED
