#ifndef CPPLIB_SRC_APPROXIMATE_GRAPH_COMMUNITY_DETECTION_HPP_INCLUDED
#define CPPLIB_SRC_APPROXIMATE_GRAPH_COMMUNITY_DETECTION_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <map>
#include <stdexcept>
#include <utility>
#include <vector>

#include "weighted_undirected_graph.hpp"

namespace approximate::graph {

struct CommunityResult {
    std::vector<std::size_t> label;
    std::size_t community_count = 0;
    long double modularity = 0.0L;
    std::size_t iterations = 0;
};

[[nodiscard]] inline std::vector<std::size_t> canonical_community_labels(
    const std::vector<std::size_t>& labels
){
    std::map<std::size_t, std::size_t> canonical;
    std::vector<std::size_t> result(labels.size());
    std::size_t next_label = 0;
    for(std::size_t vertex = 0; vertex < labels.size(); ++vertex){
        const auto [iterator, inserted] = canonical.emplace(labels[vertex], next_label);
        if(inserted) ++next_label;
        result[vertex] = iterator->second;
    }
    return result;
}

namespace detail {

[[nodiscard]] inline long double canonical_modularity(
    const WeightedUndirectedGraph& graph,
    const std::vector<std::size_t>& canonical,
    std::size_t community_count
){
    if(graph.total_edge_weight == 0.0L) return 0.0L;
    std::vector<long double> degree_fraction(community_count, 0.0L);
    std::vector<long double> internal_fraction(community_count, 0.0L);
    for(std::size_t vertex = 0; vertex < canonical.size(); ++vertex){
        degree_fraction[canonical[vertex]] += graph.normalized_degree[vertex] / 2.0L;
    }
    for(const WeightedUndirectedEdge& edge : graph.edges){
        if(canonical[edge.left] == canonical[edge.right]){
            internal_fraction[canonical[edge.left]] += edge.weight / graph.total_edge_weight;
        }
    }
    long double modularity = 0.0L;
    for(std::size_t community = 0; community < community_count; ++community){
        modularity += internal_fraction[community]
            - degree_fraction[community] * degree_fraction[community];
    }
    return modularity;
}

// Both propagation algorithms use original vertex indices as labels.
[[nodiscard]] inline CommunityResult make_propagation_result(
    const WeightedUndirectedGraph& graph,
    std::vector<std::size_t> labels,
    std::size_t iterations
){
    std::vector<std::size_t> canonical(labels.size(), labels.size());
    std::size_t count = 0;
    for(std::size_t& label : labels){
        if(canonical[label] == labels.size()) canonical[label] = count++;
        label = canonical[label];
    }
    const long double modularity = canonical_modularity(graph, labels, count);
    return {std::move(labels), count, modularity, iterations};
}

class NeighborLabelScores {
    // A positive weight can normalize to zero, so zero is a valid score.
    std::vector<long double> scores;
    std::vector<std::size_t> touched;

public:
    explicit NeighborLabelScores(std::size_t n) : scores(n, -1.0L) {}

    std::vector<std::size_t>& winners(
        const std::vector<WeightedNeighbor>& neighbors,
        const std::vector<std::size_t>& labels
    ){
        touched.clear();
        long double best = -1.0L;
        for(const WeightedNeighbor& neighbor : neighbors){
            const std::size_t label = labels[neighbor.vertex];
            if(scores[label] < 0.0L){
                touched.push_back(label);
                scores[label] = 0.0L;
            }
            scores[label] += neighbor.normalized_weight;
            best = std::max(best, scores[label]);
        }
        // Compact the maximum-score labels in place and reset only used slots.
        std::size_t count = 0;
        for(const std::size_t label : touched){
            if(scores[label] == best) touched[count++] = label;
            scores[label] = -1.0L;
        }
        touched.resize(count);
        return touched;
    }
};

}  // namespace detail

[[nodiscard]] inline long double community_modularity(
    std::size_t vertex_count,
    const std::vector<WeightedUndirectedEdge>& edges,
    const std::vector<std::size_t>& labels
){
    if(labels.size() != vertex_count){
        throw std::invalid_argument("community label vector has the wrong size");
    }
    const detail::WeightedUndirectedGraph graph = detail::make_weighted_undirected_graph(vertex_count, edges);
    if(graph.total_edge_weight == 0.0L) return 0.0L;
    const std::vector<std::size_t> canonical = canonical_community_labels(labels);
    std::size_t community_count = 0;
    for(const std::size_t label : canonical) community_count = std::max(community_count, label + 1);
    return detail::canonical_modularity(graph, canonical, community_count);
}

namespace detail {

[[nodiscard]] inline CommunityResult make_community_result(
    std::size_t vertex_count,
    const std::vector<WeightedUndirectedEdge>& edges,
    std::vector<std::size_t> labels,
    std::size_t iterations
){
    labels = canonical_community_labels(labels);
    std::size_t community_count = 0;
    for(const std::size_t label : labels) community_count = std::max(community_count, label + 1);
    const long double modularity = community_modularity(vertex_count, edges, labels);
    return {std::move(labels), community_count, modularity, iterations};
}

}  // namespace detail
}  // namespace approximate::graph

#endif  // CPPLIB_SRC_APPROXIMATE_GRAPH_COMMUNITY_DETECTION_HPP_INCLUDED
