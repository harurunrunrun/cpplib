// competitive-verifier: STANDALONE

#include "../../src/algorithm/geometry/2d/point_set/point_set/convex_hull.hpp"
#include "geometry_2d_test_common.hpp"

#include <cassert>
#include <cstdint>
#include <limits>
#include <vector>

void check_integer_convex_hull(){
    using PointType = IntegerPoint<std::int64_t>;
    const PointType origin{0, 0};
    const PointType first{1000000000, 999999999};
    const PointType second{999999999, 999999998};
    const std::vector<PointType> thin_triangle{origin, second, first};
    assert(integer_convex_hull(std::vector{first, second, origin}) == thin_triangle);

    constexpr auto low = std::numeric_limits<std::int64_t>::min();
    constexpr auto high = std::numeric_limits<std::int64_t>::max();
    const std::vector<PointType> full_range{{low, low}, {high, low}, {high, high}, {low, high}};
    assert(integer_convex_hull(std::vector<PointType>{
        {high, high}, {low, low}, {low, high}, {high, low}, {0, low}, {high, low}, origin
    }) == full_range);
}

int main(){
    check_integer_convex_hull();
    geometry_test_setup_output();
    int queries;
    std::cin >> queries;
    while(queries-- > 0){
        int size;
        std::cin >> size;
        std::vector<Point> points(static_cast<std::size_t>(size));
        for(Point& point: points) std::cin >> point.x >> point.y;
        const std::vector<Point> hull = convex_hull(points);
        std::cout << hull.size() << '\n';
        for(const Point& point: hull) geometry_test_print_point(point);
    }
}
