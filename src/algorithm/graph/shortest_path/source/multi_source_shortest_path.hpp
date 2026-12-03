#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SOURCE_MULTI_SOURCE_SHORTEST_PATH_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SOURCE_MULTI_SOURCE_SHORTEST_PATH_HPP_INCLUDED

#include <algorithm>
#include <functional>
#include <limits>
#include <queue>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "dijkstra.hpp"

template<class T>
struct MultiSourceShortestPathEdge{
    int to;
    T cost;
};

template<class T>
struct MultiSourceShortestPathResult{
    std::vector<T> dist;
    std::vector<int> source;
    std::vector<int> parent;
    std::vector<char> reachable;
};

template<class T>
MultiSourceShortestPathResult<T> multi_source_shortest_path(
    const std::vector<std::vector<MultiSourceShortestPathEdge<T>>>& graph,
    const std::vector<int>& sources,
    T inf = std::numeric_limits<T>::max() / 4
){
    const int n = static_cast<int>(graph.size());
    constexpr bool integral_cost = std::is_integral_v<T> && !std::is_same_v<T, bool>;
    bool all_zero = true, at_most_one_edge = true;
    for(int s: sources){
        if(s < 0 || n <= s)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (multi_source_shortest_path).");
        }
    }
    for(const auto& edges: graph){
        if constexpr(integral_cost) at_most_one_edge &= edges.size() <= 1;
        for(const auto& e: edges){
            if(e.to < 0 || n <= e.to || e.cost < T(0))[[unlikely]]{
                throw std::runtime_error("library assertion fault: range violation (multi_source_shortest_path).");
            }
            if constexpr(integral_cost){
                if(all_zero && e.cost != T(0)) all_zero = false;
            }
        }
    }

    MultiSourceShortestPathResult<T> result;
    result.dist.assign(static_cast<std::size_t>(n), inf);
    result.source.assign(static_cast<std::size_t>(n), -1);
    result.parent.assign(static_cast<std::size_t>(n), -1);
    result.reachable.assign(static_cast<std::size_t>(n), 0);

    std::vector<int> unique_sources;
    unique_sources.reserve(std::min(graph.size(), sources.size()));
    for(int s: sources){
        if(result.reachable[static_cast<std::size_t>(s)]) continue;
        result.dist[static_cast<std::size_t>(s)] = T(0);
        result.source[static_cast<std::size_t>(s)] = s;
        result.reachable[static_cast<std::size_t>(s)] = 1;
        unique_sources.push_back(s);
    }
    if(unique_sources.empty() || unique_sources.size() == graph.size()) return result;

    const auto discover = [&](int v, int parent, T distance){
        result.dist[v] = distance;
        result.source[v] = result.source[parent];
        result.parent[v] = parent;
        result.reachable[v] = 1;
    };
    if constexpr(integral_cost){
        if(unique_sources.size() == 1 && at_most_one_edge){
            int v = unique_sources.front();
            while(!graph[v].empty()){
                const auto& edge = graph[v].front();
                const T distance = result.dist[v];
                if(result.reachable[edge.to] || distance > std::numeric_limits<T>::max() - edge.cost) break;
                discover(edge.to, v, distance + edge.cost);
                v = edge.to;
            }
            return result;
        }
        if(all_zero){
            const std::greater<int> greater;
            std::make_heap(unique_sources.begin(), unique_sources.end(), greater);
            while(!unique_sources.empty()){
                std::pop_heap(unique_sources.begin(), unique_sources.end(), greater);
                const int v = unique_sources.back();
                unique_sources.pop_back();
                for(const auto& edge: graph[v]){
                    if(result.reachable[edge.to]) continue;
                    discover(edge.to, v, T(0));
                    unique_sources.push_back(edge.to);
                    std::push_heap(unique_sources.begin(), unique_sources.end(), greater);
                }
            }
            return result;
        }
    }

    using Pair = std::pair<T, int>;
    using BinaryQueue = std::priority_queue<Pair, std::vector<Pair>, std::greater<Pair>>;
    using Queue = std::conditional_t<integral_cost, dijkstra_detail::IntegerQueue<T>, BinaryQueue>;
    Queue queue = [&]{
        if constexpr(integral_cost){
            return Queue(std::move(unique_sources));
        }else{
            std::vector<Pair> initial;
            initial.reserve(unique_sources.size());
            for(int source: unique_sources) initial.emplace_back(T(0), source);
            return Queue(std::greater<Pair>{}, std::move(initial));
        }
    }();

    while(!queue.empty()){
        const auto [d, v] = [&]() -> Pair {
            if constexpr(integral_cost){
                return queue.pop();
            }else{
                auto entry = queue.top();
                queue.pop();
                return entry;
            }
        }();
        if(result.dist[static_cast<std::size_t>(v)] != d) continue;
        for(const auto& e: graph[static_cast<std::size_t>(v)]){
            if constexpr(integral_cost){
                if(d > std::numeric_limits<T>::max() - e.cost) continue;
            }
            T nd = d + e.cost;
            if(!result.reachable[static_cast<std::size_t>(e.to)] ||
               nd < result.dist[static_cast<std::size_t>(e.to)]){
                discover(e.to, v, nd);
                queue.emplace(nd, e.to);
            }
        }
    }
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SOURCE_MULTI_SOURCE_SHORTEST_PATH_HPP_INCLUDED
