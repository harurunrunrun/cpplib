#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_COMPONENTS_CONNECTED_COMPONENTS_OF_COMPLEMENT_GRAPH_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_COMPONENTS_CONNECTED_COMPONENTS_OF_COMPLEMENT_GRAPH_HPP_INCLUDED

#include <cstddef>
#include <stdexcept>
#include <vector>

struct ComplementConnectedComponentsResult{
    std::vector<int> component_id;
    std::vector<std::vector<int>> groups;
};

inline ComplementConnectedComponentsResult connected_components_of_complement_graph(
    const std::vector<std::vector<int>>& graph
){
    const int n = static_cast<int>(graph.size());
    for(const auto& edges: graph){
        for(int to: edges){
            if(to < 0 || n <= to)[[unlikely]]{
                throw std::runtime_error(
                    "library assertion fault: range violation "
                    "(connected_components_of_complement_graph)."
                );
            }
        }
    }

    ComplementConnectedComponentsResult result;
    result.component_id.assign(static_cast<std::size_t>(n), -1);
    std::vector<int> remaining;
    remaining.reserve(static_cast<std::size_t>(n));
    for(int vertex = 0; vertex < n; ++vertex) remaining.push_back(vertex);

    std::vector<int> marked(static_cast<std::size_t>(n), -1);
    while(!remaining.empty()){
        const int start = remaining.back();
        remaining.pop_back();
        const int component = static_cast<int>(result.groups.size());
        auto& group = result.groups.emplace_back(1, start);
        result.component_id[static_cast<std::size_t>(start)] = component;

        for(std::size_t head = 0; head < group.size() && !remaining.empty(); ++head){
            const int vertex = group[head];
            for(int to: graph[static_cast<std::size_t>(vertex)]){
                marked[static_cast<std::size_t>(to)] = vertex;
            }

            std::size_t kept = 0;
            for(int candidate: remaining){
                if(marked[static_cast<std::size_t>(candidate)] == vertex){
                    remaining[kept++] = candidate;
                }else{
                    result.component_id[static_cast<std::size_t>(candidate)] = component;
                    group.push_back(candidate);
                }
            }
            remaining.resize(kept);
        }
    }
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_COMPONENTS_CONNECTED_COMPONENTS_OF_COMPLEMENT_GRAPH_HPP_INCLUDED
