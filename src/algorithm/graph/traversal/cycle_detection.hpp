#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_TRAVERSAL_CYCLE_DETECTION_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_TRAVERSAL_CYCLE_DETECTION_HPP_INCLUDED

#include <algorithm>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

struct CycleDetectionResult{
    std::vector<int> vertices;
    std::vector<int> edges;
};

namespace cycle_detection_detail{

struct EdgeAdjacency{
    std::vector<std::size_t> offset;
    std::vector<int> edge_ids;

    EdgeAdjacency(
        int vertex_count,
        const std::vector<std::pair<int, int>>& edges,
        bool undirected,
        const char* error_message
    ): offset(static_cast<std::size_t>(vertex_count) + 1){
        for(const auto& [from, to]: edges){
            if(from < 0 || vertex_count <= from ||
               to < 0 || vertex_count <= to)[[unlikely]]{
                throw std::runtime_error(error_message);
            }
            ++offset[static_cast<std::size_t>(from) + 1];
            if(undirected) ++offset[static_cast<std::size_t>(to) + 1];
        }
        std::partial_sum(offset.begin(), offset.end(), offset.begin());
        edge_ids.resize(offset.back());
        for(int id = 0; id < static_cast<int>(edges.size()); ++id){
            const auto [from, to] = edges[static_cast<std::size_t>(id)];
            edge_ids[offset[static_cast<std::size_t>(from)]++] = id;
            if(undirected){
                edge_ids[offset[static_cast<std::size_t>(to)]++] = id;
            }
        }
        std::move_backward(offset.begin(), offset.end() - 1, offset.end());
        offset.front() = 0;
    }
};

}  // namespace cycle_detection_detail

inline CycleDetectionResult directed_cycle_with_edges(
    int n,
    const std::vector<std::pair<int, int>>& edges
){
    if(n < 0 || edges.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))[[unlikely]]{
        throw std::runtime_error("library assertion fault: range violation (directed_cycle_with_edges).");
    }
    const cycle_detection_detail::EdgeAdjacency graph(
        n, edges, false,
        "library assertion fault: range violation (directed_cycle_with_edges)."
    );

    std::vector<char> color(static_cast<std::size_t>(n), 0);
    std::vector<int> parent(static_cast<std::size_t>(n), -1);
    std::vector<int> parent_edge(static_cast<std::size_t>(n), -1);
    std::vector<std::size_t> next_edge = graph.offset;
    std::vector<int> stack;
    CycleDetectionResult result;
    for(int root = 0; root < n && result.edges.empty(); ++root){
        if(color[static_cast<std::size_t>(root)] != 0) continue;
        color[static_cast<std::size_t>(root)] = 1;
        stack.push_back(root);
        while(!stack.empty() && result.edges.empty()){
            const int vertex = stack.back();
            auto& index = next_edge[static_cast<std::size_t>(vertex)];
            if(index == graph.offset[static_cast<std::size_t>(vertex) + 1]){
                color[static_cast<std::size_t>(vertex)] = 2;
                stack.pop_back();
                continue;
            }
            const int id = graph.edge_ids[index++];
            const int to = edges[static_cast<std::size_t>(id)].second;
            if(color[static_cast<std::size_t>(to)] == 0){
                parent[static_cast<std::size_t>(to)] = vertex;
                parent_edge[static_cast<std::size_t>(to)] = id;
                color[static_cast<std::size_t>(to)] = 1;
                stack.push_back(to);
            }else if(color[static_cast<std::size_t>(to)] == 1){
                for(int x = vertex; x != to; x = parent[static_cast<std::size_t>(x)]){
                    result.vertices.push_back(x);
                    result.edges.push_back(parent_edge[static_cast<std::size_t>(x)]);
                }
                result.vertices.push_back(to);
                std::reverse(result.vertices.begin(), result.vertices.end());
                std::reverse(result.edges.begin(), result.edges.end());
                result.edges.push_back(id);
            }
        }
    }
    return result;
}

inline std::vector<int> directed_cycle(const std::vector<std::vector<int>>& graph){
    if(graph.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))[[unlikely]]{
        throw std::runtime_error("library assertion fault: too many vertices (directed_cycle).");
    }
    const int n = static_cast<int>(graph.size());
    std::vector<std::pair<int, int>> edges;
    for(int from = 0; from < n; ++from){
        const auto& adjacent = graph[static_cast<std::size_t>(from)];
        if(adjacent.size() >
           static_cast<std::size_t>(std::numeric_limits<int>::max()) - edges.size())[[unlikely]]{
            throw std::runtime_error("library assertion fault: too many edges (directed_cycle).");
        }
        for(int to: adjacent){
            if(to < 0 || n <= to)[[unlikely]]{
                throw std::runtime_error("library assertion fault: range violation (directed_cycle).");
            }
            edges.push_back({from, to});
        }
    }
    return directed_cycle_with_edges(n, edges).vertices;
}

inline bool has_directed_cycle(const std::vector<std::vector<int>>& graph){
    return !directed_cycle(graph).empty();
}

inline CycleDetectionResult undirected_cycle_with_edges(
    int n,
    const std::vector<std::pair<int, int>>& edges
){
    if(n < 0 || edges.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))[[unlikely]]{
        throw std::runtime_error("library assertion fault: range violation (undirected_cycle_with_edges).");
    }
    const cycle_detection_detail::EdgeAdjacency graph(
        n, edges, true,
        "library assertion fault: range violation (undirected_cycle_with_edges)."
    );

    std::vector<char> color(static_cast<std::size_t>(n), 0);
    std::vector<int> parent(static_cast<std::size_t>(n), -1);
    std::vector<int> parent_edge(static_cast<std::size_t>(n), -1);
    std::vector<std::size_t> next_edge = graph.offset;
    std::vector<int> stack;
    CycleDetectionResult result;
    for(int root = 0; root < n && result.edges.empty(); ++root){
        if(color[static_cast<std::size_t>(root)] != 0) continue;
        color[static_cast<std::size_t>(root)] = 1;
        stack.push_back(root);
        while(!stack.empty() && result.edges.empty()){
            const int vertex = stack.back();
            auto& index = next_edge[static_cast<std::size_t>(vertex)];
            if(index == graph.offset[static_cast<std::size_t>(vertex) + 1]){
                color[static_cast<std::size_t>(vertex)] = 2;
                stack.pop_back();
                continue;
            }
            const int id = graph.edge_ids[index++];
            const auto [from, other] = edges[static_cast<std::size_t>(id)];
            const int to = from == vertex ? other : from;
            if(id == parent_edge[static_cast<std::size_t>(vertex)]) continue;
            if(color[static_cast<std::size_t>(to)] == 0){
                parent[static_cast<std::size_t>(to)] = vertex;
                parent_edge[static_cast<std::size_t>(to)] = id;
                color[static_cast<std::size_t>(to)] = 1;
                stack.push_back(to);
            }else if(color[static_cast<std::size_t>(to)] == 1){
                for(int x = vertex; x != to; x = parent[static_cast<std::size_t>(x)]){
                    result.vertices.push_back(x);
                    result.edges.push_back(parent_edge[static_cast<std::size_t>(x)]);
                }
                result.vertices.push_back(to);
                std::reverse(result.vertices.begin(), result.vertices.end());
                std::reverse(result.edges.begin(), result.edges.end());
                result.edges.push_back(id);
            }
        }
    }
    return result;
}

inline std::vector<int> undirected_cycle(
    int n,
    const std::vector<std::pair<int, int>>& edges
){
    return undirected_cycle_with_edges(n, edges).vertices;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_TRAVERSAL_CYCLE_DETECTION_HPP_INCLUDED
