#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_STRONGLY_CONNECTED_INCREMENTAL_SCC_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_STRONGLY_CONNECTED_INCREMENTAL_SCC_HPP_INCLUDED

#include <algorithm>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace incremental_scc_internal{

struct Edge{
    int index;
    int from;
    int to;
};

inline bool assign_functional_merge_times(
    int vertex_count,
    std::span<const Edge> edges,
    std::vector<int>& merge_time
){
    if(edges.size() > static_cast<std::size_t>(vertex_count)) return false;
    std::vector<int> outgoing(vertex_count, -1);
    for(std::size_t index = 0; index < edges.size(); ++index){
        int& edge_index = outgoing[edges[index].from];
        if(edge_index != -1) return false;
        edge_index = static_cast<int>(index);
    }

    // With at most one outgoing edge, only directed cycles can merge.
    // Mark each vertex with the start of the walk that first reached it.
    std::vector<int> walk(vertex_count, -1);
    for(int start = 0; start < vertex_count; ++start){
        if(walk[start] != -1) continue;
        int vertex = start;
        while(vertex != -1 && walk[vertex] == -1){
            walk[vertex] = start;
            const int edge_index = outgoing[vertex];
            vertex = edge_index == -1 ? -1 : edges[edge_index].to;
        }
        if(vertex == -1 || walk[vertex] != start) continue;

        const int cycle_start = vertex;
        int last_time = 0;
        do{
            const Edge& edge = edges[outgoing[vertex]];
            last_time = std::max(last_time, edge.index + 1);
            vertex = edge.to;
        }while(vertex != cycle_start);
        do{
            const Edge& edge = edges[outgoing[vertex]];
            merge_time[edge.index] = last_time;
            vertex = edge.to;
        }while(vertex != cycle_start);
    }
    return true;
}

inline std::vector<int> strongly_connected_components(
    int vertex_count,
    std::span<const Edge> edges,
    int prefix_length
){
    std::vector<int> offset(static_cast<std::size_t>(vertex_count) + 1);
    for(const Edge& edge: edges){
        if(edge.index < prefix_length) ++offset[edge.from + 1];
    }
    std::partial_sum(offset.begin(), offset.end(), offset.begin());
    std::vector<int> graph(offset.back());
    for(const Edge& edge: edges){
        if(edge.index < prefix_length) graph[offset[edge.from]++] = edge.to;
    }
    std::move_backward(offset.begin(), offset.end() - 1, offset.end());
    offset.front() = 0;

    struct Frame{
        int vertex;
        int next_edge;
    };
    // A vertex is unseen at -1, active at its discovery index, or assigned at -2 - id.
    std::vector<int> state(vertex_count, -1), low(vertex_count), active;
    std::vector<Frame> stack;
    int discovery_count = 0;
    int component_count = 0;
    const auto enter = [&](int vertex){
        state[vertex] = low[vertex] = discovery_count++;
        active.push_back(vertex);
        stack.push_back({vertex, offset[vertex]});
    };
    for(int start = 0; start < vertex_count; ++start){
        if(state[start] != -1) continue;
        enter(start);
        while(!stack.empty()){
            auto& frame = stack.back();
            const int vertex = frame.vertex;
            if(frame.next_edge != offset[vertex + 1]){
                const int to = graph[frame.next_edge++];
                if(state[to] == -1) enter(to);
                else if(state[to] >= 0) low[vertex] = std::min(low[vertex], state[to]);
                continue;
            }
            if(low[vertex] == state[vertex]){
                const int component = -2 - component_count++;
                int member;
                do{
                    member = active.back();
                    active.pop_back();
                    state[member] = component;
                }while(member != vertex);
            }
            stack.pop_back();
            if(!stack.empty()){
                const int parent = stack.back().vertex;
                low[parent] = std::min(low[parent], low[vertex]);
            }
        }
    }
    for(int& vertex: state) vertex = -2 - vertex;
    return state;
}

} // namespace incremental_scc_internal

inline std::vector<int> incremental_scc(
    int vertex_count,
    const std::vector<std::pair<int, int>>& added_edges
){
    constexpr const char* message =
        "library assertion fault: range violation (incremental_scc).";
    if(vertex_count < 0)[[unlikely]] throw std::runtime_error(message);
    if(vertex_count == std::numeric_limits<int>::max())[[unlikely]]{
        throw std::length_error("incremental_scc has too many vertices");
    }
    if(added_edges.size() >=
       static_cast<std::size_t>(std::numeric_limits<int>::max()))[[unlikely]]{
        throw std::length_error("incremental_scc has too many edges");
    }
    using incremental_scc_internal::Edge;
    const int edge_count = static_cast<int>(added_edges.size());
    std::vector<int> merge_time(edge_count, edge_count + 1);
    std::vector<Edge> records;
    records.reserve(added_edges.size());
    for(int index = 0; index < edge_count; ++index){
        const auto [from, to] = added_edges[index];
        if(from < 0 || vertex_count <= from ||
           to < 0 || vertex_count <= to)[[unlikely]]{
            throw std::runtime_error(message);
        }
        if(from == to) merge_time[index] = index + 1;
        else records.push_back({index, from, to});
    }
    if(records.size() >= 4096 && records.size() >= static_cast<std::size_t>(vertex_count) / 2){
        if(incremental_scc_internal::assign_functional_merge_times(
            vertex_count, records, merge_time
        )){
            return merge_time;
        }
        // Edges between final SCCs can never be internal at an earlier time.
        const auto final_component = incremental_scc_internal::strongly_connected_components(
            vertex_count, records, edge_count);
        std::erase_if(records, [&](const Edge& edge){
            return final_component[edge.from] != final_component[edge.to];
        });
    }
    if(records.empty()) return merge_time;

    struct LocalIndex{
        int epoch = 0;
        int index = 0;
    };
    std::vector<LocalIndex> new_index(vertex_count);
    int epoch = 0;
    const auto divide = [&](auto&& self, std::span<Edge> data,
                            int left_time, int right_time) -> void{
        if(data.empty() || right_time == left_time + 1) return;
        const int middle_time = left_time + (right_time - left_time) / 2;
        ++epoch;
        int local_vertex_count = 0;
        const auto index_of = [&](int vertex){
            auto& entry = new_index[vertex];
            if(entry.epoch != epoch) entry = {epoch, local_vertex_count++};
            return entry.index;
        };
        for(Edge& edge: data){
            edge.from = index_of(edge.from);
            edge.to = index_of(edge.to);
        }

        std::size_t left_size;
        {
            const auto component = incremental_scc_internal::strongly_connected_components(
                local_vertex_count, data, middle_time);
            const auto split = std::partition(data.begin(), data.end(), [&](const Edge& edge){
                return edge.index < middle_time && component[edge.from] == component[edge.to];
            });
            left_size = static_cast<std::size_t>(split - data.begin());
            for(const Edge& edge: data.first(left_size)) merge_time[edge.index] = middle_time;
            for(Edge& edge: data.subspan(left_size)){
                edge.from = component[edge.from];
                edge.to = component[edge.to];
            }
        }
        self(self, data.first(left_size), left_time, middle_time);
        self(self, data.subspan(left_size), middle_time, right_time);
    };
    divide(divide, records, 0, edge_count + 1);
    return merge_time;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_STRONGLY_CONNECTED_INCREMENTAL_SCC_HPP_INCLUDED
