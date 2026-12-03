#ifndef CPPLIB_SRC_ALGORITHM_MATCHING_BIPARTITE_MINIMUM_WEIGHT_BIPARTITE_MATCHING_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATCHING_BIPARTITE_MINIMUM_WEIGHT_BIPARTITE_MATCHING_HPP_INCLUDED

#include <algorithm>
#include <functional>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

template<class T>
struct MinimumWeightBipartiteMatchingEdge{
    int left;
    int right;
    T cost;
};

template<class T>
struct MinimumWeightBipartiteMatchingResult{
    int size;
    T cost;
    std::vector<int> left_match;
    std::vector<int> right_match;
};

template<class T>
MinimumWeightBipartiteMatchingResult<T> minimum_weight_bipartite_matching(
    int left_size,
    int right_size,
    const std::vector<MinimumWeightBipartiteMatchingEdge<T>>& input_edges,
    T inf = std::numeric_limits<T>::max() / 4
){
    if(left_size < 0 || right_size < 0
        || left_size > std::numeric_limits<int>::max() - right_size - 2
        || input_edges.size() > static_cast<std::size_t>(
            std::numeric_limits<int>::max()))[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: range violation "
            "(minimum_weight_bipartite_matching)."
        );
    }
    const int source = left_size + right_size;
    const int sink = source + 1;
    const int vertex_count = sink + 1;
    constexpr bool exact_integer = std::is_integral_v<T> && std::is_signed_v<T>
        && sizeof(T) <= sizeof(long long);
    using Cost = std::conditional_t<exact_integer, __int128, T>;

    struct Edge{
        int to;
        int reverse;
        int cap;
        int input_id;
        Cost cost;
    };
    std::vector<std::vector<Edge>> graph(
        static_cast<std::size_t>(vertex_count)
    );
    std::vector<std::size_t> degree(static_cast<std::size_t>(vertex_count), 1);
    degree[source] = left_size;
    degree[sink] = right_size;
    for(const auto& edge: input_edges){
        if(edge.left < 0 || left_size <= edge.left
            || edge.right < 0 || right_size <= edge.right)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation "
                "(minimum_weight_bipartite_matching)."
            );
        }
        ++degree[edge.left];
        ++degree[left_size + edge.right];
    }
    for(int vertex = 0; vertex < vertex_count; ++vertex){
        if(degree[vertex] > static_cast<std::size_t>(std::numeric_limits<int>::max()))[[unlikely]]{
            throw std::length_error("too many edges at a bipartite matching vertex");
        }
        graph[vertex].reserve(degree[vertex]);
    }

    const auto add_edge = [&](int from, int to, int cap, Cost cost, int input_id){
        const int reverse_from =
            static_cast<int>(graph[static_cast<std::size_t>(to)].size());
        const int reverse_to =
            static_cast<int>(graph[static_cast<std::size_t>(from)].size());
        graph[static_cast<std::size_t>(from)].push_back({
            to, reverse_from, cap, input_id, cost,
        });
        graph[static_cast<std::size_t>(to)].push_back({
            from, reverse_to, 0, -1, -cost,
        });
    };

    for(int left = 0; left < left_size; ++left){
        add_edge(source, left, 1, T(0), -1);
    }
    for(int right = 0; right < right_size; ++right){
        add_edge(left_size + right, sink, 1, T(0), -1);
    }
    for(int id = 0; id < static_cast<int>(input_edges.size()); ++id){
        const auto& edge = input_edges[static_cast<std::size_t>(id)];
        add_edge(edge.left, left_size + edge.right, 1, edge.cost, id);
    }

    std::vector<Cost> potential(static_cast<std::size_t>(vertex_count), Cost(0));
    std::vector<char> reached(static_cast<std::size_t>(vertex_count), 0);
    reached[static_cast<std::size_t>(source)] = 1;
    for(int left = 0; left < left_size; ++left){
        reached[static_cast<std::size_t>(left)] = 1;
    }
    for(const auto& edge: input_edges){
        const int right_vertex = left_size + edge.right;
        if(!reached[static_cast<std::size_t>(right_vertex)]
            || edge.cost < potential[static_cast<std::size_t>(right_vertex)]){
            reached[static_cast<std::size_t>(right_vertex)] = 1;
            potential[static_cast<std::size_t>(right_vertex)] = edge.cost;
        }
    }
    for(int right = 0; right < right_size; ++right){
        const int right_vertex = left_size + right;
        if(!reached[static_cast<std::size_t>(right_vertex)]) continue;
        if(!reached[static_cast<std::size_t>(sink)]
            || potential[static_cast<std::size_t>(right_vertex)]
                < potential[static_cast<std::size_t>(sink)]){
            reached[static_cast<std::size_t>(sink)] = 1;
            potential[static_cast<std::size_t>(sink)] =
                potential[static_cast<std::size_t>(right_vertex)];
        }
    }
    if constexpr(exact_integer){
        for(int vertex = left_size; vertex < source; ++vertex){
            if(!reached[vertex]) potential[vertex] = potential[sink];
        }
    }
    std::vector<Cost> distance(static_cast<std::size_t>(vertex_count), Cost(inf));

    MinimumWeightBipartiteMatchingResult<T> result;
    result.size = 0;
    result.cost = T(0);
    result.left_match.assign(static_cast<std::size_t>(left_size), -1);
    result.right_match.assign(static_cast<std::size_t>(right_size), -1);
    std::vector<int> parent_vertex(static_cast<std::size_t>(vertex_count));
    std::vector<int> parent_edge(static_cast<std::size_t>(vertex_count));
    using QueueEntry = std::pair<Cost, int>;
    std::vector<QueueEntry> queue;
    queue.reserve(static_cast<std::size_t>(vertex_count));
    const std::greater<QueueEntry> farther;
    const auto enqueue = [&](const Cost& cost, int vertex){
        if constexpr(exact_integer){
            // Settle the sink and right-side vertices first on exact ties.
            if(vertex == sink) vertex = std::numeric_limits<int>::min();
            else if(left_size <= vertex && vertex < source) vertex -= source + 1;
        }
        queue.emplace_back(cost, vertex);
        std::push_heap(queue.begin(), queue.end(), farther);
    };
    Cost total(0);
    while(true){
        std::fill(reached.begin(), reached.end(), 0);
        queue.clear();
        distance[static_cast<std::size_t>(source)] = Cost(0);
        reached[static_cast<std::size_t>(source)] = 1;
        enqueue(Cost(0), source);
        while(!queue.empty()){
            std::pop_heap(queue.begin(), queue.end(), farther);
            auto [current_distance, vertex] = std::move(queue.back());
            queue.pop_back();
            if constexpr(exact_integer){
                if(vertex == std::numeric_limits<int>::min()) vertex = sink;
                else if(vertex < 0) vertex += source + 1;
            }
            if(distance[static_cast<std::size_t>(vertex)] < current_distance){
                continue;
            }
            if constexpr(exact_integer){
                if(vertex == sink) break;
            }
            const auto& adjacent = graph[static_cast<std::size_t>(vertex)];
            for(int edge_index = 0;
                edge_index < static_cast<int>(adjacent.size());
                ++edge_index){
                const Edge& edge =
                    adjacent[static_cast<std::size_t>(edge_index)];
                if(edge.cap == 0) continue;
                const Cost reduced_cost = edge.cost
                    + potential[static_cast<std::size_t>(vertex)]
                    - potential[static_cast<std::size_t>(edge.to)];
                const Cost candidate = current_distance + reduced_cost;
                if constexpr(exact_integer){
                    if(reached[sink] && !(candidate < distance[sink])) continue;
                }
                if(reached[static_cast<std::size_t>(edge.to)]
                    && !(candidate < distance[static_cast<std::size_t>(edge.to)])){
                    continue;
                }
                distance[static_cast<std::size_t>(edge.to)] = candidate;
                reached[static_cast<std::size_t>(edge.to)] = 1;
                parent_vertex[static_cast<std::size_t>(edge.to)] = vertex;
                parent_edge[static_cast<std::size_t>(edge.to)] = edge_index;
                enqueue(candidate, edge.to);
            }
        }
        if(!reached[static_cast<std::size_t>(sink)]) break;
        for(int vertex = 0; vertex < vertex_count; ++vertex){
            if constexpr(exact_integer){
                // Capping tentative and unreached distances keeps reduced costs nonnegative.
                potential[vertex] += reached[vertex]
                    ? std::min(distance[vertex], distance[sink]) : distance[sink];
            }else if(reached[static_cast<std::size_t>(vertex)]){
                potential[static_cast<std::size_t>(vertex)] +=
                    distance[static_cast<std::size_t>(vertex)];
            }
        }
        for(int vertex = sink; vertex != source;
            vertex = parent_vertex[static_cast<std::size_t>(vertex)]){
            const int previous =
                parent_vertex[static_cast<std::size_t>(vertex)];
            Edge& edge = graph[static_cast<std::size_t>(previous)]
                [static_cast<std::size_t>(
                    parent_edge[static_cast<std::size_t>(vertex)]
                )];
            --edge.cap;
            ++graph[static_cast<std::size_t>(edge.to)]
                [static_cast<std::size_t>(edge.reverse)].cap;
        }
        ++result.size;
        total += potential[static_cast<std::size_t>(sink)]
            - potential[static_cast<std::size_t>(source)];
    }
    if constexpr(exact_integer){
        if(total < std::numeric_limits<T>::min() || std::numeric_limits<T>::max() < total){
            throw std::overflow_error("minimum_weight_bipartite_matching cost exceeds the result type");
        }
    }
    result.cost = static_cast<T>(total);

    for(int left = 0; left < left_size; ++left){
        for(const Edge& edge: graph[static_cast<std::size_t>(left)]){
            if(edge.input_id < 0 || edge.cap != 0) continue;
            const int right = edge.to - left_size;
            result.left_match[static_cast<std::size_t>(left)] = right;
            result.right_match[static_cast<std::size_t>(right)] = left;
        }
    }
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_MATCHING_BIPARTITE_MINIMUM_WEIGHT_BIPARTITE_MATCHING_HPP_INCLUDED
