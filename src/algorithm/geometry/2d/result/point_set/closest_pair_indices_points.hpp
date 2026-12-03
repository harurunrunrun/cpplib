#ifndef CPPLIB_SRC_ALGORITHM_GEOMETRY_2D_RESULT_POINT_SET_CLOSEST_PAIR_INDICES_POINTS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GEOMETRY_2D_RESULT_POINT_SET_CLOSEST_PAIR_INDICES_POINTS_HPP_INCLUDED

#include "../../../../math/integer/exact_integer.hpp"

#include <algorithm>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

#include "../../type/definition/closest_pair_result.hpp"

namespace closest_pair_indices_detail{

template<std::integral Coordinate>
struct IndexedPoint{
    static_assert(
        sizeof(Coordinate) <= sizeof(std::uint64_t),
        "closest_pair_indices supports integer coordinates up to 64 bits"
    );
    Coordinate x;
    Coordinate y;
    std::size_t index;
};

// 距離の二乗を固定長で正確に表す。座標が 64 bit 以下なら差の絶対値は
// 2^64 未満なので各二乗は __uint128_t に収まり、和は 1 bit の繰り上がり
// (high) を加えれば正確に表せる。
struct SquaredDistance{
    bool high = false;
    __uint128_t low = 0;

    friend auto operator<=>(
        const SquaredDistance&,
        const SquaredDistance&
    ) = default;

    ExactInteger to_exact() const{
        ExactInteger result(low);
        if(high) result += ExactInteger(1) << 128;
        return result;
    }
};

template<std::integral Coordinate>
__uint128_t square_nonnegative_difference(Coordinate high, Coordinate low){
    // The unsigned difference equals the nonnegative mathematical difference.
    const auto magnitude = static_cast<std::uint64_t>(high) - static_cast<std::uint64_t>(low);
    if constexpr(sizeof(Coordinate) <= sizeof(std::uint32_t)){
        return magnitude * magnitude;
    }else{
        return static_cast<__uint128_t>(magnitude) * magnitude;
    }
}

template<std::integral Coordinate>
__uint128_t square_difference(Coordinate first, Coordinate second){
    if(first < second) std::swap(first, second);
    return square_nonnegative_difference(first, second);
}

template<std::integral Coordinate>
SquaredDistance squared_distance(
    const IndexedPoint<Coordinate>& first,
    const IndexedPoint<Coordinate>& second
){
    const __uint128_t x = square_difference(first.x, second.x);
    const __uint128_t y = square_difference(first.y, second.y);
    const __uint128_t low = x + y;
    return {low < x, low};
}

struct Result{
    std::size_t first = std::numeric_limits<std::size_t>::max();
    std::size_t second = std::numeric_limits<std::size_t>::max();
    SquaredDistance squared_distance{};

    bool exists() const{
        return first != std::numeric_limits<std::size_t>::max();
    }
};

inline void update(
    Result& result,
    std::size_t first,
    std::size_t second,
    const SquaredDistance& distance
){
    if(first > second) std::swap(first, second);
    if(!result.exists() || distance < result.squared_distance
        || (distance == result.squared_distance
            && std::pair{first, second} < std::pair{result.first, result.second})){
        result = {first, second, distance};
    }
}

}  // namespace closest_pair_indices_detail

template<std::integral Coordinate>
ClosestPairResult closest_pair_indices(
    const std::vector<std::pair<Coordinate, Coordinate>>& points
){
    using IndexedPoint = closest_pair_indices_detail::IndexedPoint<Coordinate>;
    if(points.size() < 2) return {};

    std::vector<IndexedPoint> sorted;
    sorted.reserve(points.size());
    for(std::size_t index = 0; index < points.size(); ++index){
        sorted.push_back({points[index].first, points[index].second, index});
    }
    std::sort(sorted.begin(), sorted.end(), [](const auto& left, const auto& right){
        if(left.x != right.x) return left.x < right.x;
        if(left.y != right.y) return left.y < right.y;
        return left.index < right.index;
    });

    using Result = closest_pair_indices_detail::Result;
    Result duplicate_result;
    for(std::size_t index = 1; index < sorted.size(); ++index){
        if(sorted[index - 1].x == sorted[index].x
            && sorted[index - 1].y == sorted[index].y){
            closest_pair_indices_detail::update(
                duplicate_result,
                sorted[index - 1].index,
                sorted[index].index,
                {}
            );
        }
    }
    if(duplicate_result.exists()){
        return {duplicate_result.first, duplicate_result.second, 0};
    }

    const auto by_y = [](const IndexedPoint& first, const IndexedPoint& second){
        if(first.y != second.y) return first.y < second.y;
        if(first.x != second.x) return first.x < second.x;
        return first.index < second.index;
    };
    std::vector<IndexedPoint> buffer = sorted;
    std::vector<const IndexedPoint*> left_strip, right_strip;
    Result result;
    using closest_pair_indices_detail::square_nonnegative_difference;
    using closest_pair_indices_detail::squared_distance;
    using closest_pair_indices_detail::update;

    // Both buffers enter a segment in x order. Children write their y order into source.
    const auto solve = [&](auto&& self, std::vector<IndexedPoint>& source,
        std::vector<IndexedPoint>& destination, std::size_t left, std::size_t right) -> void{
        if(right - left <= 4){
            for(std::size_t first = left; first < right; ++first){
                for(std::size_t second = first + 1; second < right; ++second){
                    update(result, source[first].index, source[second].index,
                           squared_distance(source[first], source[second]));
                }
            }
            std::sort(destination.begin() + left, destination.begin() + right, by_y);
            return;
        }

        const std::size_t middle = left + (right - left) / 2;
        const Coordinate middle_x = source[middle].x;
        self(self, destination, source, left, middle);
        self(self, destination, source, middle, right);

        left_strip.clear();
        right_strip.clear();
        std::size_t first = left, second = middle;
        for(std::size_t out = left; out < right; ++out){
            const bool from_left = second == right
                || (first < middle && !by_y(source[second], source[first]));
            const auto& point = from_left ? source[first++] : source[second++];
            destination[out] = point;
            const auto x_from_middle = from_left ? square_nonnegative_difference(middle_x, point.x)
                : square_nonnegative_difference(point.x, middle_x);
            if(!result.squared_distance.high && x_from_middle > result.squared_distance.low) continue;

            const auto& opposite = from_left ? right_strip : left_strip;
            for(auto candidate = opposite.rbegin(); candidate != opposite.rend(); ++candidate){
                const auto& other = **candidate;
                const __uint128_t y = square_nonnegative_difference(point.y, other.y);
                if(!result.squared_distance.high && y > result.squared_distance.low) break;
                const __uint128_t x = from_left ? square_nonnegative_difference(other.x, point.x)
                    : square_nonnegative_difference(point.x, other.x);
                const __uint128_t low = x + y;
                update(result, point.index, other.index, {low < x, low});
            }
            (from_left ? left_strip : right_strip).push_back(&point);
        }
    };
    solve(solve, sorted, buffer, 0, sorted.size());
    return {
        result.first,
        result.second,
        result.squared_distance.to_exact(),
    };
}

#endif  // CPPLIB_SRC_ALGORITHM_GEOMETRY_2D_RESULT_POINT_SET_CLOSEST_PAIR_INDICES_POINTS_HPP_INCLUDED
