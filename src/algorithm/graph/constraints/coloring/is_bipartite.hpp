#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_CONSTRAINTS_COLORING_IS_BIPARTITE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_CONSTRAINTS_COLORING_IS_BIPARTITE_HPP_INCLUDED

#include <algorithm>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

inline bool is_bipartite(
    int vertex_count,
    const std::vector<std::pair<int, int>>& edges
){
    if(vertex_count < 0)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: range violation "
            "(is_bipartite)."
        );
    }
    bool has_self_loop = false;
    std::vector<std::size_t> offset(static_cast<std::size_t>(vertex_count) + 1);
    for(const auto& [left, right]: edges){
        if(left < 0 || vertex_count <= left || right < 0 || vertex_count <= right)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation "
                "(is_bipartite)."
            );
        }
        has_self_loop |= left == right;
        ++offset[static_cast<std::size_t>(left) + 1];
        ++offset[static_cast<std::size_t>(right) + 1];
    }
    if(has_self_loop) return false;
    std::partial_sum(offset.begin(), offset.end(), offset.begin());
    std::vector<int> graph(offset.back());
    for(const auto& [left, right]: edges){
        graph[offset[static_cast<std::size_t>(left)]++] = right;
        graph[offset[static_cast<std::size_t>(right)]++] = left;
    }
    std::move_backward(offset.begin(), offset.end() - 1, offset.end());
    offset.front() = 0;

    std::vector<signed char> color(static_cast<std::size_t>(vertex_count), -1);
    std::vector<int> queue(static_cast<std::size_t>(vertex_count));
    int head = 0;
    int tail = 0;
    for(int start = 0; start < vertex_count; start++){
        if(color[static_cast<std::size_t>(start)] != -1) continue;
        color[static_cast<std::size_t>(start)] = 0;
        queue[static_cast<std::size_t>(tail++)] = start;
        while(head < tail){
            const int vertex = queue[static_cast<std::size_t>(head++)];
            for(std::size_t edge = offset[static_cast<std::size_t>(vertex)];
                edge < offset[static_cast<std::size_t>(vertex) + 1]; ++edge){
                const int to = graph[edge];
                if(color[static_cast<std::size_t>(to)] == -1){
                    color[static_cast<std::size_t>(to)] =
                        static_cast<signed char>(color[static_cast<std::size_t>(vertex)] ^ 1);
                    queue[static_cast<std::size_t>(tail++)] = to;
                }else if(color[static_cast<std::size_t>(to)] ==
                         color[static_cast<std::size_t>(vertex)]){
                    return false;
                }
            }
        }
    }
    return true;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_CONSTRAINTS_COLORING_IS_BIPARTITE_HPP_INCLUDED
