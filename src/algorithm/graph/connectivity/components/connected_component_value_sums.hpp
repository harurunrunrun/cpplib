#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_COMPONENTS_CONNECTED_COMPONENT_VALUE_SUMS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_COMPONENTS_CONNECTED_COMPONENT_VALUE_SUMS_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

inline std::vector<long long> connected_component_value_sums(
    const std::vector<long long>& values,
    const std::vector<std::pair<int, int>>& edges
){
    if(values.size() > static_cast<std::size_t>(
        std::numeric_limits<int>::max()
    ))[[unlikely]]{
        throw std::length_error("connected component graph is too large");
    }
    const int size = static_cast<int>(values.size());
    const auto sorted_values = [&]{
        auto result = values;
        if(!std::is_sorted(result.begin(), result.end())) std::sort(result.begin(), result.end());
        return result;
    };
    if(edges.empty()) return sorted_values();

    std::vector<int> parent(size, -1);
    // Halve the path while walking to a negative root entry.
    const auto leader = [&](int v){
        while(parent[v] >= 0){
            const int next = parent[v];
            if(parent[next] < 0) return next;
            parent[v] = parent[next];
            v = parent[v];
        }
        return v;
    };
    int components = size;
    for(const auto& [u, v]: edges){
        if(u < 0 || size <= u || v < 0 || size <= v)[[unlikely]]{
            throw std::out_of_range(
                "connected_component_value_sums edge out of range"
            );
        }
        if(components == 1 || u == v) continue;
        int left = leader(u), right = leader(v);
        if(left == right) continue;
        if(parent[right] < parent[left]) std::swap(left, right);
        parent[left] += parent[right];
        parent[right] = left;
        --components;
    }
    if(components == size) return sorted_values();

    const auto add = [](long long& sum, long long value){
#if defined(__GNUC__) || defined(__clang__)
        if(__builtin_add_overflow(sum, value, &sum))[[unlikely]]{
            throw std::overflow_error("connected component sum overflow");
        }
#else
        if((value > 0 && sum > std::numeric_limits<long long>::max() - value) ||
           (value < 0 && sum < std::numeric_limits<long long>::min() - value)){
            throw std::overflow_error("connected component sum overflow");
        }
        sum += value;
#endif
    };
    if(components == 1){
        long long sum = 0;
        for(long long value: values) add(sum, value);
        return {sum};
    }
    // Root sizes are no longer needed. Encode output index k as -(k + 1).
    // Accumulate in vertex order to preserve intermediate overflow checks.
    int index = 0;
    for(int& entry: parent) if(entry < 0) entry = --index;
    std::vector<long long> answer(components);
    for(int v = 0; v < size; ++v){
        const int root = parent[v] < 0 ? v : leader(parent[v]);
        add(answer[-parent[root] - 1], values[v]);
    }
    if(!std::is_sorted(answer.begin(), answer.end())) std::sort(answer.begin(), answer.end());
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_CONNECTIVITY_COMPONENTS_CONNECTED_COMPONENT_VALUE_SUMS_HPP_INCLUDED
