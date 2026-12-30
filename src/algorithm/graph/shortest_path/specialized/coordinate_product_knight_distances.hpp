#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SPECIALIZED_COORDINATE_PRODUCT_KNIGHT_DISTANCES_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SPECIALIZED_COORDINATE_PRODUCT_KNIGHT_DISTANCES_HPP_INCLUDED

#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

#include "../source/dijkstra.hpp"

class CoordinateProductKnightDistances{
    int board_size_;
    using Edge = DijkstraEdge<long long>;
    std::vector<Edge> edges_;
    std::vector<std::size_t> offsets_;
    mutable std::vector<std::vector<long long>> cache_;

    int vertex_id(int x, int y) const{
        if(x < 0 || board_size_ <= x || y < 0 || board_size_ <= y)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: coordinate violation "
                "(CoordinateProductKnightDistances)."
            );
        }
        return x * board_size_ + y;
    }

    void cache_distances(int x, int y, int source) const{
        auto& row = cache_[static_cast<std::size_t>(source)];
        const auto& transposed = cache_[static_cast<std::size_t>(y * board_size_ + x)];
        if(!transposed.empty()){
            // Swapping both axes preserves knight moves and their dot products.
            row.resize(transposed.size());
            for(int i = 0; i < board_size_; ++i){
                for(int j = 0; j < board_size_; ++j){
                    row[static_cast<std::size_t>(i * board_size_ + j)] =
                        transposed[static_cast<std::size_t>(j * board_size_ + i)];
                }
            }
            return;
        }

        // Construction guarantees valid destinations and nonnegative costs.
        // Unreachable vertices keep the initial distance -1.
        row = dijkstra_detail::search<long long>(
            board_size_ * board_size_,
            [this](int v){
                const auto i = static_cast<std::size_t>(v);
                return std::span<const Edge>(edges_).subspan(
                    offsets_[i], offsets_[i + 1] - offsets_[i]
                );
            },
            source, -1, -1LL
        ).dist;
    }

public:
    explicit CoordinateProductKnightDistances(int board_size):
        board_size_(board_size)
    {
        if(board_size <= 0 || 46340 < board_size)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: board size violation "
                "(CoordinateProductKnightDistances)."
            );
        }

        const int vertex_count = board_size * board_size;
        offsets_.reserve(static_cast<std::size_t>(vertex_count) + 1);
        if(board_size >= 3){
            edges_.reserve(std::size_t{8} * (board_size - 1) * (board_size - 2));
        }
        cache_.resize(static_cast<std::size_t>(vertex_count));
        constexpr std::array<int, 8> dx{1, 1, -1, -1, 2, 2, -2, -2};
        constexpr std::array<int, 8> dy{2, -2, 2, -2, 1, -1, 1, -1};
        for(int x = 0; x < board_size; ++x){
            for(int y = 0; y < board_size; ++y){
                offsets_.push_back(edges_.size());
                for(std::size_t direction = 0; direction < dx.size(); ++direction){
                    const int next_x = x + dx[direction];
                    const int next_y = y + dy[direction];
                    if(next_x < 0 || board_size <= next_x ||
                       next_y < 0 || board_size <= next_y){
                        continue;
                    }
                    edges_.push_back({
                        next_x * board_size + next_y,
                        static_cast<long long>(x) * next_x +
                            static_cast<long long>(y) * next_y,
                    });
                }
            }
        }
        offsets_.push_back(edges_.size());
    }

    int board_size() const{
        return board_size_;
    }

    std::optional<long long> distance(
        int start_x,
        int start_y,
        int target_x,
        int target_y
    ) const{
        const int source = vertex_id(start_x, start_y);
        const int target = vertex_id(target_x, target_y);
        const auto& result = cache_[static_cast<std::size_t>(source)];
        if(result.empty())[[unlikely]] cache_distances(start_x, start_y, source);
        const long long cost = result[static_cast<std::size_t>(target)];
        if(cost < 0)[[unlikely]] return std::nullopt;
        return cost;
    }

    void clear_cache(){
        for(auto& result: cache_) std::vector<long long>().swap(result);
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SPECIALIZED_COORDINATE_PRODUCT_KNIGHT_DISTANCES_HPP_INCLUDED
