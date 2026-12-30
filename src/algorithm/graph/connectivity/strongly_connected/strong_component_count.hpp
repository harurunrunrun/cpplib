#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_STRONGLY_CONNECTED_STRONG_COMPONENT_COUNT_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_STRONGLY_CONNECTED_STRONG_COMPONENT_COUNT_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

#include "iterative_strongly_connected_components.hpp"

inline int strong_component_count(
    const std::vector<std::vector<int>>& graph
){
    if(graph.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))[[unlikely]]{
        throw std::length_error("iterative SCC graph is too large");
    }
    const int size = static_cast<int>(graph.size());
    // Iterative Tarjan traversal. A finished component has order == size,
    // so an edge to it cannot lower the current low-link value.
    struct Frame{ int vertex; int low; std::size_t next_edge; };
    std::vector<int> order(graph.size(), -1);
    std::vector<int> active;
    std::vector<Frame> stack;
    active.reserve(graph.size());
    stack.reserve(graph.size());
    int next = 0, count = 0;
    const auto enter = [&](int vertex){
        order[vertex] = next++;
        active.push_back(vertex);
        stack.push_back({vertex, order[vertex], 0});
    };
    for(int start = 0; start < size; ++start){
        if(order[start] != -1) continue;
        enter(start);
        while(!stack.empty()){
            auto& frame = stack.back();
            const int v = frame.vertex;
            const auto& row = graph[v];
            std::size_t edge = frame.next_edge;
            int low = frame.low;
            while(edge < row.size()){
                const int to = row[edge];
                if(to < 0 || size <= to)[[unlikely]]{
                    throw std::out_of_range("iterative SCC edge endpoint is out of range");
                }
                if(order[to] == -1) break;
                low = std::min(low, order[to]);
                ++edge;
            }
            if(edge < row.size()){
                frame.low = low;
                frame.next_edge = edge + 1;
                enter(row[edge]);
                continue;
            }
            if(low == order[v]){
                ++count;
                int member;
                do{
                    member = active.back();
                    active.pop_back();
                    order[member] = size;
                }while(member != v);
            }
            stack.pop_back();
            if(!stack.empty()){
                stack.back().low = std::min(stack.back().low, low);
            }
        }
    }
    return count;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_STRONGLY_CONNECTED_STRONG_COMPONENT_COUNT_HPP_INCLUDED
