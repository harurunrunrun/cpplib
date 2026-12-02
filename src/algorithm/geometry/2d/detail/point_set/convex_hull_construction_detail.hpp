#ifndef CPPLIB_SRC_ALGORITHM_GEOMETRY_2D_DETAIL_POINT_SET_CONVEX_HULL_CONSTRUCTION_DETAIL_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GEOMETRY_2D_DETAIL_POINT_SET_CONVEX_HULL_CONSTRUCTION_DETAIL_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

#include "../segment_point_set/advanced_convex_geometry_detail.hpp"

namespace convex_hull_detail{

template<class PointType>
inline std::vector<PointType> sorted_unique_points(std::vector<PointType> points){
    std::sort(points.begin(), points.end());
    points.erase(std::unique(
        points.begin(), points.end(),
        [](const PointType& left, const PointType& right){
            return left.x == right.x && left.y == right.y;
        }
    ), points.end());
    return points;
}

struct FloatingTurn{
    int operator()(const Point& first, const Point& middle, const Point& last) const{
        return advanced_geometry_detail::cross_sign(middle - first, last - middle);
    }
};

template<class PointType, class Turn = FloatingTurn>
inline std::vector<PointType> build_chain_from_sorted(
    const std::vector<PointType>& points,
    bool upper,
    bool keep_collinear,
    Turn orientation = {}
){
    std::vector<PointType> chain;
    chain.reserve(points.size());
    for(const PointType& point: points){
        while(chain.size() >= 2){
            const int turn = orientation(
                chain[chain.size() - 2], chain.back(), point
            );
            const bool invalid = upper
                ? (keep_collinear ? turn > 0 : turn >= 0)
                : (keep_collinear ? turn < 0 : turn <= 0);
            if(!invalid) break;
            chain.pop_back();
        }
        chain.push_back(point);
    }
    return chain;
}

template<class PointType, class Turn = FloatingTurn>
inline std::vector<PointType> build_hull_from_sorted(
    const std::vector<PointType>& points,
    bool keep_collinear,
    Turn orientation = {}
){
    std::vector<PointType> lower = build_chain_from_sorted(
        points, false, keep_collinear, orientation
    );
    const std::vector<PointType> upper = build_chain_from_sorted(
        points, true, keep_collinear, orientation
    );
    lower.reserve(lower.size() + upper.size() - 2);
    for(std::size_t index = upper.size() - 1; index-- > 1;){
        lower.push_back(upper[index]);
    }
    return lower;
}

inline std::vector<Point> build_convex_hull(
    std::vector<Point> points,
    bool keep_collinear
){
    points = sorted_unique_points(std::move(points));
    if(points.size() <= 1) return points;

    if(keep_collinear){
        bool all_collinear = true;
        for(std::size_t index = 2; index < points.size(); ++index){
            if(advanced_geometry_detail::cross_sign(
                points[1] - points[0], points[index] - points[0]
            ) != 0){
                all_collinear = false;
                break;
            }
        }
        if(all_collinear) return points;
    }

    return build_hull_from_sorted(points, keep_collinear);
}

}  // namespace convex_hull_detail

#endif  // CPPLIB_SRC_ALGORITHM_GEOMETRY_2D_DETAIL_POINT_SET_CONVEX_HULL_CONSTRUCTION_DETAIL_HPP_INCLUDED
