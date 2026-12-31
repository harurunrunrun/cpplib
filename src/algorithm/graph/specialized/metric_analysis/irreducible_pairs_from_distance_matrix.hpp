#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SPECIALIZED_METRIC_ANALYSIS_IRREDUCIBLE_PAIRS_FROM_DISTANCE_MATRIX_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SPECIALIZED_METRIC_ANALYSIS_IRREDUCIBLE_PAIRS_FROM_DISTANCE_MATRIX_HPP_INCLUDED

#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

inline std::vector<std::pair<int, int>>
irreducible_pairs_from_distance_matrix(
    const std::vector<std::vector<long long>>& distances
){
    if(distances.size() >
       static_cast<std::size_t>(std::numeric_limits<int>::max()))[[unlikely]]{
        throw std::length_error(
            "irreducible_pairs_from_distance_matrix matrix too large"
        );
    }
    const int vertex_count = static_cast<int>(distances.size());
    for(const auto& row: distances){
        if(row.size() != distances.size())[[unlikely]]{
            throw std::invalid_argument(
                "irreducible_pairs_from_distance_matrix non-square matrix"
            );
        }
    }
    for(int vertex = 0; vertex < vertex_count; ++vertex){
        if(distances[static_cast<std::size_t>(vertex)]
                    [static_cast<std::size_t>(vertex)] != 0)[[unlikely]]{
            throw std::invalid_argument(
                "irreducible_pairs_from_distance_matrix nonzero diagonal"
            );
        }
        for(int other = vertex + 1; other < vertex_count; ++other){
            if(distances[static_cast<std::size_t>(vertex)]
                        [static_cast<std::size_t>(other)] < 0 ||
               distances[static_cast<std::size_t>(vertex)]
                        [static_cast<std::size_t>(other)] !=
               distances[static_cast<std::size_t>(other)]
                        [static_cast<std::size_t>(vertex)])[[unlikely]]{
                throw std::invalid_argument(
                    "irreducible_pairs_from_distance_matrix invalid symmetry"
                );
            }
        }
    }

    // The sum of two nonnegative long long values fits in unsigned long long.
    using Distance = unsigned long long;
    std::vector<std::pair<int, int>> result;
    for(int left = 0; left < vertex_count; ++left){
        const auto& a = distances[left];
        for(int right = left + 1; right < vertex_count; ++right){
            const auto& b = distances[right];
            const Distance direct = static_cast<Distance>(a[right]);
            // Symmetry lets us scan two contiguous rows. Exclude the endpoints
            // outside the inner loop, since both would give equality.
            bool irreducible = true;
            const auto scan = [&](int begin, int end){
                for(int middle = begin; middle < end; ++middle){
                    const Distance through =
                        static_cast<Distance>(a[middle]) + static_cast<Distance>(b[middle]);
                    if(through < direct)[[unlikely]]{
                        throw std::invalid_argument(
                            "irreducible_pairs_from_distance_matrix "
                            "triangle inequality violation"
                        );
                    }
                    irreducible &= through != direct;
                }
            };
            scan(0, left);
            scan(left + 1, right);
            scan(right + 1, vertex_count);
            if(irreducible) result.emplace_back(left, right);
        }
    }
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SPECIALIZED_METRIC_ANALYSIS_IRREDUCIBLE_PAIRS_FROM_DISTANCE_MATRIX_HPP_INCLUDED
