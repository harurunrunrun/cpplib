#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_STRONGLY_CONNECTED_ITERATIVE_STRONGLY_CONNECTED_COMPONENTS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_STRONGLY_CONNECTED_ITERATIVE_STRONGLY_CONNECTED_COMPONENTS_HPP_INCLUDED

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

#include "strongly_connected_components.hpp"

inline StronglyConnectedComponentsResult
iterative_strongly_connected_components(
    const std::vector<std::vector<int>>& graph
){
    using namespace strongly_connected_components_detail;
    if(graph.size() > static_cast<std::size_t>(
        std::numeric_limits<int>::max()
    ))[[unlikely]]{
        throw std::length_error("iterative SCC graph is too large");
    }
    const int size = static_cast<int>(graph.size());
    const auto [order, has_cycle] = finishing_order(graph, [size](int to){
        if(to < 0 || size <= to)[[unlikely]]{
            throw std::out_of_range("iterative SCC edge endpoint is out of range");
        }
    });

    if(!has_cycle) return singleton_components(order);
    const ReverseAdjacency reverse_graph(graph);

    StronglyConnectedComponentsResult result;
    result.id.assign(static_cast<std::size_t>(size), -1);
    std::vector<int> vertices;
    vertices.reserve(static_cast<std::size_t>(size));
    for(auto iterator = order.rbegin(); iterator != order.rend(); ++iterator){
        const int start = *iterator;
        if(result.id[static_cast<std::size_t>(start)] != -1) continue;
        const int component = static_cast<int>(result.groups.size());
        result.groups.emplace_back();
        vertices.push_back(start);
        result.id[static_cast<std::size_t>(start)] = component;
        while(!vertices.empty()){
            const int vertex = vertices.back();
            vertices.pop_back();
            result.groups[static_cast<std::size_t>(component)].push_back(vertex);
            for(const int to:
                reverse_graph[static_cast<std::size_t>(vertex)]){
                if(result.id[static_cast<std::size_t>(to)] == -1){
                    result.id[static_cast<std::size_t>(to)] = component;
                    vertices.push_back(to);
                }
            }
        }
    }
    result.count = static_cast<int>(result.groups.size());
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_STRONGLY_CONNECTED_ITERATIVE_STRONGLY_CONNECTED_COMPONENTS_HPP_INCLUDED
