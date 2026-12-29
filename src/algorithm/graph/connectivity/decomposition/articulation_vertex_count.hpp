#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_DECOMPOSITION_ARTICULATION_VERTEX_COUNT_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_DECOMPOSITION_ARTICULATION_VERTEX_COUNT_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

inline int articulation_vertex_count(
    int vertex_count,
    const std::vector<std::pair<int, int>>& edges
){
    constexpr const char* error = "library assertion fault: range violation (lowlink).";
    if(vertex_count < 0) throw std::runtime_error(error);
    if(edges.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())){
        throw std::length_error("lowlink edge index exceeds int range");
    }
    if(edges.empty()) return 0;

    // Start with cumulative end positions, then fill backwards to obtain starts.
    // Twice the maximum signed edge count fits in unsigned.
    std::vector<unsigned> offset(static_cast<std::size_t>(vertex_count) + 1);
    for(const auto& [u, v]: edges){
        if(u < 0 || u >= vertex_count || v < 0 || v >= vertex_count)[[unlikely]]{
            throw std::runtime_error(error);
        }
        if(u == v) continue;
        ++offset[u];
        ++offset[v];
    }
    for(std::size_t v = 1; v < offset.size(); ++v) offset[v] += offset[v - 1];
    std::vector<int> adjacent(offset.back());
    for(const auto& [u, v]: edges){
        if(u == v) continue;
        adjacent[--offset[u]] = v;
        adjacent[--offset[v]] = u;
    }

    struct Frame{
        unsigned next;
        int vertex;
        int low;
        bool cut;
    };
    std::vector<Frame> stack;
    stack.reserve(std::min(static_cast<std::size_t>(vertex_count), edges.size() + 1));
    std::vector<int> order(vertex_count, -1);
    int timer = 0, answer = 0;
    const auto enter = [&](int v){
        order[v] = timer;
        stack.push_back({offset[v], v, timer++, false});
    };
    for(int root = 0; root < vertex_count; ++root){
        if(order[root] != -1 || offset[root] == offset[root + 1]) continue;
        int children = 0;
        enter(root);
        while(!stack.empty()){
            auto& frame = stack.back();
            if(frame.next < offset[frame.vertex + 1]){
                const int to = adjacent[frame.next++];
                if(order[to] == -1){
                    if(frame.vertex == root) ++children;
                    // A leaf cannot lower its parent's low value.
                    if(offset[to + 1] - offset[to] == 1){
                        order[to] = timer++;
                        frame.cut = true;
                    }else{
                        enter(to);
                    }
                }else{
                    // Including the parent edge caps low at the parent's order.
                    // This preserves the >= test for cuts, unlike the > test for bridges.
                    frame.low = std::min(frame.low, order[to]);
                }
                continue;
            }
            const int low = frame.low;
            answer += frame.vertex == root ? children >= 2 : frame.cut;
            stack.pop_back();
            if(stack.empty()) break;
            auto& parent = stack.back();
            parent.low = std::min(parent.low, low);
            if(low >= order[parent.vertex]) parent.cut = true;
        }
    }
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_DECOMPOSITION_ARTICULATION_VERTEX_COUNT_HPP_INCLUDED
