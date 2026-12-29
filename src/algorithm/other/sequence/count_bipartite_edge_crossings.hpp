#ifndef CPPLIB_SRC_ALGORITHM_OTHER_SEQUENCE_COUNT_BIPARTITE_EDGE_CROSSINGS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_SEQUENCE_COUNT_BIPARTITE_EDGE_CROSSINGS_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

#include "../../../structure/fenwick_tree/fenwick_tree.hpp"
#include "inversion_count.hpp"

namespace bipartite_segments_detail{

using Edge = std::pair<int, int>;

// Sort by the right endpoint first, then by the left endpoint. Stability
// ensures that edges sharing a left endpoint never count as crossings.
inline void sort_endpoints(std::vector<Edge>& edges){
    if(std::is_sorted(edges.begin(), edges.end())) return;
    if(std::is_sorted(edges.rbegin(), edges.rend())){
        std::reverse(edges.begin(), edges.end());
        return;
    }
    // On small inputs, avoid the fixed cost of initializing radix buckets.
    if(edges.size() < 2048){
        if constexpr(std::numeric_limits<unsigned>::digits <= 32){
            // Compare both coordinates at once, with signed order mapped to unsigned.
            constexpr auto base = static_cast<unsigned>(std::numeric_limits<int>::min());
            std::vector<std::uint64_t> keys;
            keys.reserve(edges.size());
            for(const auto& [left, right]: edges){
                keys.push_back((std::uint64_t(static_cast<unsigned>(left) - base) << 32)
                               | (static_cast<unsigned>(right) - base));
            }
            std::sort(keys.begin(), keys.end());
            for(std::size_t i = 0; i < edges.size(); ++i){
                edges[i] = {static_cast<int>(static_cast<unsigned>(keys[i] >> 32) + base),
                            static_cast<int>(static_cast<unsigned>(keys[i]) + base)};
            }
        }else{
            std::sort(edges.begin(), edges.end());
        }
        return;
    }

    auto [min_left, min_right] = edges.front();
    auto [max_left, max_right] = edges.front();
    for(const auto& [left, right]: edges){
        min_left = std::min(min_left, left);
        max_left = std::max(max_left, left);
        min_right = std::min(min_right, right);
        max_right = std::max(max_right, right);
    }
    // Subtract in unsigned arithmetic so that even the full int range fits.
    std::vector<Edge> buffer(edges.size());
    const auto radix = [&](int Edge::*field, int low, int high){
        const auto base = static_cast<unsigned>(low);
        unsigned span = static_cast<unsigned>(high) - base;
        for(unsigned shift = 0; span != 0; shift += 8, span >>= 8){
            if(shift != 0 && std::is_sorted(edges.begin(), edges.end(), [field](const Edge& a, const Edge& b){
                return a.*field < b.*field;
            })) break;
            const auto digit = [&](const Edge& edge){
                return ((static_cast<unsigned>(edge.*field) - base) >> shift) & 255U;
            };
            std::array<std::size_t, 256> offsets{};
            for(const auto& edge: edges) ++offsets[digit(edge)];
            std::size_t start = 0;
            for(auto& offset: offsets){
                const auto count = offset;
                offset = start;
                start += count;
            }
            for(const auto& edge: edges) buffer[offsets[digit(edge)]++] = edge;
            edges.swap(buffer);
        }
    };
    radix(&Edge::second, min_right, max_right);
    radix(&Edge::first, min_left, max_left);
}

}  // namespace bipartite_segments_detail

inline long long count_bipartite_edge_crossings(
    std::vector<std::pair<int, int>> edges
){
    bipartite_segments_detail::sort_endpoints(edges);
    if(!edges.empty()){
        int low = edges.front().second, high = low;
        bool sorted = true, reversed = true;
        int previous = low;
        for(const auto& edge: edges){
            low = std::min(low, edge.second);
            high = std::max(high, edge.second);
            sorted &= previous <= edge.second;
            reversed &= previous >= edge.second;
            previous = edge.second;
        }
        if(sorted) return 0;
        const unsigned span = static_cast<unsigned>(high) - static_cast<unsigned>(low);
        if(!reversed && span < edges.size() && span < std::numeric_limits<int>::max()){
            FenwickTree<long long> counts(static_cast<int>(span) + 1);
            long long result = 0;
            for(const auto& edge: edges){
                // Smaller reverse ranks correspond to strictly larger endpoints.
                const int rank = high - edge.second;
                result += counts.prefix_sum(rank);
                counts.add(rank, 1);
            }
            return result;
        }
    }
    std::vector<int> right_endpoint;
    right_endpoint.reserve(edges.size());
    for(const auto& edge: edges) right_endpoint.push_back(edge.second);
    return inversion_count(right_endpoint);
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_SEQUENCE_COUNT_BIPARTITE_EDGE_CROSSINGS_HPP_INCLUDED
