#ifndef CPPLIB_SRC_ALGORITHM_TREE_DYNAMIC_PROGRAMMING_TREE_DISTANCE_SUMS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_TREE_DYNAMIC_PROGRAMMING_TREE_DISTANCE_SUMS_HPP_INCLUDED

#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

inline std::vector<long long> tree_distance_sums(
    int n,
    const std::vector<std::pair<int, int>>& edges
){
    if(n < 0)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: negative vertex count "
            "(tree_distance_sums)."
        );
    }
    // Each removed leaf keeps its sole remaining neighbor as its parent.
    std::vector<std::size_t> degree(n);
    std::vector<int> neighbor_xor(n);
    for(const auto& [u, v]: edges){
        if(u < 0 || n <= u || v < 0 || n <= v)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (add_edge).");
        }
        ++degree[u];
        ++degree[v];
        neighbor_xor[u] ^= v;
        neighbor_xor[v] ^= u;
    }
    if(n == 0) return {};
    if(edges.size() != static_cast<std::size_t>(n - 1))[[unlikely]]{
        throw std::runtime_error("library assertion fault: graph is not a tree (solve).");
    }

    std::vector<int> order;
    order.reserve(n - 1);
    for(int v = 1; v < n; ++v){
        if(degree[v] == 1) order.push_back(v);
    }
    std::vector<int> subtree(n, 1);
    long long root_sum = 0;
    for(std::size_t i = 0; i < order.size(); ++i){
        const int v = order[i];
        // A disconnected tree may have queued both ends of its last edge.
        if(degree[v] == 0) continue;
        const int parent = neighbor_xor[v];
        // Every vertex in this subtree uses the edge to its parent once.
        root_sum += subtree[v];
        subtree[parent] += subtree[v];
        neighbor_xor[parent] ^= v;
        if(--degree[parent] == 1 && parent != 0) order.push_back(parent);
    }
    if(subtree[0] != n)[[unlikely]]{
        if(degree[0] != 0){
            throw std::runtime_error("library assertion fault: graph is not a tree (solve).");
        }
        throw std::runtime_error("library assertion fault: graph is not connected (solve).");
    }

    std::vector<long long> answer(n);
    answer[0] = root_sum;
    for(auto it = order.rbegin(); it != order.rend(); ++it){
        const int v = *it;
        answer[v] = answer[neighbor_xor[v]] + n - 2LL * subtree[v];
    }
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_TREE_DYNAMIC_PROGRAMMING_TREE_DISTANCE_SUMS_HPP_INCLUDED
