#ifndef CPPLIB_SRC_ALGORITHM_GEOMETRY_2D_INDEX_SET_POINT_SET_INTEGER_CONVEX_FARTHEST_NEIGHBORS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GEOMETRY_2D_INDEX_SET_POINT_SET_INTEGER_CONVEX_FARTHEST_NEIGHBORS_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace integer_convex_farthest_neighbors_detail{

template<class Distance>
std::vector<int> solve(
    const std::vector<std::pair<long long,long long>>& points
){
    const int n = static_cast<int>(points.size());
    constexpr int leaf_size = 24;
    const auto distance = [&](int a, int b){
        // The input bounds keep each coordinate difference in signed 64 bits.
        const Distance dx = points[a].first - points[b].first;
        const Distance dy = points[a].second - points[b].second;
        return dx * dx + dy * dy;
    };
    const int search_size = n > leaf_size ? n : 0;
    std::vector<int> answer(n), temporary(search_size), indices(search_size);
    std::iota(answer.begin(), answer.end(), 0);
    std::iota(indices.begin(), indices.end(), 0);
    const auto smawk = [&](auto&& self, int first, std::size_t stride, std::size_t row_count,
                           std::span<const int> columns) -> void{
        const auto row_at = [&](std::size_t index){ return first + static_cast<int>(index * stride); };
        std::vector<int> reduced;
        reduced.reserve(std::min(row_count, columns.size()));
        for(int column: columns){
            while(!reduced.empty()){
                const int row = row_at(reduced.size() - 1);
                if(distance(row, column) <= distance(row, reduced.back())) break;
                reduced.pop_back();
            }
            if(reduced.size() < row_count) reduced.push_back(column);
        }
        // Every recursive row selection remains an arithmetic progression.
        if(row_count > 1) self(self, row_at(1), stride * 2, row_count / 2, reduced);
        std::size_t left = 0;
        for(std::size_t i = 0; i < row_count; i += 2){
            const int row = row_at(i);
            if(i) while(reduced[left] != temporary[row_at(i - 1)]) ++left;
            std::size_t right = reduced.size() - 1;
            if(i + 1 < row_count){
                right = left;
                while(reduced[right] != temporary[row_at(i + 1)]) ++right;
            }
            int best = reduced[left];
            Distance best_distance = distance(row, best);
            for(std::size_t j = left + 1; j <= right; ++j){
                const auto candidate = distance(row, reduced[j]);
                if(candidate > best_distance){
                    best = reduced[j];
                    best_distance = candidate;
                }
            }
            temporary[row] = best;
        }
    };
    const auto divide = [&](auto&& self, int left, int right) -> void{
        if(right - left <= leaf_size){
            for(int i = left; i < right; ++i){
                int best = answer[i];
                Distance best_distance = distance(i, best);
                for(int j = left; j < right; ++j){
                    const auto candidate = distance(i, j);
                    if(candidate > best_distance){
                        best = j;
                        best_distance = candidate;
                    }
                }
                answer[i] = best;
            }
            return;
        }
        const int middle = left + (right - left) / 2;
        const auto first = std::span<const int>(indices).subspan(left, middle - left);
        const auto second = std::span<const int>(indices).subspan(middle, right - middle);
        smawk(smawk, left, 1, first.size(), second);
        for(int i: first) if(distance(i, temporary[i]) > distance(i, answer[i])) answer[i] = temporary[i];
        smawk(smawk, middle, 1, second.size(), first);
        for(int i: second) if(distance(i, temporary[i]) > distance(i, answer[i])) answer[i] = temporary[i];
        self(self, left, middle);
        self(self, middle, right);
    };
    divide(divide, 0, n);
    return answer;
}

} // namespace integer_convex_farthest_neighbors_detail

inline std::vector<int> integer_convex_farthest_neighbors(
    const std::vector<std::pair<long long,long long>>& points
){
    if(points.empty()) return {};
    auto [min_x, min_y] = points.front();
    auto [max_x, max_y] = points.front();
    for(const auto& [x, y]: points){
        constexpr long long limit = 1LL << 62;
        if(x < -limit || x >= limit || y < -limit || y >= limit)
            throw std::out_of_range("integer_convex_farthest_neighbors: coordinate exceeds supported range");
        min_x = std::min(min_x, x);
        min_y = std::min(min_y, y);
        max_x = std::max(max_x, x);
        max_y = std::max(max_y, y);
    }
    const __int128 width = max_x - min_x;
    const __int128 height = max_y - min_y;
    if(width * width + height * height <= std::numeric_limits<std::int64_t>::max())
        return integer_convex_farthest_neighbors_detail::solve<std::int64_t>(points);
    return integer_convex_farthest_neighbors_detail::solve<__int128>(points);
}

#endif  // CPPLIB_SRC_ALGORITHM_GEOMETRY_2D_INDEX_SET_POINT_SET_INTEGER_CONVEX_FARTHEST_NEIGHBORS_HPP_INCLUDED
