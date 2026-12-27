#ifndef CPPLIB_SRC_ALGORITHM_TREE_DYNAMIC_PROGRAMMING_UNWEIGHTED_TREE_RADIUS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_TREE_DYNAMIC_PROGRAMMING_UNWEIGHTED_TREE_RADIUS_HPP_INCLUDED

#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

inline int unweighted_tree_radius(
    int vertex_count,
    const std::vector<std::pair<int, int>>& edges
){
    if(vertex_count < 0)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: range violation (unweighted_tree_radius)."
        );
    }
    if(edges.size() != static_cast<std::size_t>(vertex_count == 0 ? 0 : vertex_count - 1))[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: not a tree (unweighted_tree_radius)."
        );
    }
    if(vertex_count <= 1) return 0;

    // At degree one, the XOR of the remaining neighbors is the sole neighbor.
    struct Vertex{
        unsigned degree = 0;
        int neighbor_xor = 0;
    };
    std::vector<Vertex> vertices(static_cast<std::size_t>(vertex_count));
    for(const auto& [left, right]: edges){
        if(left < 0 || vertex_count <= left || right < 0 || vertex_count <= right)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (unweighted_tree_radius)."
            );
        }
        ++vertices[left].degree;
        ++vertices[right].degree;
        vertices[left].neighbor_xor ^= right;
        vertices[right].neighbor_xor ^= left;
    }

    std::vector<int> leaves;
    leaves.reserve(vertices.size());
    for(int i = 0; i < vertex_count; ++i){
        if(vertices[i].degree == 1) leaves.push_back(i);
    }
    int radius = 0;
    std::size_t begin = 0;
    while(leaves.size() < vertices.size()){
        const std::size_t end = leaves.size();
        if(begin == end)[[unlikely]]{
            // With n - 1 edges, a disconnected graph must contain a cycle.
            throw std::runtime_error(
                "library assertion fault: not a tree (unweighted_tree_radius)."
            );
        }
        ++radius;
        for(; begin < end; ++begin){
            const int leaf = leaves[begin];
            auto& vertex = vertices[leaf];
            if(vertex.degree == 0) continue;
            const int neighbor = vertex.neighbor_xor;
            auto& next = vertices[neighbor];
            vertex.degree = 0;
            next.neighbor_xor ^= leaf;
            if(--next.degree == 1) leaves.push_back(neighbor);
        }
    }
    // The final layer is either the center or the two ends of a central edge.
    return radius + (leaves.size() - begin == 2);
}

#endif  // CPPLIB_SRC_ALGORITHM_TREE_DYNAMIC_PROGRAMMING_UNWEIGHTED_TREE_RADIUS_HPP_INCLUDED
