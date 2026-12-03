#ifndef CPPLIB_SRC_ALGORITHM_GEOMETRY_2D_POINT_SET_POINT_SET_SORT_POINTS_BY_ARGUMENT_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GEOMETRY_2D_POINT_SET_POINT_SET_SORT_POINTS_BY_ARGUMENT_HPP_INCLUDED

#include <algorithm>
#include <vector>

#include "../../aggregate/all/types.hpp"

namespace sort_points_by_argument_detail{

inline int sector(const Point& point){
    if(point.y < 0) return -1;
    if(point.y == 0 && point.x >= 0) return 0;
    return 1;
}

struct Less{
    static bool within_sector(const Point& left, const Point& right){
        const long double determinant =
            left.x * right.y - left.y * right.x;
        if(determinant != 0) return determinant > 0;
        if(left.x != right.x) return left.x < right.x;
        return left.y < right.y;
    }

    bool operator()(const Point& left, const Point& right) const{
        const int left_sector = sector(left);
        const int right_sector = sector(right);
        if(left_sector != right_sector) return left_sector < right_sector;
        return within_sector(left, right);
    }
};

}  // namespace sort_points_by_argument_detail

inline std::vector<Point> sort_points_by_argument(std::vector<Point> points){
    using sort_points_by_argument_detail::Less;
    if(std::is_sorted(points.begin(), points.end(), Less{})) return points;
    const auto lower_end = std::partition(points.begin(), points.end(), [](const Point& point){
        return point.y < 0;
    });
    const auto axis_end = std::partition(lower_end, points.end(), [](const Point& point){
        return point.y == 0 && point.x >= 0;
    });
    const auto within_sector = [](const Point& left, const Point& right){
        return Less::within_sector(left, right);
    };
    std::sort(points.begin(), lower_end, within_sector);
    std::sort(lower_end, axis_end, [](const Point& left, const Point& right){ return left.x < right.x; });
    std::sort(axis_end, points.end(), within_sector);
    return points;
}

#endif  // CPPLIB_SRC_ALGORITHM_GEOMETRY_2D_POINT_SET_POINT_SET_SORT_POINTS_BY_ARGUMENT_HPP_INCLUDED
