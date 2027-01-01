#ifndef CPPLIB_SRC_APPROXIMATE_GRAPH_LABEL_PROPAGATION_HPP_INCLUDED
#define CPPLIB_SRC_APPROXIMATE_GRAPH_LABEL_PROPAGATION_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <vector>

#include "community_detection.hpp"

namespace approximate::graph {

[[nodiscard]] inline CommunityResult label_propagation(
    std::size_t vertex_count,
    const std::vector<WeightedUndirectedEdge>& edges,
    std::size_t maximum_iterations = 100
){
    const detail::WeightedUndirectedGraph graph = detail::make_weighted_undirected_graph(vertex_count, edges);
    std::vector<std::size_t> labels(vertex_count);
    std::iota(labels.begin(), labels.end(), std::size_t{0});
    detail::NeighborLabelScores scores(vertex_count);
    std::size_t iterations = 0;
    for(; iterations < maximum_iterations; ++iterations){
        bool changed = false;
        for(std::size_t vertex = 0; vertex < vertex_count; ++vertex){
            if(graph.adjacency[vertex].empty()) continue;
            const auto& candidates = scores.winners(graph.adjacency[vertex], labels);
            std::size_t best_label = candidates.front();
            for(const std::size_t label : candidates){
                if(label == labels[vertex]){
                    best_label = label;
                    break;
                }
                best_label = std::min(best_label, label);
            }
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

#endif  // CPPLIB_SRC_APPROXIMATE_GRAPH_LABEL_PROPAGATION_HPP_INCLUDED
