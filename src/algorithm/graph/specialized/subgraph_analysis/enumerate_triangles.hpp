#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SPECIALIZED_SUBGRAPH_ANALYSIS_ENUMERATE_TRIANGLES_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SPECIALIZED_SUBGRAPH_ANALYSIS_ENUMERATE_TRIANGLES_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

template<class Callback>
long long enumerate_triangles(
    int vertex_count,
    const std::vector<std::pair<int, int>>& edges,
    Callback&& callback
){
    if(vertex_count < 0)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: range violation (enumerate_triangles vertex_count)."
        );
    }
    std::vector<int> degree(static_cast<std::size_t>(vertex_count), 0);
    for(const auto& [left, right]: edges){
        if(left < 0 || vertex_count <= left || right < 0 || vertex_count <= right ||
           left == right)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: invalid edge (enumerate_triangles)."
            );
        }
        ++degree[static_cast<std::size_t>(left)];
        ++degree[static_cast<std::size_t>(right)];
    }

    const auto less_vertex = [&](int left, int right){
        if(degree[static_cast<std::size_t>(left)] !=
           degree[static_cast<std::size_t>(right)]){
            return degree[static_cast<std::size_t>(left)] <
                degree[static_cast<std::size_t>(right)];
        }
        return left < right;
    };

    const auto orient = [&](int left, int right){
        if(!less_vertex(left, right)) std::swap(left, right);
        return std::pair{left, right};
    };
    std::vector<std::size_t> offset(static_cast<std::size_t>(vertex_count) + 1);
    for(const auto& [left, right]: edges){
        ++offset[static_cast<std::size_t>(orient(left, right).first) + 1];
    }
    std::partial_sum(offset.begin(), offset.end(), offset.begin());
    std::vector<int> adjacent(edges.size());
    for(const auto& [left, right]: edges){
        const auto [from, to] = orient(left, right);
        adjacent[offset[from]++] = to;
    }
    std::move_backward(offset.begin(), offset.end() - 1, offset.end());
    offset.front() = 0;
    const auto outgoing = [&](int vertex){
        return std::span<const int>(adjacent).subspan(offset[vertex], offset[vertex + 1] - offset[vertex]);
    };

    std::vector<int> marked(static_cast<std::size_t>(vertex_count), -1);
    long long triangle_count = 0;
    for(int first = 0; first < vertex_count; ++first){
        const auto neighbors = outgoing(first);
        for(int neighbor: neighbors) marked[neighbor] = first;
        for(int second: neighbors){
            for(int third: outgoing(second)){
                if(marked[third] != first) continue;
                int a = first, b = second, c = third;
                if(a > b) std::swap(a, b);
                if(b > c) std::swap(b, c);
                if(a > b) std::swap(a, b);
                callback(a, b, c);
                ++triangle_count;
            }
        }
    }
    return triangle_count;
}

inline long long count_triangles(
    int vertex_count,
    const std::vector<std::pair<int, int>>& edges
){
    return enumerate_triangles(vertex_count, edges, [](int, int, int){});
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SPECIALIZED_SUBGRAPH_ANALYSIS_ENUMERATE_TRIANGLES_HPP_INCLUDED
