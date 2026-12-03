#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SOURCE_DIJKSTRA_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SOURCE_DIJKSTRA_HPP_INCLUDED

#include <algorithm>
#include <functional>
#include <limits>
#include <queue>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "../../../../structure/heap/priority_queue/radix_heap.hpp"

template<class T>
struct DijkstraEdge{
    int to;
    T cost;
};

template<class T>
struct DijkstraResult{
    std::vector<T> dist;
    std::vector<int> parent;
    std::vector<char> reachable;
};

namespace dijkstra_detail{

template<class T>
class IntegerQueue{
    using Key = std::make_unsigned_t<T>;
    RadixHeap<Key, int> later;
    std::vector<int> tied;
    Key key = 0;
    Key single_distance = 0;
    int single_vertex = -1;

    void insert(Key next, int vertex){
        if(next != key){
            later.push(next, vertex);
            return;
        }
        tied.push_back(vertex);
        std::push_heap(tied.begin(), tied.end(), std::greater<int>{});
    }

public:
    IntegerQueue() = default;

    explicit IntegerQueue(std::vector<int> zero_vertices) : tied(std::move(zero_vertices)){
        if(tied.size() == 1){
            single_vertex = tied.front();
            tied.clear();
        }else{
            std::make_heap(tied.begin(), tied.end(), std::greater<int>{});
        }
    }

    bool empty() const{ return single_vertex == -1 && tied.empty() && later.empty(); }

    void emplace(T distance, int vertex){
        const Key next = static_cast<Key>(distance);
        if(single_vertex != -1){
            insert(single_distance, std::exchange(single_vertex, -1));
        }else if(tied.empty() && later.empty()){
            single_distance = next;
            single_vertex = vertex;
            return;
        }
        insert(next, vertex);
    }

    std::pair<T, int> pop(){
        if(single_vertex != -1){
            key = single_distance;
            return {static_cast<T>(key), std::exchange(single_vertex, -1)};
        }
        if(tied.empty()){
            const auto [next, vertex] = later.pop();
            key = next;
            if(!later.has_current_key()) return {static_cast<T>(key), vertex};
            tied.push_back(vertex);
            do{
                tied.push_back(later.pop().second);
            }while(later.has_current_key());
            std::make_heap(tied.begin(), tied.end(), std::greater<int>{});
        }
        std::pop_heap(tied.begin(), tied.end(), std::greater<int>{});
        const int vertex = tied.back();
        tied.pop_back();
        return {static_cast<T>(key), vertex};
    }
};

template<class T, class Outgoing>
DijkstraResult<T> search(
    int n, const Outgoing& outgoing, int source, int target, const T& inf
){
    DijkstraResult<T> result;
    result.dist.assign(static_cast<std::size_t>(n), inf);
    result.parent.assign(static_cast<std::size_t>(n), -1);
    result.reachable.assign(static_cast<std::size_t>(n), 0);
    using Pair = std::pair<T, int>;
    constexpr bool integral_cost = std::is_integral_v<T> && !std::is_same_v<T, bool>;
    using BinaryQueue = std::priority_queue<Pair, std::vector<Pair>, std::greater<Pair>>;
    std::conditional_t<integral_cost, IntegerQueue<T>, BinaryQueue> queue;
    result.dist[static_cast<std::size_t>(source)] = T(0);
    result.reachable[static_cast<std::size_t>(source)] = 1;
    queue.emplace(T(0), source);
    while(!queue.empty()){
        const auto [dist, v] = [&]() -> Pair{
            if constexpr(integral_cost){
                return queue.pop();
            }else{
                auto entry = queue.top();
                queue.pop();
                return entry;
            }
        }();
        if(result.dist[static_cast<std::size_t>(v)] != dist) continue;
        if(v == target) break;
        for(const auto& e: outgoing(v)){
            if constexpr(integral_cost){
                if(dist > std::numeric_limits<T>::max() - e.cost) continue;
            }
            T nd = dist + e.cost;
            if(!result.reachable[static_cast<std::size_t>(e.to)] ||
               nd < result.dist[static_cast<std::size_t>(e.to)]){
                result.dist[static_cast<std::size_t>(e.to)] = nd;
                result.reachable[static_cast<std::size_t>(e.to)] = 1;
                result.parent[static_cast<std::size_t>(e.to)] = v;
                queue.emplace(nd, e.to);
            }
        }
    }
    return result;
}

}  // namespace dijkstra_detail

template<class T>
DijkstraResult<T> dijkstra(
    const std::vector<std::vector<DijkstraEdge<T>>>& graph,
    int source,
    T inf = std::numeric_limits<T>::max() / 4
){
    const int n = static_cast<int>(graph.size());
    if(source < 0 || n <= source)[[unlikely]]{
        throw std::runtime_error("library assertion fault: range violation (dijkstra).");
    }
    for(const auto& edges: graph){
        for(const auto& e: edges){
            if(e.to < 0 || n <= e.to || e.cost < T(0))[[unlikely]]{
                throw std::runtime_error("library assertion fault: range violation (dijkstra).");
            }
        }
    }
    return dijkstra_detail::search<T>(
        n, [&](int v) -> const auto& { return graph[static_cast<std::size_t>(v)]; },
        source, -1, inf
    );
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SOURCE_DIJKSTRA_HPP_INCLUDED
