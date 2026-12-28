#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_COMPONENTS_UNDIRECTED_COMPONENT_COUNT_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_COMPONENTS_UNDIRECTED_COMPONENT_COUNT_HPP_INCLUDED

#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

inline int undirected_component_count(
    int vertex_count,
    const std::vector<std::pair<int, int>>& edges
){
    if(vertex_count < 0)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: range violation (undirected_component_count)."
        );
    }
    if(edges.empty()) return vertex_count;
    // Roots store the negative component size. Other entries are parents.
    std::vector<int> parent(static_cast<std::size_t>(vertex_count), -1);
    const auto leader = [&](int vertex){
        while(parent[vertex] >= 0){
            const int next = parent[vertex];
            if(parent[next] < 0) return next;
            parent[vertex] = parent[next];
            vertex = parent[vertex];
        }
        return vertex;
    };
    int component_count = vertex_count;
    for(const auto& [left_value, right_value]: edges){
        if(left_value < 0 || vertex_count <= left_value ||
           right_value < 0 || vertex_count <= right_value)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation "
                "(undirected_component_count)."
            );
        }
        int left = leader(left_value);
        int right = leader(right_value);
        if(left == right) continue;
        if(parent[left] > parent[right]) std::swap(left, right);
        parent[left] += parent[right];
        parent[right] = left;
        component_count--;
    }
    return component_count;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_COMPONENTS_UNDIRECTED_COMPONENT_COUNT_HPP_INCLUDED
