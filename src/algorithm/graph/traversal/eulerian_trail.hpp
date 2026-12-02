#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_TRAVERSAL_EULERIAN_TRAIL_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_TRAVERSAL_EULERIAN_TRAIL_HPP_INCLUDED

#include <algorithm>
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

struct EulerianTrailResult{
    std::vector<int> vertices;
    std::vector<int> edges;
};

namespace eulerian_trail_internal{

inline EulerianTrailResult empty_trail(int n, int start){
    EulerianTrailResult result;
    if(n != 0) result.vertices.push_back(std::max(start, 0));
    return result;
}

template<bool Directed>
std::optional<EulerianTrailResult> hierholzer(
    const std::vector<std::pair<int, int>>& edges,
    std::vector<std::uint32_t> cursor,
    int start
){
    const int count = static_cast<int>(edges.size());
    // With at most INT_MAX edges, even both incidences fit in uint32_t.
    std::vector<std::uint32_t> offset(cursor.size() + 1);
    std::partial_sum(cursor.begin(), cursor.end(), offset.begin() + 1);
    std::vector<std::pair<int, int>> adjacent(offset.back());
    std::copy_n(offset.begin(), cursor.size(), cursor.begin());
    for(int id = 0; id < count; ++id){
        const auto [from, to] = edges[id];
        adjacent[cursor[from]++] = {to, id};
        if constexpr(!Directed) adjacent[cursor[to]++] = {from, id};
    }
    std::copy_n(offset.begin(), cursor.size(), cursor.begin());

    std::vector<char> used;
    if constexpr(!Directed) used.resize(edges.size());
    std::vector<std::pair<int, int>> stack;
    stack.reserve(edges.size() + 1);
    stack.push_back({start, -1});
    EulerianTrailResult result{
        std::vector<int>(edges.size() + 1),
        std::vector<int>(edges.size())
    };
    std::size_t remaining = edges.size();
    while(!stack.empty()){
        const auto [vertex, incoming] = stack.back();
        auto& next = cursor[vertex];
        const auto end = offset[vertex + 1];
        if constexpr(!Directed){
            while(next < end && used[adjacent[next].second]) ++next;
        }
        if(next == end){
            result.vertices[remaining] = vertex;
            if(incoming != -1) result.edges[--remaining] = incoming;
            stack.pop_back();
            continue;
        }
        const auto& [to, id] = adjacent[next++];
        if constexpr(!Directed) used[id] = 1;
        stack.push_back({to, id});
    }
    if(remaining != 0) return std::nullopt;
    return result;
}

} // namespace eulerian_trail_internal

inline std::optional<EulerianTrailResult> directed_eulerian_trail(
    int n,
    const std::vector<std::pair<int, int>>& edges,
    int start = -1
){
    if(n < 0 || start < -1 || n <= start)[[unlikely]]{
        throw std::runtime_error("library assertion fault: range violation (directed_eulerian_trail).");
    }
    if(edges.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))[[unlikely]]{
        throw std::length_error("Euler trail edge count exceeds int range");
    }
    if(edges.empty()) return eulerian_trail_internal::empty_trail(n, start);
    std::vector<int> indegree(static_cast<std::size_t>(n));
    std::vector<std::uint32_t> outdegree(static_cast<std::size_t>(n));
    for(const auto& [from, to]: edges){
        if(from < 0 || n <= from || to < 0 || n <= to)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (directed_eulerian_trail).");
        }
        ++outdegree[static_cast<std::size_t>(from)];
        ++indegree[static_cast<std::size_t>(to)];
    }
    int degree_start = -1;
    int degree_end = -1;
    int first_active = -1;
    for(int v = 0; v < n; ++v){
        if(first_active == -1 && outdegree[v] != 0) first_active = v;
        const int difference = static_cast<int>(outdegree[v]) -
            indegree[static_cast<std::size_t>(v)];
        if(difference == 1){
            if(degree_start != -1) return std::nullopt;
            degree_start = v;
        }else if(difference == -1){
            if(degree_end != -1) return std::nullopt;
            degree_end = v;
        }else if(difference != 0){
            return std::nullopt;
        }
    }
    if((degree_start == -1) != (degree_end == -1)) return std::nullopt;
    if(start == -1) start = degree_start == -1 ? first_active : degree_start;
    if((degree_start != -1 && start != degree_start) || outdegree[start] == 0) return std::nullopt;
    return eulerian_trail_internal::hierholzer<true>(edges, std::move(outdegree), start);
}

inline std::optional<EulerianTrailResult> undirected_eulerian_trail(
    int n,
    const std::vector<std::pair<int, int>>& edges,
    int start = -1
){
    if(n < 0 || start < -1 || n <= start)[[unlikely]]{
        throw std::runtime_error("library assertion fault: range violation (undirected_eulerian_trail).");
    }
    if(edges.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))[[unlikely]]{
        throw std::length_error("Euler trail edge count exceeds int range");
    }
    if(edges.empty()) return eulerian_trail_internal::empty_trail(n, start);
    std::vector<std::uint32_t> degree(static_cast<std::size_t>(n));
    for(const auto& [u, v]: edges){
        if(u < 0 || n <= u || v < 0 || n <= v)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (undirected_eulerian_trail).");
        }
        ++degree[static_cast<std::size_t>(u)];
        ++degree[static_cast<std::size_t>(v)];
    }
    int first_odd = -1;
    int first_active = -1;
    int odd_count = 0;
    for(int v = 0; v < n; ++v){
        if(first_active == -1 && degree[v] != 0) first_active = v;
        if((degree[v] & 1) == 0) continue;
        if(first_odd == -1) first_odd = v;
        ++odd_count;
    }
    if(odd_count != 0 && odd_count != 2) return std::nullopt;
    if(start == -1) start = first_odd == -1 ? first_active : first_odd;
    if((odd_count == 2 && (degree[start] & 1) == 0) || degree[start] == 0) return std::nullopt;
    return eulerian_trail_internal::hierholzer<false>(edges, std::move(degree), start);
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_TRAVERSAL_EULERIAN_TRAIL_HPP_INCLUDED
