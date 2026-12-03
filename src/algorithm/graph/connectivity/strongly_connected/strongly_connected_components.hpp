#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_STRONGLY_CONNECTED_STRONGLY_CONNECTED_COMPONENTS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_STRONGLY_CONNECTED_STRONGLY_CONNECTED_COMPONENTS_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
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

struct Frame{
    int vertex;
    std::size_t next_edge;
};

template<class ValidateEdge>
std::pair<std::vector<int>, bool> finishing_order(
    const std::vector<std::vector<int>>& graph, ValidateEdge validate_edge
){
    std::vector<unsigned char> state(graph.size());
    std::vector<int> order;
    order.reserve(graph.size());
    std::vector<Frame> stack;
    stack.reserve(graph.size());
    bool has_cycle = false;
    const auto enter = [&](int v){
        state[v] = 1;
        stack.push_back({v, 0});
    };
    for(int start = 0; start < static_cast<int>(graph.size()); ++start){
        if(state[start] != 0) continue;
        enter(start);
        while(!stack.empty()){
            auto& frame = stack.back();
            const int v = frame.vertex;
            std::size_t next_edge = frame.next_edge;
            const auto& row = graph[v];
            while(next_edge < row.size()){
                const int to = row[next_edge];
                validate_edge(to);
                const auto status = state[to];
                if(status == 0) break;
                if(!has_cycle && status == 1 && to != v) has_cycle = true;
                ++next_edge;
            }
            if(next_edge == row.size()){
                state[v] = 2;
                order.push_back(v);
                stack.pop_back();
            }else{
                frame.next_edge = next_edge + 1;
                enter(row[next_edge]);
            }
        }
    }
    return {std::move(order), has_cycle};
}

template<bool StoreGroups = true>
StronglyConnectedComponentsResult singleton_components(const std::vector<int>& order){
    const int n = static_cast<int>(order.size());
    StronglyConnectedComponentsResult result{n, std::vector<int>(n), {}};
    if constexpr(StoreGroups) result.groups.reserve(n);
    for(int id = 0; id < n; ++id){
        const int vertex = order[n - 1 - id];
        result.id[vertex] = id;
        if constexpr(StoreGroups) result.groups.push_back({vertex});
    }
    return result;
}

class ReverseAdjacency{
    std::vector<std::size_t> offsets_;
    std::vector<int> sources_;

public:
    explicit ReverseAdjacency(const std::vector<std::vector<int>>& graph)
        : offsets_(graph.size() + 1){
        for(const auto& edges: graph){
            for(int to: edges){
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

template<bool StoreGroups>
StronglyConnectedComponentsResult find_components(const std::vector<std::vector<int>>& graph){
    if(graph.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))[[unlikely]]{
        throw std::length_error("SCC graph is too large");
    }
    const int n = static_cast<int>(graph.size());
    const auto [order, has_cycle] = finishing_order(graph, [n](int to){
        if(to < 0 || n <= to)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (strongly_connected_components).");
        }
    });
    if(!has_cycle) return singleton_components<StoreGroups>(order);
    const ReverseAdjacency reverse_graph(graph);
    StronglyConnectedComponentsResult result{0, {}, {}};
    result.id.assign(n, -1);
    std::vector<Frame> stack;
    stack.reserve(n);
    for(auto iterator = order.rbegin(); iterator != order.rend(); ++iterator){
        const int start = *iterator;
        if(result.id[start] != -1) continue;
        const int id = result.count++;
        if constexpr(StoreGroups) result.groups.emplace_back();
        const auto enter = [&](int v){
            result.id[v] = id;
            if constexpr(StoreGroups) result.groups.back().push_back(v);
            stack.push_back({v, 0});
        };
        enter(start);
        while(!stack.empty()){
            auto& frame = stack.back();
            std::size_t next_edge = frame.next_edge;
            const auto row = reverse_graph[frame.vertex];
            while(next_edge < row.size() && result.id[row[next_edge]] != -1) ++next_edge;
            if(next_edge == row.size()) stack.pop_back();
            else{
                frame.next_edge = next_edge + 1;
                enter(row[next_edge]);
            }
        }
    }
    return result;
}

}  // namespace strongly_connected_components_detail

inline StronglyConnectedComponentsResult strongly_connected_components(const std::vector<std::vector<int>>& graph){
    return strongly_connected_components_detail::find_components<true>(graph);
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_STRONGLY_CONNECTED_STRONGLY_CONNECTED_COMPONENTS_HPP_INCLUDED
