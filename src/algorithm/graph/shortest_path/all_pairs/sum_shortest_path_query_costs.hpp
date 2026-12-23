#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_ALL_PAIRS_SUM_SHORTEST_PATH_QUERY_COSTS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_ALL_PAIRS_SUM_SHORTEST_PATH_QUERY_COSTS_HPP_INCLUDED

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "../source/dijkstra_distances.hpp"
#include "floyd_warshall.hpp"

struct ShortestPathCostQuery{
    int from;
    int to;
};

template<class T>
struct ShortestPathCostEdge{
    int from;
    int to;
    T cost;
};

namespace sum_shortest_path_query_costs_internal{

struct QueryGroups{
    bool reversed;
    std::vector<std::size_t> first, next;
};

template<class T>
QueryGroups group_queries(
    int vertex_count,
    const std::vector<ShortestPathCostQuery>& queries
){
    if(vertex_count < 0)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: negative vertex count "
            "(sum_shortest_path_query_costs)."
        );
    }
    const auto n = static_cast<std::size_t>(vertex_count);
    std::vector<unsigned char> seen(n, 0);
    int sources = 0, targets = 0;
    for(const auto& query: queries){
        if(query.from < 0 || vertex_count <= query.from ||
           query.to < 0 || vertex_count <= query.to)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: query violation "
                "(sum_shortest_path_query_costs)."
            );
        }
        // Reversing a floating-point path can change its rounded length.
        if constexpr(std::is_integral_v<T>){
            if(!(seen[query.from] & 1)) ++sources;
            if(!(seen[query.to] & 2)) ++targets;
            seen[query.from] |= 1;
            seen[query.to] |= 2;
        }
    }

    QueryGroups groups{
        targets < sources,
        std::vector<std::size_t>(n, queries.size()),
        std::vector<std::size_t>(queries.size())
    };
    // Prepend in reverse input order to keep the order within each group.
    for(std::size_t i = queries.size(); i > 0; --i){
        const auto& query = queries[i - 1];
        const int start = groups.reversed ? query.to : query.from;
        groups.next[i - 1] = std::exchange(groups.first[start], i - 1);
    }
    return groups;
}

template<class T, class RestoreDistance>
T sum_grouped_dijkstra_queries(
    const DijkstraGraph<T>& graph,
    const std::vector<ShortestPathCostQuery>& queries,
    const QueryGroups& groups,
    const T& inf,
    RestoreDistance restore_distance
){
    // Regrouping signed queries can overflow a partial sum even when the
    // final sum fits. Accumulate modulo the corresponding unsigned width.
    using Sum = typename std::conditional_t<
        std::is_integral_v<T> && std::is_signed_v<T>,
        std::make_unsigned<T>, std::type_identity<T>
    >::type;
    Sum answer = Sum(0);
    for(int start = 0; start < graph.size(); ++start){
        if(groups.first[start] == queries.size()) continue;
        const auto shortest = graph.distances(start, inf);
        for(auto i = groups.first[start]; i != queries.size(); i = groups.next[i]){
            const auto& query = queries[i];
            const int end = groups.reversed ? query.from : query.to;
            if(!shortest.reachable[end])[[unlikely]]{
                throw std::runtime_error(
                    "library assertion fault: unreachable query "
                    "(sum_shortest_path_query_costs)."
                );
            }
            answer += static_cast<Sum>(
                restore_distance(query.from, query.to, shortest.dist[end])
            );
        }
    }
    return static_cast<T>(answer);
}

} // namespace sum_shortest_path_query_costs_internal

template<class T>
T sum_shortest_path_query_costs(
    std::vector<std::vector<T>> distance,
    const std::vector<ShortestPathCostQuery>& queries,
    const T& inf
){
    const auto shortest = floyd_warshall<T>(std::move(distance), inf);
    const int vertex_count = static_cast<int>(shortest.dist.size());
    T answer = T(0);
    for(const auto& query: queries){
        if(query.from < 0 || vertex_count <= query.from ||
           query.to < 0 || vertex_count <= query.to)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: query violation "
                "(sum_shortest_path_query_costs)."
            );
        }
        const auto from = static_cast<std::size_t>(query.from);
        const auto to = static_cast<std::size_t>(query.to);
        if(shortest.next[from][to] == -1)[[unlikely]]{
            if(!shortest.reachable[from][to]){
                throw std::runtime_error(
                    "library assertion fault: unreachable query "
                    "(sum_shortest_path_query_costs)."
                );
            }
            throw std::runtime_error(
                "library assertion fault: unbounded query "
                "(sum_shortest_path_query_costs)."
            );
        }
        answer += shortest.dist[from][to];
    }
    return answer;
}

template<class T>
T sum_nonnegative_shortest_path_query_costs(
    int vertex_count,
    const std::vector<ShortestPathCostEdge<T>>& edges,
    const std::vector<ShortestPathCostQuery>& queries,
    const T& inf = std::numeric_limits<T>::max() / 4
){
    const auto grouped =
        sum_shortest_path_query_costs_internal::group_queries<T>(
            vertex_count, queries
        );
    const DijkstraGraph<T> graph(vertex_count, edges, grouped.reversed);
    return sum_shortest_path_query_costs_internal::
        sum_grouped_dijkstra_queries<T>(
            graph,
            queries,
            grouped,
            inf,
            [](int, int, const T& distance){ return distance; }
        );
}

template<class T>
T sum_shortest_path_query_costs_johnson(
    int vertex_count,
    const std::vector<ShortestPathCostEdge<T>>& edges,
    const std::vector<ShortestPathCostQuery>& queries,
    const T& inf = std::numeric_limits<T>::max() / 4
){
    const auto grouped =
        sum_shortest_path_query_costs_internal::group_queries<T>(
            vertex_count, queries
        );
    // Validate endpoints before indexing the potential array.
    for(const auto& edge: edges){
        if(edge.from < 0 || vertex_count <= edge.from ||
           edge.to < 0 || vertex_count <= edge.to)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: edge violation "
                "(sum_shortest_path_query_costs)."
            );
        }
    }

    std::vector<T> potential(static_cast<std::size_t>(vertex_count), T(0));
    for(int iteration = 0; iteration < vertex_count; ++iteration){
        bool changed = false;
        for(const auto& edge: edges){
            const T candidate =
                potential[static_cast<std::size_t>(edge.from)] + edge.cost;
            if(candidate < potential[static_cast<std::size_t>(edge.to)]){
                potential[static_cast<std::size_t>(edge.to)] = candidate;
                changed = true;
            }
        }
        if(!changed) break;
        if(iteration + 1 == vertex_count)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: negative cycle "
                "(sum_shortest_path_query_costs_johnson)."
            );
        }
    }

    // Reweight in the original direction before reversing any edges.
    std::vector<ShortestPathCostEdge<T>> reweighted;
    reweighted.reserve(edges.size());
    for(const auto& edge: edges){
        const T cost = edge.cost +
            potential[static_cast<std::size_t>(edge.from)] -
            potential[static_cast<std::size_t>(edge.to)];
        if(cost < T(0))[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: invalid reduced cost "
                "(sum_shortest_path_query_costs_johnson)."
            );
        }
        reweighted.push_back({edge.from, edge.to, cost});
    }
    const DijkstraGraph<T> graph(vertex_count, reweighted, grouped.reversed);
    return sum_shortest_path_query_costs_internal::
        sum_grouped_dijkstra_queries<T>(
            graph,
            queries,
            grouped,
            inf,
            [&potential](int source, int target, const T& distance){
                return distance - potential[static_cast<std::size_t>(source)] +
                    potential[static_cast<std::size_t>(target)];
            }
        );
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_ALL_PAIRS_SUM_SHORTEST_PATH_QUERY_COSTS_HPP_INCLUDED
