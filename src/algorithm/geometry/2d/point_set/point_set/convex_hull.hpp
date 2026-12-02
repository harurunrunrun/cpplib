#ifndef CPPLIB_SRC_ALGORITHM_GEOMETRY_2D_POINT_SET_POINT_SET_CONVEX_HULL_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GEOMETRY_2D_POINT_SET_POINT_SET_CONVEX_HULL_HPP_INCLUDED

#include <concepts>
#include <utility>
#include <vector>

#include "../../detail/point_set/convex_hull_construction_detail.hpp"
#include "../../integer/scalar/integer_orientation.hpp"

inline std::vector<Point> convex_hull(std::vector<Point> points){
    return convex_hull_detail::build_convex_hull(std::move(points), false);
}

template<std::integral Coordinate>
inline std::vector<IntegerPoint<Coordinate>> integer_convex_hull(
    std::vector<IntegerPoint<Coordinate>> points
){
    using PointType = IntegerPoint<Coordinate>;
    points = convex_hull_detail::sorted_unique_points(std::move(points));
    if(points.size() <= 1) return points;
    return convex_hull_detail::build_hull_from_sorted(
        points, false,
        [](const PointType& first, const PointType& middle, const PointType& last){
            return integer_orientation(first, middle, last);
        }
    );
}

#endif  // CPPLIB_SRC_ALGORITHM_GEOMETRY_2D_POINT_SET_POINT_SET_CONVEX_HULL_HPP_INCLUDED
