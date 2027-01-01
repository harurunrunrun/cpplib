#ifndef CPPLIB_SRC_APPROXIMATE_GRAPH_CHINESE_WHISPERS_HPP_INCLUDED
#define CPPLIB_SRC_APPROXIMATE_GRAPH_CHINESE_WHISPERS_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <random>
#include <vector>

#include "community_detection.hpp"

namespace approximate::graph {

[[nodiscard]] inline CommunityResult chinese_whispers(
    std::size_t vertex_count,
    const std::vector<WeightedUndirectedEdge>& edges,
    std::uint64_t seed,
    std::size_t maximum_iterations = 100
){
    const detail::WeightedUndirectedGraph graph = detail::make_weighted_undirected_graph(vertex_count, edges);
    std::vector<std::size_t> labels(vertex_count);
    std::vector<std::size_t> order(vertex_count);
    std::iota(labels.begin(), labels.end(), std::size_t{0});
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::mt19937_64 generator(seed);
    detail::NeighborLabelScores scores(vertex_count);
    std::size_t iterations = 0;
    for(; iterations < maximum_iterations; ++iterations){
        std::shuffle(order.begin(), order.end(), generator);
        bool changed = false;
        for(const std::size_t vertex : order){
            if(graph.adjacency[vertex].empty()) continue;
            auto& candidates = scores.winners(graph.adjacency[vertex], labels);
            // Draw even for a single winner. The old map enumerated ties
            // in ascending label order, so select that same rank.
            std::uniform_int_distribution<std::size_t> choose(0, candidates.size() - 1);
            const std::size_t rank = choose(generator);
            if(candidates.size() > 1){
                std::nth_element(candidates.begin(), candidates.begin() + rank, candidates.end());
            }
            const std::size_t best_label = candidates[rank];
            if(best_label != labels[vertex]){
                labels[vertex] = best_label;
                changed = true;
            }
        }
        if(!changed){
            ++iterations;
            break;
        }
    }
    return detail::make_propagation_result(graph, std::move(labels), iterations);
}

}  // namespace approximate::graph

#endif  // CPPLIB_SRC_APPROXIMATE_GRAPH_CHINESE_WHISPERS_HPP_INCLUDED
