#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_STRONGLY_CONNECTED_UNIQUE_SINK_SCC_VERTICES_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_STRONGLY_CONNECTED_UNIQUE_SINK_SCC_VERTICES_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

inline std::vector<int> unique_sink_scc_vertices(
    const std::vector<std::vector<int>>& graph
){
    const int vertex_count = static_cast<int>(graph.size());
    for(const auto& adjacency: graph){
        for(const int to: adjacency){
            if(to < 0 || vertex_count <= to)[[unlikely]]{
                throw std::out_of_range(
                    "unique_sink_scc_vertices edge endpoint out of range"
                );
            }
        }
    }
    if(graph.size() > static_cast<std::size_t>(
        std::numeric_limits<int>::max()
    ))[[unlikely]]{
        throw std::length_error("iterative SCC graph is too large");
    }

    // A DFS subtree is closed iff no edge from it reaches an earlier vertex.
    // Track the minimum of the root index and all edge targets' indices.
    struct Frame{
        int vertex;
        int minimum;
        std::size_t next_edge;
    };
    std::vector<int> order(graph.size(), -1);
    std::vector<Frame> stack;
    stack.reserve(graph.size());
    int visited = 0;
    const auto enter = [&](int v){
        order[v] = visited++;
        stack.push_back({v, order[v], 0});
    };
    int first = 0;
    int last = 0;
    for(int start = 0; start < vertex_count; ++start){
        if(order[start] != -1) continue;
        enter(start);
        while(!stack.empty()){
            auto& frame = stack.back();
            const auto& edges = graph[frame.vertex];
            std::size_t next = frame.next_edge;
            int minimum = frame.minimum;
            while(next < edges.size() && order[edges[next]] != -1){
                minimum = std::min(minimum, order[edges[next]]);
                ++next;
            }
            if(next < edges.size()){
                frame.minimum = minimum;
                frame.next_edge = next + 1;
                enter(edges[next]);
                continue;
            }
            const int begin = order[frame.vertex];
            if(minimum == begin){
                // The first closed subtree to finish is a sink SCC. Ignore
                // its ancestors, but a disjoint closed subtree has another sink.
                if(last == 0){
                    first = begin;
                    last = visited;
                }else if(begin >= last){
                    return {};
                }
            }
            stack.pop_back();
            if(!stack.empty()){
                stack.back().minimum = std::min(stack.back().minimum, minimum);
            }
        }
    }
    std::vector<int> answer;
    answer.reserve(static_cast<std::size_t>(last - first));
    for(int v = 0; v < vertex_count; ++v){
        if(first <= order[v] && order[v] < last) answer.push_back(v);
    }
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_STRONGLY_CONNECTED_UNIQUE_SINK_SCC_VERTICES_HPP_INCLUDED
