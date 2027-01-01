#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SPANNING_TREE_SPANNING_TREE_BUDGET_FEASIBLE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SPANNING_TREE_SPANNING_TREE_BUDGET_FEASIBLE_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

#include "kruskal_mst.hpp"

inline bool spanning_tree_budget_feasible(
    int vertex_count,
    const std::vector<KruskalEdge<long long>>& edges,
    long long budget
){
    if(vertex_count < 0)[[unlikely]]{
        throw std::invalid_argument(
            "spanning_tree_budget_feasible negative vertex count"
        );
    }

    for(const auto& edge: edges){
        if(edge.from < 0 || vertex_count <= edge.from ||
           edge.to < 0 || vertex_count <= edge.to)[[unlikely]]{
            throw std::out_of_range(
                "spanning_tree_budget_feasible edge is out of range"
            );
        }
    }
    if(vertex_count <= 1) return budget >= 0;
    if(edges.size() < static_cast<std::size_t>(vertex_count - 1)) return false;

    // Keep the original weights for sorting. Only their sum needs widening.
    __int128_t cost = 0;
    // Equal-cost ties can be reversed because only the total is observable.
    const auto cheaper = [](const auto& a, const auto& b){ return a.cost < b.cost; };
    if(edges.size() <= static_cast<std::size_t>(std::numeric_limits<int>::max()) &&
       std::is_sorted(edges.rbegin(), edges.rend(), cheaper)){
        kruskal_mst_internal::Dsu dsu(vertex_count);
        int remaining = vertex_count - 1;
        for(auto it = edges.rbegin(); it != edges.rend(); ++it){
            if(!dsu.merge(it->from, it->to)) continue;
            cost += it->cost;
            if(--remaining == 0) return cost <= budget;
        }
        return false;
    }

    const bool connected = kruskal_mst_internal::select_forest(
        vertex_count, edges, [&cost](int, long long weight){ cost += weight; }
    );
    return connected && cost <= static_cast<__int128_t>(budget);
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SPANNING_TREE_SPANNING_TREE_BUDGET_FEASIBLE_HPP_INCLUDED
