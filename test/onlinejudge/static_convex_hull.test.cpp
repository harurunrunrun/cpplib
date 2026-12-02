// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/static_convex_hull

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <utility>
#include <vector>

#include "../../src/algorithm/geometry/2d/point_set/point_set/convex_hull.hpp"

int main(){
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int test_count;
    std::cin >> test_count;
    while(test_count-- > 0){
        using PointType = IntegerPoint<std::int32_t>;
        std::size_t size;
        std::cin >> size;
        std::vector<PointType> points(size);
        for(PointType& point: points) std::cin >> point.x >> point.y;
        const auto hull = integer_convex_hull(std::move(points));
        std::cout << hull.size() << '\n';
        for(const PointType& point: hull){
            std::cout << point.x << ' ' << point.y << '\n';
        }
    }
}
