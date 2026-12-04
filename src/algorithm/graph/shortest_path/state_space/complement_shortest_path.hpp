#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_STATE_SPACE_COMPLEMENT_SHORTEST_PATH_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_STATE_SPACE_COMPLEMENT_SHORTEST_PATH_HPP_INCLUDED

#include <cstddef>
#include <stdexcept>
#include <vector>

struct ComplementShortestPathResult{
    std::vector<int> dist;
    std::vector<int> parent;
};

namespace complement_shortest_path_detail{

template<class Graph>
ComplementShortestPathResult search(const Graph& graph, int source){
    const int n = static_cast<int>(graph.size());
    ComplementShortestPathResult result;
    result.dist.assign(static_cast<std::size_t>(n), -1);
    result.parent.assign(static_cast<std::size_t>(n), -1);

    std::vector<int> remaining;
    remaining.reserve(static_cast<std::size_t>(n));
    for(int v = 0; v < n; v++){
        if(v != source) remaining.push_back(v);
    }

    std::vector<int> marked(static_cast<std::size_t>(n), -1);
    std::vector<int> queue;
    queue.reserve(static_cast<std::size_t>(n));
    result.dist[static_cast<std::size_t>(source)] = 0;
    queue.push_back(source);

    for(std::size_t head = 0;
        head < queue.size() && !remaining.empty(); ++head){
        const int v = queue[head];
        for(int to: graph[static_cast<std::size_t>(v)]){
            marked[static_cast<std::size_t>(to)] = v;
        }

        std::size_t kept = 0;
        for(int u: remaining){
            if(marked[static_cast<std::size_t>(u)] == v){
                remaining[kept++] = u;
                continue;
            }
            result.dist[static_cast<std::size_t>(u)] = result.dist[static_cast<std::size_t>(v)] + 1;
            result.parent[static_cast<std::size_t>(u)] = v;
            queue.push_back(u);
        }
        remaining.resize(kept);
    }
    return result;
}

}  // namespace complement_shortest_path_detail

inline ComplementShortestPathResult complement_shortest_path(
    const std::vector<std::vector<int>>& graph,
    int source
){
    const int n = static_cast<int>(graph.size());
    if(source < 0 || n <= source)[[unlikely]]{
        throw std::runtime_error("library assertion fault: range violation (complement_shortest_path).");
    }
    for(const auto& edges: graph){
        for(int to: edges){
            if(to < 0 || n <= to)[[unlikely]]{
                throw std::runtime_error("library assertion fault: range violation (complement_shortest_path).");
            }
        }
    }
    return complement_shortest_path_detail::search(graph, source);
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_STATE_SPACE_COMPLEMENT_SHORTEST_PATH_HPP_INCLUDED
