#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_DECOMPOSITION_TWO_EDGE_CONNECTED_COMPONENTS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_DECOMPOSITION_TWO_EDGE_CONNECTED_COMPONENTS_HPP_INCLUDED

#include <stdexcept>
#include <utility>
#include <vector>
#include "lowlink.hpp"

struct TwoEdgeConnectedComponentsResult{
    int count;
    std::vector<int> id;
    std::vector<std::vector<int>> groups;
    std::vector<int> bridges;
};

inline TwoEdgeConnectedComponentsResult two_edge_connected_components(
    int n,
    const std::vector<std::pair<int, int>>& edges
){
    if(n < 0)[[unlikely]]{
        throw std::runtime_error("library assertion fault: range violation (two_edge_connected_components).");
    }
    const lowlink_detail::Adjacency graph(n, edges,
        "library assertion fault: range violation (lowlink).");
    auto bridges = lowlink_detail::analyze(graph).bridges;
    std::vector<char> is_bridge(edges.size());
    for(int id: bridges) is_bridge[id] = 1;

    TwoEdgeConnectedComponentsResult result;
    result.id.assign(static_cast<std::size_t>(n), -1);
    result.bridges = std::move(bridges);
    std::vector<int> stack;
    for(int s = 0; s < n; s++){
        if(result.id[static_cast<std::size_t>(s)] != -1) continue;
        int id = static_cast<int>(result.groups.size());
        result.groups.push_back({});
        stack.push_back(s);
        result.id[static_cast<std::size_t>(s)] = id;
        while(!stack.empty()){
            int v = stack.back();
            stack.pop_back();
            result.groups[static_cast<std::size_t>(id)].push_back(v);
            for(auto [to, edge_id]: graph[static_cast<std::size_t>(v)]){
                if(is_bridge[static_cast<std::size_t>(edge_id)]) continue;
                if(result.id[static_cast<std::size_t>(to)] == -1){
                    result.id[static_cast<std::size_t>(to)] = id;
                    stack.push_back(to);
                }
            }
        }
    }
    result.count = static_cast<int>(result.groups.size());
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_DECOMPOSITION_TWO_EDGE_CONNECTED_COMPONENTS_HPP_INCLUDED
