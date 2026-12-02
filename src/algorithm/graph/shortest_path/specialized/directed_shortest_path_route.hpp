#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SPECIALIZED_DIRECTED_SHORTEST_PATH_ROUTE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SPECIALIZED_DIRECTED_SHORTEST_PATH_ROUTE_HPP_INCLUDED

#include <algorithm>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../source/dijkstra.hpp"

template<class T>
struct DirectedShortestPathRouteEdge{
    int from;
    int to;
    T cost;
};

template<class T>
struct DirectedShortestPathRouteResult{
    bool reachable;
    T distance;
    std::vector<std::pair<int, int>> edges;
};

template<class T>
DirectedShortestPathRouteResult<T> directed_shortest_path_route(
    int vertex_count,
    const std::vector<DirectedShortestPathRouteEdge<T>>& edges,
    int source,
    int target
){
    if(vertex_count <= 0 || source < 0 || vertex_count <= source ||
       target < 0 || vertex_count <= target)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: range violation (directed_shortest_path_route)."
        );
    }

    std::vector<std::size_t> offsets(static_cast<std::size_t>(vertex_count) + 1);
    for(const auto& edge: edges){
        if(edge.from < 0 || vertex_count <= edge.from ||
           edge.to < 0 || vertex_count <= edge.to || edge.cost < T(0))[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: invalid edge (directed_shortest_path_route)."
            );
        }
        ++offsets[static_cast<std::size_t>(edge.from) + 1];
    }

    if(source == target) return {true, T(0), {}};
    DirectedShortestPathRouteResult<T> result{false, T(0), {}};
    if(offsets[static_cast<std::size_t>(source) + 1] == 0) return result;

    std::partial_sum(offsets.begin(), offsets.end(), offsets.begin());
    std::vector<DijkstraEdge<T>> adjacency(edges.size(), DijkstraEdge<T>{0, T(0)});
    {
        auto next = offsets;
        for(const auto& edge: edges){
            adjacency[next[static_cast<std::size_t>(edge.from)]++] = {edge.to, edge.cost};
        }
    }
    const auto outgoing = [&](int v){
        const auto vertex = static_cast<std::size_t>(v);
        return std::span<const DijkstraEdge<T>>(adjacency).subspan(
            offsets[vertex], offsets[vertex + 1] - offsets[vertex]
        );
    };
    const auto shortest = dijkstra_detail::search<T>(
        vertex_count, outgoing, source, target, std::numeric_limits<T>::max() / 4
    );
    if(!shortest.reachable[static_cast<std::size_t>(target)]) return result;

    result.reachable = true;
    result.distance = shortest.dist[static_cast<std::size_t>(target)];
    for(int vertex = target; vertex != source; ){
        const int parent = shortest.parent[static_cast<std::size_t>(vertex)];
        if(parent < 0)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: invalid parent (directed_shortest_path_route)."
            );
        }
        result.edges.emplace_back(parent, vertex);
        vertex = parent;
    }
    std::reverse(result.edges.begin(), result.edges.end());
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SPECIALIZED_DIRECTED_SHORTEST_PATH_ROUTE_HPP_INCLUDED
