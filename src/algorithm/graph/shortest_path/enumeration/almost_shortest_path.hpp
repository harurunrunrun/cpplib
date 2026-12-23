#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_ENUMERATION_ALMOST_SHORTEST_PATH_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_ENUMERATION_ALMOST_SHORTEST_PATH_HPP_INCLUDED

#include <algorithm>
#include <limits>
#include <vector>

#include "../source/dijkstra_distances.hpp"
#include "shortest_path_edge_usage.hpp"

template<class T>
using AlmostShortestPathEdge = ShortestPathEdgeUsageEdge<T>;

template<class T>
struct AlmostShortestPathResult{
    T distance;
    bool reachable;
    std::vector<char> removed;
};

template<class T>
AlmostShortestPathResult<T> almost_shortest_path(
    int n,
    const std::vector<AlmostShortestPathEdge<T>>& edges,
    int source,
    int target,
    T inf = std::numeric_limits<T>::max() / 4
){
    auto usage = shortest_path_edge_usage(n, edges, source, target, inf);

    AlmostShortestPathResult<T> result;
    result.distance = inf;
    result.reachable = false;
    result.removed = std::move(usage.used);

    if(source == target){
        std::fill(result.removed.begin(), result.removed.end(), char{0});
        result.distance = T(0);
        result.reachable = true;
        return result;
    }
    if(!usage.reachable) return result;

    std::vector<AlmostShortestPathEdge<T>> remaining;
    remaining.reserve(edges.size());
    for(std::size_t i = 0; i < edges.size(); ++i){
        if(!result.removed[i]) remaining.push_back(edges[i]);
    }

    const auto distance = DijkstraGraph<T>(n, remaining).distance(source, target);
    if(distance){
        result.distance = *distance;
        result.reachable = true;
    }
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_ENUMERATION_ALMOST_SHORTEST_PATH_HPP_INCLUDED
