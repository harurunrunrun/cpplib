#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_DECOMPOSITION_TWO_VERTEX_CONNECTED_COMPONENTS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_DECOMPOSITION_TWO_VERTEX_CONNECTED_COMPONENTS_HPP_INCLUDED

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <vector>
#include "lowlink.hpp"

struct TwoVertexConnectedComponentsResult{
    int count;
    std::vector<int> articulation;
    std::vector<std::vector<int>> vertex_groups;
    std::vector<std::vector<int>> edge_groups;
};

inline TwoVertexConnectedComponentsResult two_vertex_connected_components(
    int n,
    const std::vector<std::pair<int, int>>& edges
){
    const lowlink_detail::Adjacency graph(n, edges,
        "library assertion fault: range violation (two_vertex_connected_components).");
    TwoVertexConnectedComponentsResult result;
    std::vector<int> edge_stack;
    std::vector<int> last_group(n, -1);
    const auto on_root = [&](int root){
        const auto adjacent = graph[root];
        if(std::all_of(adjacent.begin(), adjacent.end(), [root](const auto& e){ return e.first == root; })){
            result.vertex_groups.push_back({root});
            result.edge_groups.push_back({});
        }
    };
    const auto on_boundary = [&](int boundary_edge){
        const int id = static_cast<int>(result.vertex_groups.size());
        std::vector<int> vertices, edge_group;
        int edge;
        do{
            edge = edge_stack.back();
            edge_stack.pop_back();
            edge_group.push_back(edge);
            const auto [from, to] = edges[edge];
            for(int vertex: {from, to}){
                if(last_group[vertex] != id){
                    last_group[vertex] = id;
                    vertices.push_back(vertex);
                }
            }
        }while(edge != boundary_edge);
        std::sort(vertices.begin(), vertices.end());
        std::sort(edge_group.begin(), edge_group.end());
        result.vertex_groups.push_back(std::move(vertices));
        result.edge_groups.push_back(std::move(edge_group));
    };
    auto low = lowlink_detail::traverse<false>(
        graph, on_root, [&](int edge){ edge_stack.push_back(edge); }, on_boundary
    );
    result.articulation = std::move(low.articulation);
    result.count = static_cast<int>(result.vertex_groups.size());
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_DECOMPOSITION_TWO_VERTEX_CONNECTED_COMPONENTS_HPP_INCLUDED
