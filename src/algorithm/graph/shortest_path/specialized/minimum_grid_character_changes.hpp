#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SPECIALIZED_MINIMUM_GRID_CHARACTER_CHANGES_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SPECIALIZED_MINIMUM_GRID_CHARACTER_CHANGES_HPP_INCLUDED

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

inline int minimum_grid_character_changes(
    const std::vector<std::string>& grid
){
    if(grid.empty() || grid.front().empty())[[unlikely]]{
        throw std::invalid_argument("minimum_grid_character_changes empty grid");
    }
    const std::size_t row_count = grid.size();
    const std::size_t column_count = grid.front().size();
    for(const auto& row: grid){
        if(row.size() != column_count)[[unlikely]]{
            throw std::invalid_argument(
                "minimum_grid_character_changes ragged grid"
            );
        }
    }
    if(row_count > static_cast<std::size_t>(std::numeric_limits<int>::max()) /
        column_count)[[unlikely]]{
        throw std::length_error("minimum_grid_character_changes grid too large");
    }
    const int rows = static_cast<int>(row_count);
    const int columns = static_cast<int>(column_count);
    const int vertex_count = rows * columns;
    if(rows == 1 || columns == 1){
        int changes = 0;
        for(int j = 1; j < columns; ++j) changes += grid[0][j] != grid[0][j - 1];
        for(int i = 1; i < rows; ++i) changes += grid[i][0] != grid[i - 1][0];
        return changes;
    }

    // Only the distance to the bottom-right cell is needed. With edge
    // costs 0 and 1 the frontier spans at most two consecutive distances.
    std::vector<int> distance(static_cast<std::size_t>(vertex_count),
                              std::numeric_limits<int>::max());
    distance[0] = 0;
    std::vector<int> current{0}, next;
    for(int changes = 0; !current.empty(); ++changes){
        while(!current.empty()){
            const int vertex = current.back();
            current.pop_back();
            // A zero-cost edge can improve a cell already queued for the next layer.
            if(distance[vertex] != changes) continue;
            if(vertex == vertex_count - 1) return changes;
            const int row = vertex / columns;
            const int column = vertex % columns;
            const char value = grid[row][column];
            const auto visit = [&](int to, int r, int c){
                if(distance[to] <= changes) return;
                if(grid[r][c] == value){
                    distance[to] = changes;
                    current.push_back(to);
                }else if(distance[to] > changes + 1){
                    distance[to] = changes + 1;
                    next.push_back(to);
                }
            };
            if(row > 0) visit(vertex - columns, row - 1, column);
            if(column > 0) visit(vertex - 1, row, column - 1);
            if(row + 1 < rows) visit(vertex + columns, row + 1, column);
            if(column + 1 < columns) visit(vertex + 1, row, column + 1);
        }
        current.swap(next);
    }
    return distance.back();
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SPECIALIZED_MINIMUM_GRID_CHARACTER_CHANGES_HPP_INCLUDED
