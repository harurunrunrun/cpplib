#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_ENUMERATION_SHORTEST_PATH_EDGE_USAGE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_ENUMERATION_SHORTEST_PATH_EDGE_USAGE_HPP_INCLUDED

#include <limits>
#include <stdexcept>
#include <vector>

#include "../source/dijkstra_distances.hpp"

template<class T>
struct ShortestPathEdgeUsageEdge{
    int from;
    int to;
    T cost;
};

template<class T>
struct ShortestPathEdgeUsageResult{
    T shortest;
    bool reachable;
    std::vector<char> used;
    std::vector<char> unused;
};

template<class T>
ShortestPathEdgeUsageResult<T> shortest_path_edge_usage(
    int n,
    const std::vector<ShortestPathEdgeUsageEdge<T>>& edges,
    int source,
    int target,
    T inf = std::numeric_limits<T>::max() / 4
){
    if(n < 0 || source < 0 || n <= source || target < 0 || n <= target)[[unlikely]]{
        throw std::runtime_error("library assertion fault: range violation (shortest_path_edge_usage).");
    }
    const auto from_source = DijkstraGraph<T>(n, edges).distances(source, inf);

    ShortestPathEdgeUsageResult<T> result;
    result.shortest = from_source.dist[static_cast<std::size_t>(target)];
    result.reachable = static_cast<bool>(
        from_source.reachable[static_cast<std::size_t>(target)]);
    result.used.assign(edges.size(), 0);
    result.unused.assign(edges.size(), 1);
    if(!result.reachable) return result;

    // A shortest walk uses only tight edges. Traverse them backwards
    // from the target, keeping input edge IDs even for parallel edges.
    std::vector<std::vector<std::size_t>> incoming(static_cast<std::size_t>(n));
    for(std::size_t i = 0; i < edges.size(); ++i){
        const auto& e = edges[i];
        const auto from = static_cast<std::size_t>(e.from);
        const auto to = static_cast<std::size_t>(e.to);
        if(from_source.reachable[from] && from_source.reachable[to] &&
           dijkstra_distances_detail::can_add(from_source.dist[from], e.cost) &&
           from_source.dist[from] + e.cost == from_source.dist[to]){
            incoming[to].push_back(i);
        }
    }
    std::vector<int> queue{target};
    std::vector<char> seen(static_cast<std::size_t>(n), 0);
    seen[static_cast<std::size_t>(target)] = 1;
    for(std::size_t head = 0; head < queue.size(); ++head){
        for(std::size_t i: incoming[static_cast<std::size_t>(queue[head])]){
            // Mark even edges to an already visited vertex on a zero-cost cycle.
            result.used[i] = 1;
            result.unused[i] = 0;
            const auto from = static_cast<std::size_t>(edges[i].from);
            if(seen[from]) continue;
            seen[from] = 1;
            queue.push_back(edges[i].from);
        }
    }
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_ENUMERATION_SHORTEST_PATH_EDGE_USAGE_HPP_INCLUDED
