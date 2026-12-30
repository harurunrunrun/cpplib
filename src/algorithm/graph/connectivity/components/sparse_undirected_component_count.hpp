#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_COMPONENTS_SPARSE_UNDIRECTED_COMPONENT_COUNT_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_COMPONENTS_SPARSE_UNDIRECTED_COMPONENT_COUNT_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

inline long long sparse_undirected_component_count(
    long long vertex_count,
    const std::vector<std::pair<long long, long long>>& edges
){
    if(vertex_count < 0)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: range violation (sparse_undirected_component_count)."
        );
    }
    struct Endpoint{
        long long vertex;
        std::size_t edge;
    };
    std::vector<Endpoint> endpoints;
    endpoints.reserve(edges.size() * 2);
    long long previous_left = -1, previous_right = -1;
    for(const auto& [left, right]: edges){
        if(left < 0 || vertex_count <= left || right < 0 ||
           vertex_count <= right)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation "
                "(sparse_undirected_component_count)."
            );
        }
        if(left == right) continue;
        const auto [low, high] = std::minmax(left, right);
        if(low == previous_left && high == previous_right) continue;
        previous_left = low;
        previous_right = high;
        const std::size_t edge = endpoints.size() / 2;
        endpoints.push_back({left, edge});
        endpoints.push_back({right, edge});
    }
    if(endpoints.empty()) return vertex_count;
    std::sort(endpoints.begin(), endpoints.end(), [](const Endpoint& a, const Endpoint& b){
        return a.vertex < b.vertex;
    });

    // Edges belong to the same component if connected through shared endpoints.
    // A negative entry stores the number of edges in the set, negated.
    std::vector<std::ptrdiff_t> parent(endpoints.size() / 2, -1);
    const auto leader = [&](std::size_t edge){
        while(parent[edge] >= 0){
            const auto next = static_cast<std::size_t>(parent[edge]);
            if(parent[next] >= 0) parent[edge] = parent[next];
            edge = next;
        }
        return edge;
    };
    long long isolated = vertex_count;
    long long components = static_cast<long long>(parent.size());
    long long last = -1;
    std::size_t root = 0;
    for(const auto& [vertex, edge]: endpoints){
        if(vertex != last){
            --isolated;
            last = vertex;
            root = leader(edge);
            continue;
        }
        std::size_t other = leader(edge);
        if(root == other) continue;
        if(parent[root] > parent[other]) std::swap(root, other);
        parent[root] += parent[other];
        parent[other] = static_cast<std::ptrdiff_t>(root);
        --components;
    }
    return isolated + components;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_COMPONENTS_SPARSE_UNDIRECTED_COMPONENT_COUNT_HPP_INCLUDED
