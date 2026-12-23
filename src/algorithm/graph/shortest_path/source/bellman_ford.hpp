#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SOURCE_BELLMAN_FORD_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SOURCE_BELLMAN_FORD_HPP_INCLUDED

#include <limits>
#include <stdexcept>
#include <vector>

template<class T>
struct BellmanFordEdge{
    int from;
    int to;
    T cost;
};

template<class T>
struct BellmanFordResult{
    std::vector<T> dist;
    std::vector<int> parent;
    std::vector<char> reachable;
    std::vector<char> negative;
    bool has_negative_cycle = false;
};

template<class T>
BellmanFordResult<T> bellman_ford(
    int n,
    const std::vector<BellmanFordEdge<T>>& edges,
    int source,
    T inf = std::numeric_limits<T>::max() / 4
){
    if(n < 0 || source < 0 || n <= source)[[unlikely]]{
        throw std::runtime_error("library assertion fault: range violation (bellman_ford).");
    }
    for(const auto& e: edges){
        if(e.from < 0 || n <= e.from || e.to < 0 || n <= e.to)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (bellman_ford).");
        }
    }

    BellmanFordResult<T> result;
    result.dist.assign(static_cast<std::size_t>(n), inf);
    result.parent.assign(static_cast<std::size_t>(n), -1);
    result.reachable.assign(static_cast<std::size_t>(n), 0);
    result.negative.assign(static_cast<std::size_t>(n), 0);
    result.dist[static_cast<std::size_t>(source)] = T(0);
    result.reachable[static_cast<std::size_t>(source)] = 1;

    for(int iter = 0; iter < n - 1; iter++){
        bool updated = false;
        for(const auto& e: edges){
            if(!result.reachable[static_cast<std::size_t>(e.from)]) continue;
            T nd = result.dist[static_cast<std::size_t>(e.from)] + e.cost;
            if(!result.reachable[static_cast<std::size_t>(e.to)] ||
               nd < result.dist[static_cast<std::size_t>(e.to)]){
                result.dist[static_cast<std::size_t>(e.to)] = nd;
                result.reachable[static_cast<std::size_t>(e.to)] = 1;
                result.parent[static_cast<std::size_t>(e.to)] = e.from;
                updated = true;
            }
        }
        if(!updated) return result;
    }

    // After n - 1 passes, a still-relaxable edge leads to an affected vertex.
    std::vector<int> queue;
    const auto mark_negative = [&](int v){
        const auto index = static_cast<std::size_t>(v);
        if(result.negative[index]) return;
        result.negative[index] = 1;
        queue.push_back(v);
    };
    for(const auto& e: edges){
        const auto from = static_cast<std::size_t>(e.from);
        if(!result.reachable[from]) continue;
        const T candidate = result.dist[from] + e.cost;
        if(candidate < result.dist[static_cast<std::size_t>(e.to)]) mark_negative(e.to);
    }
    if(queue.empty()) return result;
    result.has_negative_cycle = true;

    // Build outgoing adjacency only when multi-source BFS is needed.
    std::vector<std::vector<int>> outgoing(static_cast<std::size_t>(n));
    for(const auto& e: edges){
        outgoing[static_cast<std::size_t>(e.from)].push_back(e.to);
    }
    for(std::size_t head = 0; head < queue.size(); ++head){
        const auto from = static_cast<std::size_t>(queue[head]);
        for(int to: outgoing[from]) mark_negative(to);
    }
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SOURCE_BELLMAN_FORD_HPP_INCLUDED
