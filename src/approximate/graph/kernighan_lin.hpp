#ifndef CPPLIB_SRC_APPROXIMATE_GRAPH_KERNIGHAN_LIN_HPP_INCLUDED
#define CPPLIB_SRC_APPROXIMATE_GRAPH_KERNIGHAN_LIN_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

#include "graph_partition.hpp"

namespace approximate::graph {

[[nodiscard]] inline BipartitionResult kernighan_lin(
    std::size_t vertex_count,
    const std::vector<WeightedUndirectedEdge>& edges,
    std::vector<unsigned char> initial_side,
    std::size_t maximum_passes = 20
){
    const detail::WeightedUndirectedGraph graph = detail::make_weighted_undirected_graph(vertex_count, edges);
    detail::validate_partition(initial_side, vertex_count);
    std::vector<unsigned char> side = std::move(initial_side);
    if(vertex_count < 2 || graph.total_edge_weight == 0.0L || maximum_passes == 0){
        return detail::make_bipartition_result(graph, std::move(side));
    }

    const std::size_t left_count = std::count(side.begin(), side.end(), 0);
    const std::size_t pair_count = std::min(left_count, vertex_count - left_count);
    std::vector<std::size_t> left_vertices, right_vertices;
    left_vertices.reserve(left_count);
    right_vertices.reserve(vertex_count - left_count);
    for(std::size_t pass = 0; pass < maximum_passes; ++pass){
        std::vector<long double> difference(vertex_count, 0.0L);
        for(std::size_t vertex = 0; vertex < vertex_count; ++vertex){
            for(const detail::WeightedNeighbor& neighbor : graph.adjacency[vertex]){
                difference[vertex] += side[vertex] == side[neighbor.vertex]
                    ? -neighbor.normalized_weight
                    : neighbor.normalized_weight;
            }
        }
        std::vector<bool> locked(vertex_count, false);
        std::vector<std::pair<std::size_t, std::size_t>> swaps;
        std::vector<long double> gains;
        left_vertices.clear();
        right_vertices.clear();
        for(std::size_t vertex = 0; vertex < vertex_count; ++vertex){
            (side[vertex] == 0 ? left_vertices : right_vertices).push_back(vertex);
        }
        swaps.reserve(pair_count);
        gains.reserve(pair_count);
        const auto less_difference = [&](std::size_t a, std::size_t b){
            return difference[a] < difference[b];
        };

        for(std::size_t step = 0; step < pair_count; ++step){
            // Seed the search with the largest differences. Edge weights are
            // nonnegative, so ignoring the edge penalty gives an upper bound.
            std::size_t best_left = *std::max_element(
                left_vertices.begin(), left_vertices.end(), less_difference
            );
            std::size_t best_right = *std::max_element(
                right_vertices.begin(), right_vertices.end(), less_difference
            );
            const long double max_right = difference[best_right];
            long double best_gain = difference[best_left] + max_right
                - 2.0L * detail::normalized_pair_weight(graph, best_left, best_right);
            for(const std::size_t left : left_vertices){
                const long double bound = difference[left] + max_right;
                // A smaller difference can still tie after rounding the sum.
                if(bound < best_gain || (bound == best_gain && left > best_left)) continue;

                // Both lists are sorted by vertex id. Advance the adjacency
                // cursor only for pairs that could still improve the result.
                const auto& neighbors = graph.adjacency[left];
                auto edge = neighbors.begin();
                for(const std::size_t right : right_vertices){
                    const long double sum = difference[left] + difference[right];
                    if(sum < best_gain) continue;
                    while(edge != neighbors.end() && edge->vertex < right) ++edge;
                    const long double weight = edge != neighbors.end() && edge->vertex == right
                        ? edge->normalized_weight : 0.0L;
                    const long double gain = sum - 2.0L * weight;
                    if(gain > best_gain ||
                       (gain == best_gain && std::pair{left, right} < std::pair{best_left, best_right})){
                        best_gain = gain;
                        best_left = left;
                        best_right = right;
                    }
                    // No later right vertex can win a tie in this row.
                    if(gain == bound) break;
                }
            }
            left_vertices.erase(std::lower_bound(
                left_vertices.begin(), left_vertices.end(), best_left
            ));
            right_vertices.erase(std::lower_bound(
                right_vertices.begin(), right_vertices.end(), best_right
            ));
            locked[best_left] = true;
            locked[best_right] = true;
            swaps.emplace_back(best_left, best_right);
            gains.push_back(best_gain);

            for(const detail::WeightedNeighbor& neighbor : graph.adjacency[best_left]){
                if(locked[neighbor.vertex]) continue;
                difference[neighbor.vertex] += side[neighbor.vertex] == 0
                    ? 2.0L * neighbor.normalized_weight
                    : -2.0L * neighbor.normalized_weight;
            }
            for(const detail::WeightedNeighbor& neighbor : graph.adjacency[best_right]){
                if(locked[neighbor.vertex]) continue;
                difference[neighbor.vertex] += side[neighbor.vertex] == 1
                    ? 2.0L * neighbor.normalized_weight
                    : -2.0L * neighbor.normalized_weight;
            }
        }

        long double cumulative_gain = 0.0L;
        long double best_cumulative_gain = 0.0L;
        std::size_t best_prefix = 0;
        for(std::size_t index = 0; index < gains.size(); ++index){
            cumulative_gain += gains[index];
            if(cumulative_gain > best_cumulative_gain){
                best_cumulative_gain = cumulative_gain;
                best_prefix = index + 1;
            }
        }
        if(best_prefix == 0) break;

        std::vector<unsigned char> candidate = side;
        for(std::size_t index = 0; index < best_prefix; ++index){
            candidate[swaps[index].first] = 1;
            candidate[swaps[index].second] = 0;
        }
        if(detail::normalized_cut_weight(graph, candidate) >= detail::normalized_cut_weight(graph, side)) break;
        side = std::move(candidate);
    }
    return detail::make_bipartition_result(graph, std::move(side));
}

[[nodiscard]] inline BipartitionResult kernighan_lin(
    std::size_t vertex_count,
    const std::vector<WeightedUndirectedEdge>& edges,
    std::size_t maximum_passes = 20
){
    return kernighan_lin(vertex_count, edges, balanced_bipartition(vertex_count), maximum_passes);
}

}  // namespace approximate::graph

#endif  // CPPLIB_SRC_APPROXIMATE_GRAPH_KERNIGHAN_LIN_HPP_INCLUDED
