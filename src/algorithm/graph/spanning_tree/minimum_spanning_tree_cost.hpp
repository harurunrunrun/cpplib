#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SPANNING_TREE_MINIMUM_SPANNING_TREE_COST_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SPANNING_TREE_MINIMUM_SPANNING_TREE_COST_HPP_INCLUDED

#include <limits>
#include <stdexcept>
#include <vector>

#include "kruskal_mst.hpp"

inline long long minimum_spanning_tree_cost(
    int vertex_count,
    const std::vector<KruskalEdge<long long>>& edges
){
    __int128_t cost = 0;
    const bool connected = kruskal_mst_internal::select_forest(vertex_count, edges,
        [&cost](int, long long weight){ cost += weight; });
    if(!connected)[[unlikely]]{
        throw std::invalid_argument(
            "minimum_spanning_tree_cost disconnected graph"
        );
    }
    if(cost < std::numeric_limits<long long>::min() ||
       cost > std::numeric_limits<long long>::max())[[unlikely]]{
        throw std::overflow_error("minimum_spanning_tree_cost overflow");
    }
    return static_cast<long long>(cost);
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SPANNING_TREE_MINIMUM_SPANNING_TREE_COST_HPP_INCLUDED
