#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_STATE_SPACE_COMPLEMENT_SHORTEST_PATH_COUNT_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_STATE_SPACE_COMPLEMENT_SHORTEST_PATH_COUNT_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include "complement_shortest_path.hpp"

namespace complement_shortest_path_count_detail{

class Adjacency{
    std::vector<std::size_t> offset_;
    std::vector<int> vertices_;

public:
    Adjacency(
        int vertex_count,
        const std::vector<std::pair<int, int>>& edges
    ): offset_(static_cast<std::size_t>(vertex_count) + 1){
        for(const auto& [first, second]: edges){
            if(first == second) continue;
            ++offset_[static_cast<std::size_t>(first) + 1];
            ++offset_[static_cast<std::size_t>(second) + 1];
        }
        std::partial_sum(offset_.begin(), offset_.end(), offset_.begin());
        vertices_.resize(offset_.back());
        for(const auto& [first, second]: edges){
            if(first == second) continue;
            vertices_[offset_[static_cast<std::size_t>(first)]++] = second;
            vertices_[offset_[static_cast<std::size_t>(second)]++] = first;
        }
        std::move_backward(offset_.begin(), offset_.end() - 1, offset_.end());
        offset_.front() = 0;
    }

    std::size_t size() const noexcept{ return offset_.size() - 1; }

    std::span<const int> operator[](std::size_t vertex) const{
        const std::size_t begin = offset_[vertex];
        return std::span<const int>(vertices_).subspan(
            begin, offset_[vertex + 1] - begin
        );
    }
};

}  // namespace complement_shortest_path_count_detail

inline long long complement_shortest_path_count(
    int vertex_count,
    const std::vector<std::pair<int, int>>& excluded_edges,
    int source,
    int target,
    long long modulus
){
    if(vertex_count <= 0 || source < 0 || vertex_count <= source ||
       target < 0 || vertex_count <= target || modulus <= 0){
        throw std::runtime_error(
            "library assertion fault: range violation "
            "(complement_shortest_path_count)."
        );
    }

    for(const auto& [first, second]: excluded_edges){
        if(first < 0 || vertex_count <= first ||
           second < 0 || vertex_count <= second){
            throw std::runtime_error(
                "library assertion fault: range violation "
                "(complement_shortest_path_count)."
            );
        }
    }
    const complement_shortest_path_count_detail::Adjacency excluded(
        vertex_count, excluded_edges
    );
    const auto shortest = complement_shortest_path_detail::search(
        excluded, source
    );
    const int target_distance = shortest.dist[static_cast<std::size_t>(target)];
    if(target_distance == -1) return -1;
    if(target_distance <= 1) return 1 % modulus;

    std::vector<std::vector<int>> levels(
        static_cast<std::size_t>(target_distance + 1)
    );
    for(int vertex = 0; vertex < vertex_count; ++vertex){
        const int distance = shortest.dist[static_cast<std::size_t>(vertex)];
        if(0 <= distance && distance <= target_distance){
            levels[static_cast<std::size_t>(distance)].push_back(vertex);
        }
    }

    const auto add_mod = [modulus](long long left, long long right){
        return left >= modulus - right
            ? left - (modulus - right)
            : left + right;
    };
    const auto subtract_mod = [modulus](long long left, long long right){
        return left < right ? left + (modulus - right) : left - right;
    };

    std::vector<long long> ways(static_cast<std::size_t>(vertex_count), 0);
    std::vector<int> last_counted_for(static_cast<std::size_t>(vertex_count), -1);
    ways[static_cast<std::size_t>(source)] = 1 % modulus;
    for(int distance = 1; distance <= target_distance; ++distance){
        long long total = 0;
        for(int vertex: levels[static_cast<std::size_t>(distance - 1)]){
            total = add_mod(total, ways[static_cast<std::size_t>(vertex)]);
        }
        for(int vertex: levels[static_cast<std::size_t>(distance)]){
            long long count = total;
            for(int previous: excluded[static_cast<std::size_t>(vertex)]){
                const auto index = static_cast<std::size_t>(previous);
                if(shortest.dist[index] != distance - 1 ||
                   last_counted_for[index] == vertex) continue;
                last_counted_for[index] = vertex;
                count = subtract_mod(count, ways[index]);
            }
            ways[static_cast<std::size_t>(vertex)] = count;
        }
    }
    return ways[static_cast<std::size_t>(target)];
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_STATE_SPACE_COMPLEMENT_SHORTEST_PATH_COUNT_HPP_INCLUDED
