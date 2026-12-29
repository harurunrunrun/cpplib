#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_STATE_SPACE_MINIMUM_FORWARD_OR_JUMP_COST_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_STATE_SPACE_MINIMUM_FORWARD_OR_JUMP_COST_HPP_INCLUDED

#include <array>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

#include "../source/dijkstra.hpp"

template<class Cost>
Cost minimum_forward_or_jump_cost(
    const std::vector<Cost>& forward_cost,
    const std::vector<Cost>& jump_cost,
    const std::vector<int>& jump_target
){
    if(forward_cost.size() != jump_cost.size() ||
       forward_cost.size() != jump_target.size() ||
       forward_cost.size() >=
           static_cast<std::size_t>(std::numeric_limits<int>::max())){
        throw std::runtime_error(
            "library assertion fault: size mismatch "
            "(minimum_forward_or_jump_cost)."
        );
    }

    const int vertex_count = static_cast<int>(forward_cost.size()) + 1;
    for(int vertex = 0; vertex + 1 < vertex_count; ++vertex){
        const std::size_t index = static_cast<std::size_t>(vertex);
        if(forward_cost[index] < Cost{} || jump_cost[index] < Cost{} ||
           jump_target[index] < 0 || vertex_count <= jump_target[index]){
            throw std::runtime_error(
                "library assertion fault: range violation "
                "(minimum_forward_or_jump_cost)."
            );
        }
    }

    // The search stops at the last vertex before requesting its edges.
    const auto outgoing = [&](int vertex){
        const std::size_t index = static_cast<std::size_t>(vertex);
        return std::array<DijkstraEdge<Cost>, 2>{{
            {vertex + 1, forward_cost[index]},
            {jump_target[index], jump_cost[index]}
        }};
    };
    const int target = vertex_count - 1;
    return dijkstra_detail::search<Cost>(
        vertex_count, outgoing, 0, target, std::numeric_limits<Cost>::max() / 4
    ).dist.back();
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_STATE_SPACE_MINIMUM_FORWARD_OR_JUMP_COST_HPP_INCLUDED
