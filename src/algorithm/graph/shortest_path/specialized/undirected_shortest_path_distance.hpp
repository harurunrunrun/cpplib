#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SPECIALIZED_UNDIRECTED_SHORTEST_PATH_DISTANCE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SPECIALIZED_UNDIRECTED_SHORTEST_PATH_DISTANCE_HPP_INCLUDED

#include <cstddef>
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <vector>

#include "../source/dijkstra.hpp"
#include "../../../../structure/heap/priority_queue/radix_heap.hpp"

template<class T>
struct UndirectedShortestPathEdge{
    int left;
    int right;
    T cost;
};

template<class T>
std::optional<T> undirected_shortest_path_distance(
    int vertex_count,
    const std::vector<UndirectedShortestPathEdge<T>>& edges,
    int source,
    int target
){
    if(vertex_count <= 0 || source < 0 || vertex_count <= source ||
       target < 0 || vertex_count <= target)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: range violation "
            "(undirected_shortest_path_distance)."
        );
    }
    const auto n = static_cast<std::size_t>(vertex_count);
    std::vector<std::size_t> offsets(n + 1, 0);
    for(const auto& edge: edges){
        if(edge.left < 0 || vertex_count <= edge.left ||
           edge.right < 0 || vertex_count <= edge.right ||
           edge.cost < T(0))[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: edge violation "
                "(undirected_shortest_path_distance)."
            );
        }
        ++offsets[edge.left];
        ++offsets[edge.right];
    }
    if(source == target) return T(0);
    if(offsets[source] == 0 || offsets[target] == 0) return std::nullopt;

    // Turn row ends into starts while filling both arcs in input order.
    for(std::size_t i = 1; i <= n; ++i) offsets[i] += offsets[i - 1];
    std::vector<DijkstraEdge<T>> arcs(offsets[n], {0, T(0)});
    for(auto it = edges.rbegin(); it != edges.rend(); ++it){
        arcs[--offsets[it->right]] = {it->left, it->cost};
        arcs[--offsets[it->left]] = {it->right, it->cost};
    }
    const auto outgoing = [&](int v){
        return std::span<const DijkstraEdge<T>>(arcs).subspan(
            offsets[v], offsets[v + 1] - offsets[v]
        );
    };

    if constexpr(!std::is_integral_v<T> || std::is_same_v<T, bool>){
        // Preserve left-to-right addition for inexact or user-defined costs.
        const auto result = dijkstra_detail::search<T>(
            vertex_count, outgoing, source, target, std::numeric_limits<T>::max() / 4
        );
        if(!result.reachable[target]) return std::nullopt;
        return result.dist[target];
    }else{
        using Key = std::make_unsigned_t<T>;
        constexpr Key limit = std::numeric_limits<T>::max();
        struct Side{
            std::vector<Key> dist;
            std::vector<char> reached;
            RadixHeap<Key, int> queue;

            Side(std::size_t size, int start): dist(size), reached(size, 0){
                reached[start] = 1;
                queue.push(0, start);
            }
        };
        Side forward(n, source), backward(n, target);
        std::optional<Key> best;
        while(!forward.queue.empty() && !backward.queue.empty()){
            const Key a = forward.queue.top().first;
            const Key b = backward.queue.top().first;
            // Stop when a + b >= best, without overflowing the distance type.
            if(best && (a >= *best || b >= *best - a)) break;

            const bool reverse = b < a ||
                (a == b && backward.queue.size() < forward.queue.size());
            Side& side = reverse ? backward : forward;
            const Side& other = reverse ? forward : backward;
            const auto [distance, v] = side.queue.pop();
            if(side.dist[v] != distance) continue;
            for(const auto& edge: outgoing(v)){
                const int to = edge.to;
                const Key cost = static_cast<Key>(edge.cost);
                if(cost > limit - distance) continue;
                const Key next = static_cast<Key>(distance + cost);
                if(side.reached[to] && side.dist[to] <= next) continue;
                side.reached[to] = 1;
                side.dist[to] = next;
                side.queue.push(next, to);
                if(other.reached[to] && other.dist[to] <= limit - next){
                    const Key total = static_cast<Key>(next + other.dist[to]);
                    if(!best || total < *best) best = total;
                }
            }
        }
        if(!best) return std::nullopt;
        return static_cast<T>(*best);
    }
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SPECIALIZED_UNDIRECTED_SHORTEST_PATH_DISTANCE_HPP_INCLUDED
