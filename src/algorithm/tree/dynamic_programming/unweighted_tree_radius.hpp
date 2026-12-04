#ifndef CPPLIB_SRC_ALGORITHM_TREE_DYNAMIC_PROGRAMMING_UNWEIGHTED_TREE_RADIUS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_TREE_DYNAMIC_PROGRAMMING_UNWEIGHTED_TREE_RADIUS_HPP_INCLUDED

#include <algorithm>
#include <numeric>
#include <stdexcept>
#include <tuple>
#include <utility>
#include <vector>

inline int unweighted_tree_radius(
    int vertex_count,
    const std::vector<std::pair<int, int>>& edges
){
    if(vertex_count < 0)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: range violation (unweighted_tree_radius)."
        );
    }
    if(edges.size() != static_cast<std::size_t>(vertex_count == 0 ? 0 : vertex_count - 1))[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: not a tree (unweighted_tree_radius)."
        );
    }
    if(vertex_count == 0) return 0;
    std::vector<std::size_t> offset(static_cast<std::size_t>(vertex_count) + 1);
    for(const auto& [left, right]: edges){
        if(left < 0 || vertex_count <= left || right < 0 || vertex_count <= right)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (unweighted_tree_radius)."
            );
        }
        ++offset[static_cast<std::size_t>(left) + 1];
        ++offset[static_cast<std::size_t>(right) + 1];
    }
    std::partial_sum(offset.begin(), offset.end(), offset.begin());
    std::vector<int> graph(offset.back());
    for(const auto& [left, right]: edges){
        graph[offset[left]++] = right;
        graph[offset[right]++] = left;
    }
    std::move_backward(offset.begin(), offset.end() - 1, offset.end());
    offset.front() = 0;

    std::vector<int> distance(static_cast<std::size_t>(vertex_count));
    std::vector<int> queue(static_cast<std::size_t>(vertex_count));
    auto farthest = [&](int start){
        std::fill(distance.begin(), distance.end(), -1);
        distance[static_cast<std::size_t>(start)] = 0;
        queue[0] = start;
        int reached_count = 1;
        int result = start;
        for(int current = 0; current < reached_count; ++current){
            const int vertex = queue[current];
            if(distance[static_cast<std::size_t>(result)] <
               distance[static_cast<std::size_t>(vertex)]) result = vertex;
            for(std::size_t edge = offset[vertex]; edge < offset[vertex + 1]; ++edge){
                const int to = graph[edge];
                if(distance[static_cast<std::size_t>(to)] != -1) continue;
                distance[static_cast<std::size_t>(to)] =
                    distance[static_cast<std::size_t>(vertex)] + 1;
                queue[reached_count++] = to;
            }
        }
        return std::tuple<int, int, int>{
            result, distance[static_cast<std::size_t>(result)], reached_count
        };
    };
    const auto [endpoint, ignored_distance, reached_count] = farthest(0);
    (void)ignored_distance;
    if(reached_count != vertex_count)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: not a tree (unweighted_tree_radius)."
        );
    }
    const auto [ignored_endpoint, diameter, ignored_count] = farthest(endpoint);
    (void)ignored_endpoint;
    (void)ignored_count;
    return (diameter + 1) / 2;
}

#endif  // CPPLIB_SRC_ALGORITHM_TREE_DYNAMIC_PROGRAMMING_UNWEIGHTED_TREE_RADIUS_HPP_INCLUDED
