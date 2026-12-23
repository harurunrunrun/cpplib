#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SOURCE_DIJKSTRA_DISTANCES_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SOURCE_DIJKSTRA_DISTANCES_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <numeric>
#include <optional>
#include <queue>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "dijkstra.hpp"

template<class T>
struct DijkstraDistanceResult{
    std::vector<T> dist;
    std::vector<char> reachable;
};

namespace dijkstra_distances_detail{

template<class T>
constexpr bool integer_cost = std::is_integral_v<T> && !std::is_same_v<T, bool>;

inline void check_vertex(int v, int n){
    if(v < 0 || v >= n)[[unlikely]]{
        throw std::runtime_error("library assertion fault: invalid vertex (dijkstra_distances).");
    }
}

inline int checked_size(std::size_t size){
    if(size > static_cast<std::size_t>(std::numeric_limits<int>::max()))[[unlikely]]{
        throw std::length_error("too many vertices (dijkstra_distances).");
    }
    return static_cast<int>(size);
}

template<class T>
void check_cost(const T& cost, T& maximum){
    if(cost < T(0))[[unlikely]]{
        throw std::runtime_error("library assertion fault: negative cost (dijkstra_distances).");
    }
    if constexpr(integer_cost<T>){
        if(maximum < cost) maximum = cost;
    }
}

template<class T>
bool can_add(T distance, T cost){
    if constexpr(integer_cost<T>){
        return distance <= std::numeric_limits<T>::max() - cost;
    }else{
        return true;
    }
}

template<class Key>
class ZeroOneQueue{
    // Entries in 0-1 BFS always belong to one of two consecutive layers.
    std::vector<int> now, following;
    Key current = 0;
public:
    bool empty() const{ return now.empty() && following.empty(); }
    void push(Key distance, int v){
        (distance == current ? now : following).push_back(v);
    }
    std::pair<Key, int> pop(){
        if(now.empty()){
            now.swap(following);
            ++current;
        }
        const int v = now.back();
        now.pop_back();
        return {current, v};
    }
};

// With costs at most 63 all pending keys are in [current, current + 63].
// One word marks the nonempty buckets, including across a wrap at 64.
template<class Key>
class DialQueue{
    std::array<std::vector<int>, 64> buckets;
    std::uint64_t occupied = 0;
    Key current = 0;
public:
    bool empty() const{ return occupied == 0; }
    void push(Key distance, int v){
        const int slot = static_cast<int>(distance & 63);
        buckets[slot].push_back(v);
        occupied |= std::uint64_t{1} << slot;
    }
    std::pair<Key, int> pop(){
        const int offset = static_cast<int>(current & 63);
        const int skip = std::countr_zero(std::rotr(occupied, offset));
        current = static_cast<Key>(current + static_cast<Key>(skip));
        const int slot = (offset + skip) & 63;
        auto& bucket = buckets[slot];
        const int v = bucket.back();
        bucket.pop_back();
        if(bucket.empty()) occupied &= ~(std::uint64_t{1} << slot);
        return {current, v};
    }
};

template<class T, class Outgoing>
DijkstraDistanceResult<T> search(
    int n, const Outgoing& outgoing, T maximum, int source, const T& inf,
    int target = -1, const T* limit = nullptr
){
    check_vertex(source, n);
    DijkstraDistanceResult<T> result;
    result.dist.assign(static_cast<std::size_t>(n), inf);
    result.reachable.assign(static_cast<std::size_t>(n), 0);
    if(limit && *limit < T(0)) return result;
    result.dist[source] = T(0);
    result.reachable[source] = 1;

    // No parent is exposed, so equal distances need no ordering by vertex.
    const auto run = [&](auto& queue){
        const auto push = [&](T distance, int v){
            if constexpr(integer_cost<T>){
                queue.push(static_cast<std::make_unsigned_t<T>>(distance), v);
            }else{
                queue.emplace(distance, v);
            }
        };
        push(T(0), source);
        while(!queue.empty()){
            const auto [key, v] = [&]{
                if constexpr(integer_cost<T>){
                    return queue.pop();
                }else{
                    const auto item = queue.top();
                    queue.pop();
                    return item;
                }
            }();
            const T distance = static_cast<T>(key);
            if(result.dist[v] != distance) continue;
            if(v == target) break;
            for(const auto& edge: outgoing(v)){
                if(!can_add(distance, edge.cost)) continue;
                const T next = static_cast<T>(distance + edge.cost);
                if(limit && *limit < next) continue;
                if(result.reachable[edge.to] && !(next < result.dist[edge.to])) continue;
                result.dist[edge.to] = next;
                result.reachable[edge.to] = 1;
                push(next, edge.to);
            }
        }
    };
    if constexpr(integer_cost<T>){
        using Key = std::make_unsigned_t<T>;
        if(maximum <= T(1)){
            ZeroOneQueue<Key> queue;
            run(queue);
        }else if(maximum <= T(63)){
            DialQueue<Key> queue;
            run(queue);
        }else{
            RadixHeap<Key, int> queue;
            run(queue);
        }
    }else{
        using Pair = std::pair<T, int>;
        std::priority_queue<Pair, std::vector<Pair>, std::greater<Pair>> queue;
        run(queue);
    }
    return result;
}

}  // namespace dijkstra_distances_detail

// A one-shot search can use the caller's adjacency list directly.
template<class T>
DijkstraDistanceResult<T> dijkstra_distances(
    const std::vector<std::vector<DijkstraEdge<T>>>& graph,
    int source,
    T inf = std::numeric_limits<T>::max() / 4
){
    const int n = dijkstra_distances_detail::checked_size(graph.size());
    T maximum = T(0);
    for(const auto& row: graph){
        for(const auto& edge: row){
            dijkstra_distances_detail::check_vertex(edge.to, n);
            dijkstra_distances_detail::check_cost(edge.cost, maximum);
        }
    }
    return dijkstra_distances_detail::search<T>(
        n, [&](int v) -> const auto& { return graph[v]; }, maximum, source, inf
    );
}

// Own a validated CSR graph and reuse the weight bound across searches.
template<class T>
class DijkstraGraph{
    std::vector<std::size_t> offsets_;
    std::vector<DijkstraEdge<T>> edges_;
    T maximum_ = T(0);

    DijkstraDistanceResult<T> search(
        int source, const T& inf, int target = -1, const T* limit = nullptr
    ) const{
        const auto outgoing = [&](int v){
            return std::span<const DijkstraEdge<T>>(edges_).subspan(
                offsets_[v], offsets_[v + 1] - offsets_[v]
            );
        };
        return dijkstra_distances_detail::search<T>(
            size(), outgoing, maximum_, source, inf, target, limit
        );
    }

public:
    explicit DijkstraGraph(const std::vector<std::vector<DijkstraEdge<T>>>& graph){
        const int n = dijkstra_distances_detail::checked_size(graph.size());
        offsets_.reserve(graph.size() + 1);
        offsets_.push_back(0);
        for(const auto& row: graph) offsets_.push_back(offsets_.back() + row.size());
        edges_.reserve(offsets_.back());
        for(const auto& row: graph){
            for(const auto& edge: row){
                dijkstra_distances_detail::check_vertex(edge.to, n);
                dijkstra_distances_detail::check_cost(edge.cost, maximum_);
                edges_.push_back(edge);
            }
        }
    }

    template<class Edge>
        requires (std::is_same_v<decltype(Edge::from), int> &&
                  std::is_same_v<decltype(Edge::to), int> &&
                  std::is_same_v<decltype(Edge::cost), T>)
    DijkstraGraph(int vertex_count, const std::vector<Edge>& edges, bool reverse = false){
        if(vertex_count < 0)[[unlikely]]{
            throw std::runtime_error("library assertion fault: negative size (DijkstraGraph).");
        }
        offsets_.assign(static_cast<std::size_t>(vertex_count) + 1, 0);
        for(const auto& edge: edges){
            dijkstra_distances_detail::check_vertex(edge.from, vertex_count);
            dijkstra_distances_detail::check_vertex(edge.to, vertex_count);
            dijkstra_distances_detail::check_cost(edge.cost, maximum_);
            ++offsets_[(reverse ? edge.to : edge.from) + 1];
        }
        std::partial_sum(offsets_.begin(), offsets_.end(), offsets_.begin());
        auto cursor = offsets_;
        edges_.resize(edges.size(), DijkstraEdge<T>{0, T(0)});
        for(const auto& edge: edges){
            const int from = reverse ? edge.to : edge.from;
            edges_[cursor[from]++] = {reverse ? edge.from : edge.to, edge.cost};
        }
    }

    int size() const{ return static_cast<int>(offsets_.size() - 1); }

    DijkstraDistanceResult<T> distances(
        int source, T inf = std::numeric_limits<T>::max() / 4
    ) const{
        return search(source, inf);
    }

    std::optional<T> distance(int source, int target) const{
        dijkstra_distances_detail::check_vertex(target, size());
        const auto result = search(source, T(0), target);
        if(!result.reachable[target]) return std::nullopt;
        return result.dist[target];
    }

    int count_within(int source, const T& limit) const{
        const auto result = search(source, T(0), -1, &limit);
        return static_cast<int>(std::count(
            result.reachable.begin(), result.reachable.end(), char{1}
        ));
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SOURCE_DIJKSTRA_DISTANCES_HPP_INCLUDED
