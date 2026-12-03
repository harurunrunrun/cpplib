#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_DECOMPOSITION_LOWLINK_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_DECOMPOSITION_LOWLINK_HPP_INCLUDED

#include <algorithm>
#include <cstdint>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

struct LowlinkResult{
    std::vector<int> ord;
    std::vector<int> low;
    std::vector<int> articulation;
    std::vector<int> bridges;
};

namespace lowlink_detail{

class Adjacency{
    std::vector<std::uint32_t> offsets;
    std::vector<std::pair<int, int>> neighbors;
public:
    Adjacency(int n, const std::vector<std::pair<int, int>>& edges, const char* error){
        if(n < 0) throw std::runtime_error(error);
        if(edges.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())){
            throw std::length_error("lowlink edge index exceeds int range");
        }
        offsets.resize(static_cast<std::size_t>(n) + 1);
        for(const auto& [from, to]: edges){
            if(from < 0 || from >= n || to < 0 || to >= n)[[unlikely]]{
                throw std::runtime_error(error);
            }
            ++offsets[from + 1];
            ++offsets[to + 1];
        }
        std::partial_sum(offsets.begin(), offsets.end(), offsets.begin());
        neighbors.resize(offsets.back());
        auto cursor = offsets;
        for(int id = 0; id < static_cast<int>(edges.size()); ++id){
            const auto [from, to] = edges[id];
            neighbors[cursor[from]++] = {to, id};
            neighbors[cursor[to]++] = {from, id};
        }
    }

    int size() const{ return static_cast<int>(offsets.size() - 1); }
    std::size_t edge_count() const{ return neighbors.size() / 2; }

    std::span<const std::pair<int, int>> operator[](int v) const{
        return std::span<const std::pair<int, int>>(neighbors).subspan(
            offsets[v], offsets[v + 1] - offsets[v]
        );
    }
};

template<bool CollectBridges, class Root, class Edge, class Boundary>
LowlinkResult traverse(const Adjacency& graph, Root on_root, Edge on_edge, Boundary on_boundary){
    const int n = graph.size();
    LowlinkResult result;
    result.ord.assign(n, -1);
    result.low.resize(n);
    std::vector<unsigned char> cut(n), bridge;
    if constexpr(CollectBridges) bridge.resize(graph.edge_count());
    int timer = 0;

    struct Frame{
        int vertex;
        int incoming;
        std::uint32_t next;
        int children;
    };
    std::vector<Frame> stack;
    stack.reserve(n);
    const auto enter = [&](int vertex, int incoming){
        result.ord[vertex] = result.low[vertex] = timer++;
        stack.push_back({vertex, incoming, 0, 0});
    };
    for(int root = 0; root < n; ++root){
        if(result.ord[root] != -1) continue;
        on_root(root);
        enter(root, -1);
        while(!stack.empty()){
            auto& frame = stack.back();
            const auto adjacent = graph[frame.vertex];
            if(frame.next < adjacent.size()){
                const auto [to, id] = adjacent[frame.next++];
                if(id == frame.incoming) continue;
                if(result.ord[to] == -1){
                    ++frame.children;
                    on_edge(id);
                    enter(to, id);
                }else if(result.ord[to] < result.ord[frame.vertex]){
                    result.low[frame.vertex] = std::min(result.low[frame.vertex], result.ord[to]);
                    on_edge(id);
                }
                continue;
            }

            const auto completed = frame;
            stack.pop_back();
            if(stack.empty()){
                cut[completed.vertex] = completed.children >= 2;
                continue;
            }
            const auto& parent = stack.back();
            const int low = result.low[completed.vertex];
            result.low[parent.vertex] = std::min(result.low[parent.vertex], low);
            if(result.ord[parent.vertex] > low) continue;
            if(parent.incoming != -1) cut[parent.vertex] = 1;
            if constexpr(CollectBridges){
                if(result.ord[parent.vertex] < low) bridge[completed.incoming] = 1;
            }
            on_boundary(completed.incoming);
        }
    }
    for(int vertex = 0; vertex < n; ++vertex){
        if(cut[vertex]) result.articulation.push_back(vertex);
    }
    if constexpr(CollectBridges){
        for(int id = 0; id < static_cast<int>(bridge.size()); ++id){
            if(bridge[id]) result.bridges.push_back(id);
        }
    }
    return result;
}

inline LowlinkResult analyze(const Adjacency& graph){
    const auto ignore = [](int){};
    return traverse<true>(graph, ignore, ignore, ignore);
}

} // namespace lowlink_detail

inline LowlinkResult lowlink(int n, const std::vector<std::pair<int, int>>& edges){
    const lowlink_detail::Adjacency graph(n, edges,
        "library assertion fault: range violation (lowlink).");
    return lowlink_detail::analyze(graph);
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_DECOMPOSITION_LOWLINK_HPP_INCLUDED
