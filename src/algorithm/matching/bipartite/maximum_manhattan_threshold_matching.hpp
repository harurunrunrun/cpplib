#ifndef CPPLIB_SRC_ALGORITHM_MATCHING_BIPARTITE_MAXIMUM_MANHATTAN_THRESHOLD_MATCHING_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATCHING_BIPARTITE_MAXIMUM_MANHATTAN_THRESHOLD_MATCHING_HPP_INCLUDED

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

#include "bipartite_matching.hpp"

inline int maximum_manhattan_threshold_matching(
    const std::vector<std::pair<long long, long long>>& left_points,
    const std::vector<std::pair<long long, long long>>& right_points,
    long long maximum_distance
){
    if(maximum_distance < 0)[[unlikely]]{
        throw std::invalid_argument(
            "maximum_manhattan_threshold_matching negative threshold"
        );
    }
    if(left_points.size() >
           static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
       right_points.size() >
           static_cast<std::size_t>(std::numeric_limits<int>::max()))[[unlikely]]{
        throw std::length_error(
            "maximum_manhattan_threshold_matching too many points"
        );
    }

    if(left_points.empty() || right_points.empty()) return 0;
    // The matching size is symmetric. Keep the number of adjacency lists small.
    if(left_points.size() > right_points.size()){
        return maximum_manhattan_threshold_matching(
            right_points, left_points, maximum_distance
        );
    }
    // Subtract in unsigned arithmetic so even LLONG_MAX - LLONG_MIN fits.
    const auto difference = [](long long a, long long b){
        const auto delta = static_cast<unsigned long long>(a) - b;
        return a < b ? 0ULL - delta : delta;
    };
    const auto limit = static_cast<unsigned long long>(maximum_distance);
    BipartiteMatching matching(
        static_cast<int>(left_points.size()),
        static_cast<int>(right_points.size())
    );
    // Compact each row in a reusable buffer, then allocate its adjacency list once.
    std::vector<int> neighbors(right_points.size());
    for(int left = 0; left < static_cast<int>(left_points.size()); ++left){
        const auto [left_x, left_y] =
            left_points[static_cast<std::size_t>(left)];
        std::size_t degree = 0;
        for(int right = 0; right < static_cast<int>(right_points.size()); ++right){
            const auto [right_x, right_y] =
                right_points[static_cast<std::size_t>(right)];
            const auto dx = difference(left_x, right_x);
            const auto dy = difference(left_y, right_y);
            neighbors[degree] = right;
            degree += (static_cast<__uint128_t>(dx) + dy <= limit);
        }
        matching.graph[left].assign(neighbors.begin(), neighbors.begin() + degree);
    }
    return matching.solve().size;
}

#endif  // CPPLIB_SRC_ALGORITHM_MATCHING_BIPARTITE_MAXIMUM_MANHATTAN_THRESHOLD_MATCHING_HPP_INCLUDED
