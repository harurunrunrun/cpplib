#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_DECOMPOSITION_CORE_DECOMPOSITION_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_DECOMPOSITION_CORE_DECOMPOSITION_HPP_INCLUDED

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

struct CoreDecompositionResult{
    std::vector<int> core_number;
    std::vector<int> degeneracy_order;
    int degeneracy;
};

inline CoreDecompositionResult core_decomposition(
    int vertex_count,
    const std::vector<std::pair<int, int>>& edges
){
    if(vertex_count < 0)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: range violation (core_decomposition)."
        );
    }
    std::vector<int> degree(static_cast<std::size_t>(vertex_count), 0);
    for(const auto& [u, v]: edges){
        if(u < 0 || vertex_count <= u || v < 0 || vertex_count <= v)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (core_decomposition)."
            );
        }
        if(u == v) continue;
        if(degree[u] == std::numeric_limits<int>::max() || degree[v] == std::numeric_limits<int>::max())[[unlikely]]{
            throw std::length_error("core decomposition degree exceeds int range");
        }
        ++degree[static_cast<std::size_t>(u)];
        ++degree[static_cast<std::size_t>(v)];
    }

    int maximum_degree = 0;
    std::vector<std::size_t> offset(static_cast<std::size_t>(vertex_count) + 1);
    for(int vertex = 0; vertex < vertex_count; ++vertex){
        maximum_degree = std::max(maximum_degree, degree[vertex]);
        offset[vertex + 1] = offset[vertex] + degree[vertex];
        degree[vertex] = 0;
    }
    std::vector<int> adjacency(offset.back());
    for(const auto& [u, v]: edges){
        if(u == v) continue;
        adjacency[offset[u] + degree[u]++] = v;
        adjacency[offset[v] + degree[v]++] = u;
    }

    std::vector<int> bin(static_cast<std::size_t>(maximum_degree) + 1, 0);
    for(int value: degree) ++bin[static_cast<std::size_t>(value)];
    int begin = 0;
    for(int& boundary: bin){
        const int count = boundary;
        boundary = begin;
        begin += count;
    }

    std::vector<int> position(static_cast<std::size_t>(vertex_count));
    std::vector<int> order(static_cast<std::size_t>(vertex_count));
    for(int vertex = 0; vertex < vertex_count; ++vertex){
        int& next = bin[static_cast<std::size_t>(
            degree[static_cast<std::size_t>(vertex)]
        )];
        position[static_cast<std::size_t>(vertex)] = next;
        order[static_cast<std::size_t>(next++)] = vertex;
    }
    for(int value = maximum_degree; value >= 1; --value){
        bin[static_cast<std::size_t>(value)] =
            bin[static_cast<std::size_t>(value - 1)];
    }
    if(!bin.empty()) bin[0] = 0;

    for(int index = 0; index < vertex_count; ++index){
        int vertex = order[static_cast<std::size_t>(index)];
        const int vertex_degree = degree[static_cast<std::size_t>(vertex)];
        for(std::size_t edge = offset[vertex]; edge < offset[vertex + 1]; ++edge){
            const int to = adjacency[edge];
            if(degree[static_cast<std::size_t>(to)] <= vertex_degree) continue;
            int to_degree = degree[static_cast<std::size_t>(to)];
            int to_position = position[static_cast<std::size_t>(to)];
            int first_position = bin[static_cast<std::size_t>(to_degree)];
            int first_vertex = order[static_cast<std::size_t>(first_position)];
            if(to != first_vertex){
                std::swap(
                    order[static_cast<std::size_t>(to_position)],
                    order[static_cast<std::size_t>(first_position)]
                );
                position[static_cast<std::size_t>(to)] = first_position;
                position[static_cast<std::size_t>(first_vertex)] = to_position;
            }
            ++bin[static_cast<std::size_t>(to_degree)];
            --degree[static_cast<std::size_t>(to)];
        }
    }
    // Peeling visits nondecreasing degrees, so settled entries retain their core number.
    const int degeneracy = order.empty() ? 0 : degree[order.back()];
    return {std::move(degree), std::move(order), degeneracy};
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_DECOMPOSITION_CORE_DECOMPOSITION_HPP_INCLUDED
