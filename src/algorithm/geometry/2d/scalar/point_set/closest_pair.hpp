#ifndef CPPLIB_SRC_ALGORITHM_GEOMETRY_2D_SCALAR_POINT_SET_CLOSEST_PAIR_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GEOMETRY_2D_SCALAR_POINT_SET_CLOSEST_PAIR_HPP_INCLUDED

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

#include "../point/abs.hpp"

inline long double closest_pair(std::vector<Point> points){
    const int size = static_cast<int>(points.size());
    if(size < 2) return std::numeric_limits<long double>::infinity();
    std::sort(
        points.begin(), points.end(),
        [](const Point& left, const Point& right){
            if(left.x != right.x) return left.x < right.x;
            return left.y < right.y;
        }
    );
    if(points.front().x == points.back().x && std::isfinite(points.front().x)
        && std::isfinite(points.front().y) && std::isfinite(points.back().y)){
        long double closest = std::numeric_limits<long double>::infinity();
        for(int i = 1; i < size; ++i){
            closest = std::min(closest, std::abs(points[i].y - points[i - 1].y));
        }
        return closest;
    }
    const auto duplicate = std::adjacent_find(points.begin(), points.end(),
        [](const Point& left, const Point& right){
            return left.x == right.x && left.y == right.y
                && std::isfinite(left.x) && std::isfinite(left.y);
        });
    if(duplicate != points.end()) return 0;
    std::vector<Point> buffer = points;
    const auto by_y = [](const Point& first, const Point& second){
        if(first.y != second.y) return first.y < second.y;
        return first.x < second.x;
    };
    const auto solve = [&](auto&& self, std::vector<Point>& source,
                           std::vector<Point>& destination, int left, int right) -> long double {
        if(right - left <= 1){
            return std::numeric_limits<long double>::infinity();
        }
        const int middle = left + (right - left) / 2;
        const long double middle_x = source[static_cast<std::size_t>(middle)].x;
        // The children write y-sorted runs into source, ready for this merge.
        long double result = std::min(
            self(self, destination, source, left, middle),
            self(self, destination, source, middle, right)
        );
        std::merge(
            source.begin() + left, source.begin() + middle,
            source.begin() + middle, source.begin() + right,
            destination.begin() + left, by_y
        );
        int count = 0;
        // After the merge, the source slice can hold the strip candidates.
        for(int index = left; index < right; ++index){
            const Point& point = destination[static_cast<std::size_t>(index)];
            if(std::abs(point.x - middle_x) >= result) continue;
            for(int candidate = count - 1; candidate >= 0; --candidate){
                const Point difference = point -
                    source[static_cast<std::size_t>(left + candidate)];
                if(difference.y >= result) break;
                result = std::min(result, abs(difference));
            }
            source[static_cast<std::size_t>(left + count++)] = point;
        }
        return result;
    };
    return solve(solve, points, buffer, 0, size);
}

#endif  // CPPLIB_SRC_ALGORITHM_GEOMETRY_2D_SCALAR_POINT_SET_CLOSEST_PAIR_HPP_INCLUDED
