#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_STRONGLY_CONNECTED_STRONGLY_CONNECTED_COMPONENTS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_STRONGLY_CONNECTED_STRONGLY_CONNECTED_COMPONENTS_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <span>
#include <stdexcept>
#include <vector>

struct StronglyConnectedComponentsResult{
    int count;
    std::vector<int> id;
    std::vector<std::vector<int>> groups;

    bool same_component(int first, int second) const{
        const int vertex_count = static_cast<int>(id.size());
        if(first < 0 || vertex_count <= first ||
           second < 0 || vertex_count <= second)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation "
                "(StronglyConnectedComponentsResult::same_component)."
            );
        }
        return id[static_cast<std::size_t>(first)] ==
            id[static_cast<std::size_t>(second)];
    }
};

namespace strongly_connected_components_detail{

class ReverseAdjacency{
    std::vector<std::size_t> offsets_;
    std::vector<int> sources_;

public:
    template<class ValidateEdge>
    ReverseAdjacency(const std::vector<std::vector<int>>& graph, ValidateEdge validate_edge)
        : offsets_(graph.size() + 1){
        for(const auto& edges: graph){
            for(int to: edges){
                validate_edge(to);
                ++offsets_[static_cast<std::size_t>(to) + 1];
            }
        }
        std::partial_sum(offsets_.begin(), offsets_.end(), offsets_.begin());
        sources_.resize(offsets_.back());
        for(std::size_t vertex = 0; vertex < graph.size(); ++vertex){
            for(int to: graph[vertex]){
                sources_[offsets_[static_cast<std::size_t>(to)]++] = static_cast<int>(vertex);
            }
        }
        // Filling the ranges advanced each offset to the end of its range.
        std::move_backward(offsets_.begin(), offsets_.end() - 1, offsets_.end());
        offsets_.front() = 0;
    }

    std::span<const int> operator[](std::size_t vertex) const{
        const std::size_t begin = offsets_[vertex];
        return std::span<const int>(sources_).subspan(begin, offsets_[vertex + 1] - begin);
    }
};

}  // namespace strongly_connected_components_detail

inline StronglyConnectedComponentsResult strongly_connected_components(const std::vector<std::vector<int>>& graph){
    const int n = static_cast<int>(graph.size());
    const strongly_connected_components_detail::ReverseAdjacency reverse_graph(graph, [n](int to){
        if(to < 0 || n <= to)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (strongly_connected_components).");
        }
    });

    std::vector<char> seen(static_cast<std::size_t>(n), 0);
    std::vector<int> order;
    order.reserve(static_cast<std::size_t>(n));
    auto dfs1 = [&](auto&& self, int v) -> void {
        seen[static_cast<std::size_t>(v)] = 1;
        for(int to: graph[static_cast<std::size_t>(v)]){
            if(!seen[static_cast<std::size_t>(to)]) self(self, to);
        }
        order.push_back(v);
    };
    for(int v = 0; v < n; v++){
        if(!seen[static_cast<std::size_t>(v)]) dfs1(dfs1, v);
    }

    StronglyConnectedComponentsResult result;
    result.id.assign(static_cast<std::size_t>(n), -1);
    auto dfs2 = [&](auto&& self, int v, int id) -> void {
        result.id[static_cast<std::size_t>(v)] = id;
        result.groups[static_cast<std::size_t>(id)].push_back(v);
        for(int to: reverse_graph[static_cast<std::size_t>(v)]){
            if(result.id[static_cast<std::size_t>(to)] == -1) self(self, to, id);
        }
    };

    std::reverse(order.begin(), order.end());
    for(int v: order){
        if(result.id[static_cast<std::size_t>(v)] != -1) continue;
        int id = static_cast<int>(result.groups.size());
        result.groups.push_back({});
        dfs2(dfs2, v, id);
    }
    result.count = static_cast<int>(result.groups.size());
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_STRONGLY_CONNECTED_STRONGLY_CONNECTED_COMPONENTS_HPP_INCLUDED
