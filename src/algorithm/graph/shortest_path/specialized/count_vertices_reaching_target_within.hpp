#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SPECIALIZED_COUNT_VERTICES_REACHING_TARGET_WITHIN_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SPECIALIZED_COUNT_VERTICES_REACHING_TARGET_WITHIN_HPP_INCLUDED

#include <stdexcept>
#include <vector>

#include "../source/dijkstra_distances.hpp"

template<class T>
struct ReachingTargetEdge{
    int from;
    int to;
    T cost;
};

template<class T>
int count_vertices_reaching_target_within(
    int vertex_count,
    const std::vector<ReachingTargetEdge<T>>& edges,
    int target,
    const T& limit
){
    if(vertex_count <= 0 || target < 0 || vertex_count <= target)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: range violation "
            "(count_vertices_reaching_target_within)."
        );
    }

    const DijkstraGraph<T> reversed(vertex_count, edges, true);
    return reversed.count_within(target, limit);
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SPECIALIZED_COUNT_VERTICES_REACHING_TARGET_WITHIN_HPP_INCLUDED
