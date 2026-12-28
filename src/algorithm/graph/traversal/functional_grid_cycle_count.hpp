#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_TRAVERSAL_FUNCTIONAL_GRID_CYCLE_COUNT_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_TRAVERSAL_FUNCTIONAL_GRID_CYCLE_COUNT_HPP_INCLUDED

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace functional_grid_cycle_count_internal{

template<class Index>
std::size_t count(const std::vector<std::string>& directions){
    const std::size_t row_count = directions.size();
    const std::size_t column_count = directions.front().size();
    const std::size_t vertex_count = row_count * column_count;
    std::vector<Index> next(vertex_count);
    for(std::size_t row = 0; row < row_count; ++row){
        for(std::size_t column = 0; column < column_count; ++column){
            const std::size_t vertex = row * column_count + column;
            switch(directions[row][column]){
                case 'N':
                    if(row == 0)[[unlikely]]{
                        throw std::invalid_argument(
                            "functional_grid_cycle_count direction leaves grid"
                        );
                    }
                    next[vertex] = static_cast<Index>(vertex - column_count);
                    break;
                case 'S':
                    if(row + 1 == row_count)[[unlikely]]{
                        throw std::invalid_argument(
                            "functional_grid_cycle_count direction leaves grid"
                        );
                    }
                    next[vertex] = static_cast<Index>(vertex + column_count);
                    break;
                case 'W':
                    if(column == 0)[[unlikely]]{
                        throw std::invalid_argument(
                            "functional_grid_cycle_count direction leaves grid"
                        );
                    }
                    next[vertex] = static_cast<Index>(vertex - 1);
                    break;
                case 'E':
                    if(column + 1 == column_count)[[unlikely]]{
                        throw std::invalid_argument(
                            "functional_grid_cycle_count direction leaves grid"
                        );
                    }
                    next[vertex] = static_cast<Index>(vertex + 1);
                    break;
                default:
                    throw std::invalid_argument(
                        "functional_grid_cycle_count invalid direction"
                    );
            }
        }
    }

    // Replace each traversed edge by a negative tag unique to this walk.
    // A previous walk's tag means that its cycle has already been counted.
    std::size_t cycle_count = 0;
    for(std::size_t start = 0; start < vertex_count; ++start){
        if(next[start] < 0) continue;
        const Index tag = -1 - static_cast<Index>(start);
        Index vertex = static_cast<Index>(start);
        do{
            const Index to = next[vertex];
            next[vertex] = tag;
            vertex = to;
        }while(next[vertex] >= 0);
        if(next[vertex] == tag) ++cycle_count;
    }
    return cycle_count;
}

} // namespace functional_grid_cycle_count_internal

inline std::size_t functional_grid_cycle_count(
    const std::vector<std::string>& directions
){
    const std::size_t row_count = directions.size();
    if(row_count == 0) return 0;
    const std::size_t column_count = directions.front().size();
    for(const auto& row: directions){
        if(row.size() != column_count)[[unlikely]]{
            throw std::invalid_argument(
                "functional_grid_cycle_count nonrectangular grid"
            );
        }
    }
    if(column_count == 0) return 0;
    if(row_count >
       std::numeric_limits<std::size_t>::max() / column_count)[[unlikely]]{
        throw std::length_error("functional_grid_cycle_count grid too large");
    }

    if(row_count * column_count <= std::numeric_limits<int>::max()){
        return functional_grid_cycle_count_internal::count<int>(directions);
    }
    return functional_grid_cycle_count_internal::count<std::ptrdiff_t>(directions);
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_TRAVERSAL_FUNCTIONAL_GRID_CYCLE_COUNT_HPP_INCLUDED
