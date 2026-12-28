#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SPECIALIZED_METRIC_ANALYSIS_GRID_FOREST_DIAMETER_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SPECIALIZED_METRIC_ANALYSIS_GRID_FOREST_DIAMETER_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

inline int grid_forest_diameter(
    const std::vector<std::string>& grid,
    char traversable_cell = '.',
    char blocked_cell = '#'
){
    if(traversable_cell == blocked_cell)[[unlikely]]{
        throw std::invalid_argument(
            "grid_forest_diameter cell symbols must be distinct"
        );
    }
    if(grid.size() > static_cast<std::size_t>(
        std::numeric_limits<int>::max()
    ))[[unlikely]]{
        throw std::length_error("grid_forest_diameter grid is too large");
    }
    const int row_count = static_cast<int>(grid.size());
    const std::size_t raw_column_count =
        grid.empty() ? 0 : grid.front().size();
    if(raw_column_count > static_cast<std::size_t>(
        std::numeric_limits<int>::max()
    ))[[unlikely]]{
        throw std::length_error("grid_forest_diameter grid is too large");
    }
    const int column_count = static_cast<int>(raw_column_count);
    for(const auto& row: grid){
        if(row.size() != raw_column_count)[[unlikely]]{
            throw std::invalid_argument(
                "grid_forest_diameter grid is ragged"
            );
        }
        for(const char cell: row){
            if(cell != traversable_cell && cell != blocked_cell)[[unlikely]]{
                throw std::invalid_argument(
                    "grid_forest_diameter contains an unknown cell"
                );
            }
        }
    }
    if(row_count == 0 || column_count == 0) return 0;
    if(static_cast<std::size_t>(row_count) >
       static_cast<std::size_t>(std::numeric_limits<int>::max()) /
           static_cast<std::size_t>(column_count))[[unlikely]]{
        throw std::length_error("grid_forest_diameter grid is too large");
    }

    const int vertex_count = row_count * column_count;
    // Each sweep advances the state of every cell in its component once.
    enum Cell : unsigned char { blocked, unseen, reached, finished };
    std::vector<Cell> cells;
    cells.reserve(static_cast<std::size_t>(vertex_count));
    for(const auto& row: grid){
        for(char cell: row) cells.push_back(cell == blocked_cell ? blocked : unseen);
    }
    std::vector<int> queue;
    const auto sweep = [&](int start, Cell from, Cell to){
        queue.clear();
        queue.push_back(start);
        cells[start] = to;
        long long directed_edges = 0;
        int depth = -1;
        std::size_t head = 0;
        while(head < queue.size()){
            ++depth;
            const std::size_t end = queue.size();
            while(head < end){
                const int v = queue[head++];
                const auto visit = [&](int next){
                    if(cells[next] == blocked) return;
                    ++directed_edges;
                    if(cells[next] != from) return;
                    cells[next] = to;
                    queue.push_back(next);
                };
                if(v >= column_count) visit(v - column_count);
                if(v < vertex_count - column_count) visit(v + column_count);
                const int column = v % column_count;
                if(column != 0) visit(v - 1);
                if(column + 1 < column_count) visit(v + 1);
            }
        }
        if(from == unseen && directed_edges != 2LL * (static_cast<long long>(queue.size()) - 1)){
            throw std::invalid_argument(
                "grid_forest_diameter traversable cells must form a forest"
            );
        }
        return depth;
    };

    int answer = 0;
    for(int vertex = 0; vertex < vertex_count; ++vertex){
        if(cells[vertex] != unseen) continue;
        sweep(vertex, unseen, reached);
        if(queue.size() == 1) continue;
        // The last vertex in BFS order is a farthest vertex.
        answer = std::max(answer, sweep(queue.back(), reached, finished));
    }
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SPECIALIZED_METRIC_ANALYSIS_GRID_FOREST_DIAMETER_HPP_INCLUDED
