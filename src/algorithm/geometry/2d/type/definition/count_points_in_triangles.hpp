#ifndef CPPLIB_SRC_ALGORITHM_GEOMETRY_2D_TYPE_DEFINITION_COUNT_POINTS_IN_TRIANGLES_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GEOMETRY_2D_TYPE_DEFINITION_COUNT_POINTS_IN_TRIANGLES_HPP_INCLUDED

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

template<std::integral Coordinate, class Weight = int>
class CountPointsInTriangles{
    struct Point{
        Coordinate x;
        Coordinate y;
        Weight weight{};
    };

    struct FenwickTree{
        std::vector<Weight> values;

        explicit FenwickTree(std::size_t size) : values(size + 1, 0){}

        void add(std::size_t index, const Weight& weight){
            for(++index; index < values.size(); index += index & -index){
                values[index] += weight;
            }
        }

        Weight prefix_sum(std::size_t end) const{
            Weight result = 0;
            for(; end > 0; end -= end & -end) result += values[end];
            return result;
        }
    };

    using Difference = std::conditional_t<
        std::numeric_limits<Coordinate>::digits < std::numeric_limits<std::int64_t>::digits,
        std::int64_t, __int128_t>;
    struct Direction{
        Difference x, y;
        std::size_t vertex;
    };

    static Direction direction(const Point& origin, const Point& point, std::size_t vertex = 0){
        return {
            static_cast<Difference>(point.x) - static_cast<Difference>(origin.x),
            static_cast<Difference>(point.y) - static_cast<Difference>(origin.y),
            vertex
        };
    }
    static __int128_t direction_cross(const Direction& left, const Direction& right){
        return static_cast<__int128_t>(left.x) * right.y - static_cast<__int128_t>(left.y) * right.x;
    }

    static bool less_yx(const Point& first, const Point& second){
        if(first.y != second.y) return first.y < second.y;
        return first.x < second.x;
    }

    static __int128_t cross(
        const Point& first,
        const Point& second,
        const Point& third
    ){
        const __int128_t first_x = static_cast<__int128_t>(first.x)
            - static_cast<__int128_t>(third.x);
        const __int128_t first_y = static_cast<__int128_t>(first.y)
            - static_cast<__int128_t>(third.y);
        const __int128_t second_x = static_cast<__int128_t>(second.x)
            - static_cast<__int128_t>(third.x);
        const __int128_t second_y = static_cast<__int128_t>(second.y)
            - static_cast<__int128_t>(third.y);
        return first_x * second_y - first_y * second_x;
    }

public:
    CountPointsInTriangles(
        const std::vector<std::pair<Coordinate, Coordinate>>& vertices,
        const std::vector<std::pair<Coordinate, Coordinate>>& query_points,
        const std::vector<Weight>& weights = {}
    ){
        if(!weights.empty() && weights.size() != query_points.size()){
            throw std::invalid_argument("triangle point weight size mismatch");
        }
        if(query_points.size() > static_cast<std::size_t>(
            std::numeric_limits<int>::max()
        ))[[unlikely]]{
            throw std::length_error(
                "CountPointsInTriangles has too many query points");
        }
        vertices_.reserve(vertices.size());
        for(const auto& [x, y]: vertices) vertices_.push_back({x, y});
        std::vector<Point> points;
        points.reserve(query_points.size());
        for(std::size_t i = 0; i < query_points.size(); ++i){
            const auto& [x, y] = query_points[i];
            points.push_back({x, y, weights.empty() ? Weight{1} : weights[i]});
        }

        const std::size_t size = vertices_.size();
        point_left_.assign(size, 0);
        point_on_.assign(size, 0);
        edge_left_.assign(size, std::vector<Weight>(size, 0));
        edge_on_.assign(size, std::vector<Weight>(size, 0));

        std::sort(points.begin(), points.end(), less_yx);
        std::vector<Weight> point_prefix(points.size() + 1, 0);
        for(std::size_t i = 0; i < points.size(); ++i){
            point_prefix[i + 1] = point_prefix[i] + points[i].weight;
        }
        for(std::size_t vertex = 0; vertex < size; ++vertex){
            const Point& value = vertices_[vertex];
            const auto y_begin = std::lower_bound(
                points.begin(), points.end(), value.y,
                [](const Point& point, Coordinate y){ return point.y < y; }
            );
            const auto y_end = std::upper_bound(
                y_begin, points.end(), value.y,
                [](Coordinate y, const Point& point){ return y < point.y; }
            );
            const auto x_begin = std::lower_bound(
                y_begin, y_end, value.x,
                [](const Point& point, Coordinate x){ return point.x < x; }
            );
            const auto x_end = std::upper_bound(
                x_begin, y_end, value.x,
                [](Coordinate x, const Point& point){ return x < point.x; }
            );
            point_left_[vertex] = point_prefix[x_begin - points.begin()]
                - point_prefix[y_begin - points.begin()];
            point_on_[vertex] = point_prefix[x_end - points.begin()]
                - point_prefix[x_begin - points.begin()];
        }

        std::vector<std::size_t> by_height(size), ranks(size);
        std::iota(by_height.begin(), by_height.end(), std::size_t{0});
        std::sort(by_height.begin(), by_height.end(), [&](std::size_t left, std::size_t right){
            return less_yx(vertices_[left], vertices_[right]);
        });
        std::vector<Direction> slopes;
        slopes.reserve(size);
        for(std::size_t first = 0; first < size; ++first){
            const Point& origin = vertices_[first];
            const auto upper_vertices = std::upper_bound(
                by_height.begin(), by_height.end(), origin.y,
                [&](Coordinate y, std::size_t vertex){ return y < vertices_[vertex].y; });
            if(upper_vertices == by_height.end()) continue;

            slopes.clear();
            for(auto it = upper_vertices; it != by_height.end(); ++it){
                slopes.push_back(direction(origin, vertices_[*it], *it));
            }
            const auto less_slope = [](const Direction& left, const Direction& right){
                return direction_cross(left, right) < 0;
            };
            std::sort(slopes.begin(), slopes.end(), less_slope);
            std::size_t distinct = 0;
            for(const Direction& slope: slopes){
                if(distinct == 0 || direction_cross(slopes[distinct - 1], slope) != 0){
                    slopes[distinct++] = slope;
                }
                ranks[slope.vertex] = distinct - 1;
            }
            slopes.resize(distinct);

            FenwickTree tree(distinct + 1);
            std::vector<Weight> on(distinct, 0);
            auto point = std::upper_bound(
                points.begin(), points.end(), origin.y,
                [](Coordinate y, const Point& candidate){ return y < candidate.y; });
            for(auto it = upper_vertices; it != by_height.end(); ++it){
                const std::size_t second = *it;
                for(; point != points.end() && point->y < vertices_[second].y; ++point){
                    const Direction candidate = direction(origin, *point);
                    const auto position = std::lower_bound(
                        slopes.begin(), slopes.end(), candidate, less_slope);
                    if(position == slopes.end()) continue;
                    const auto rank = static_cast<std::size_t>(position - slopes.begin());
                    const bool equal = direction_cross(*position, candidate) == 0;
                    if(equal) on[rank] += point->weight;
                    // Equal slopes contribute only to the strict prefixes of later slopes.
                    tree.add(rank + static_cast<std::size_t>(equal), point->weight);
                }
                const auto rank = ranks[second];
                edge_left_[first][second] = tree.prefix_sum(rank + 1);
                edge_on_[first][second] = on[rank];
            }
        }
    }

    Weight count(std::size_t first, std::size_t second, std::size_t third) const{
        if(first >= vertices_.size() || second >= vertices_.size()
            || third >= vertices_.size())[[unlikely]]{
            throw std::out_of_range("CountPointsInTriangles::count");
        }
        if(less_yx(vertices_[second], vertices_[first])){
            std::swap(first, second);
        }
        if(less_yx(vertices_[third], vertices_[second])){
            std::swap(second, third);
        }
        if(less_yx(vertices_[second], vertices_[first])){
            std::swap(first, second);
        }

        const __int128_t determinant = cross(
            vertices_[first], vertices_[second], vertices_[third]
        );
        if(determinant == 0) return 0;

        Weight result = 0;
        if(vertices_[first].y == vertices_[second].y){
            result = edge_left_[second][third]
                - edge_left_[first][third] - edge_on_[first][third];
        }else if(vertices_[second].y == vertices_[third].y){
            result = edge_left_[first][third]
                - edge_left_[first][second] - edge_on_[first][second];
        }else if(determinant < 0){
            result = edge_left_[first][third]
                - edge_left_[second][third] - edge_on_[second][third]
                - edge_left_[first][second] - edge_on_[first][second]
                - point_left_[second] - point_on_[second];
        }else{
            result = edge_left_[first][second] + edge_left_[second][third]
                + point_left_[second]
                - edge_left_[first][third] - edge_on_[first][third];
        }
        return result;
    }

    std::size_t vertex_count() const{
        return vertices_.size();
    }

private:
    std::vector<Point> vertices_;
    std::vector<Weight> point_left_;
    std::vector<Weight> point_on_;
    std::vector<std::vector<Weight>> edge_left_;
    std::vector<std::vector<Weight>> edge_on_;
};

#endif  // CPPLIB_SRC_ALGORITHM_GEOMETRY_2D_TYPE_DEFINITION_COUNT_POINTS_IN_TRIANGLES_HPP_INCLUDED
