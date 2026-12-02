#ifndef CPPLIB_SRC_ALGORITHM_GEOMETRY_2D_RESULT_POINT_SET_DELAUNAY_TRIANGULATION_POINTS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GEOMETRY_2D_RESULT_POINT_SET_DELAUNAY_TRIANGULATION_POINTS_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <set>
#include <stdexcept>
#include <tuple>
#include <utility>
#include <vector>

#include "../../scalar/point_point/cross.hpp"
#include "../../type/definition/delaunay_triangulation_result.hpp"

namespace delaunay_triangulation_detail{

inline int robust_sign(long double value, long double magnitude){
    const long double tolerance = 64.0L * std::numeric_limits<long double>::epsilon() * magnitude;
    return (value > tolerance) - (value < -tolerance);
}

inline bool point_equal(const Point& first, const Point& second){
    return geometry_sign(first.x - second.x) == 0
        && geometry_sign(first.y - second.y) == 0;
}

inline int circumcircle_sign(
    Point first,
    Point second,
    Point third,
    const Point& query
){
    first -= query;
    second -= query;
    third -= query;
    const long double first_cross = cross(second, third);
    const long double second_cross = cross(third, first);
    const long double third_cross = cross(first, second);
    const long double first_norm = first.x * first.x + first.y * first.y;
    const long double second_norm = second.x * second.x + second.y * second.y;
    const long double third_norm = third.x * third.x + third.y * third.y;
    const long double first_term = first_cross * first_norm;
    const long double second_term = second_cross * second_norm;
    const long double third_term = third_cross * third_norm;
    const long double value = first_term + second_term + third_term;
    const long double magnitude = std::abs(first_term)
        + std::abs(second_term) + std::abs(third_term);
    return robust_sign(value, magnitude);
}

inline bool in_circumcircle(
    Point first,
    Point second,
    Point third,
    const Point& query
){
    return circumcircle_sign(first, second, third, query) > 0;
}

// 浮動小数点展開（成分は絶対値の昇順で互いに重ならない）による厳密演算。
// 分割統治の併合は外接円判定が実際の配置と矛盾しないことを前提とするため、
// 許容誤差で 0 と判定された場合だけ厳密に符号を求める。
using Expansion = std::vector<long double>;

inline void two_sum(long double first, long double second,
                    long double& sum, long double& error){
    sum = first + second;
    const long double second_virtual = sum - first;
    const long double first_virtual = sum - second_virtual;
    error = (first - first_virtual) + (second - second_virtual);
}

inline void split(long double value, long double& high, long double& low){
    constexpr long double splitter = 4294967297.0L;
    const long double scaled = splitter * value;
    const long double big = scaled - value;
    high = scaled - big;
    low = value - high;
}

inline void two_product(long double first, long double second,
                        long double& product, long double& error){
    product = first * second;
    long double first_high, first_low, second_high, second_low;
    split(first, first_high, first_low);
    split(second, second_high, second_low);
    error = first_low * second_low - (((product - first_high * second_high)
        - first_low * second_high) - first_high * second_low);
}

inline Expansion grow_expansion(const Expansion& expansion, long double value){
    Expansion result;
    result.reserve(expansion.size() + 1);
    long double carry = value;
    for(const long double component: expansion){
        long double error;
        two_sum(carry, component, carry, error);
        if(error != 0.0L) result.push_back(error);
    }
    if(carry != 0.0L) result.push_back(carry);
    return result;
}

inline Expansion expansion_sum(Expansion first, const Expansion& second){
    for(const long double component: second){
        first = grow_expansion(first, component);
    }
    return first;
}

inline Expansion expansion_product(const Expansion& first, const Expansion& second){
    Expansion result;
    for(const long double left: first){
        for(const long double right: second){
            long double product, error;
            two_product(left, right, product, error);
            if(error != 0.0L) result = grow_expansion(result, error);
            result = grow_expansion(result, product);
        }
    }
    return result;
}

inline Expansion exact_difference(long double first, long double second){
    long double difference, error;
    two_sum(first, -second, difference, error);
    Expansion result;
    if(error != 0.0L) result.push_back(error);
    if(difference != 0.0L) result.push_back(difference);
    return result;
}

inline int expansion_sign(const Expansion& expansion){
    if(expansion.empty()) return 0;
    return expansion.back() > 0.0L ? 1 : -1;
}

inline Expansion negate_expansion(Expansion expansion){
    for(long double& component: expansion) component = -component;
    return expansion;
}

// cross(second - first, third - first) を厳密に表す展開。
inline Expansion exact_orientation_expansion(
    const Point& first,
    const Point& second,
    const Point& third
){
    const Expansion left_x = exact_difference(second.x, first.x);
    const Expansion left_y = exact_difference(second.y, first.y);
    const Expansion right_x = exact_difference(third.x, first.x);
    const Expansion right_y = exact_difference(third.y, first.y);
    return expansion_sum(
        expansion_product(left_x, right_y),
        negate_expansion(expansion_product(left_y, right_x))
    );
}

inline long double expansion_estimate(const Expansion& expansion){
    long double result = 0.0L;
    for(const long double component: expansion) result += component;
    return result;
}

// 向きの判定。誤差の上界で符号が決まらないときは厳密に求める。
inline int orientation(const Point& first, const Point& second, const Point& third){
    const Point left = second - first;
    const Point right = third - first;
    const long double value = cross(left, right);
    const long double magnitude = std::abs(left.x * right.y)
        + std::abs(left.y * right.x);
    const int sign = robust_sign(value, magnitude);
    if(sign != 0) return sign;
    return expansion_sign(exact_orientation_expansion(first, second, third));
}

inline int exact_circumcircle_sign(
    const Point& first,
    const Point& second,
    const Point& third,
    const Point& query
){
    const Expansion first_x = exact_difference(first.x, query.x);
    const Expansion first_y = exact_difference(first.y, query.y);
    const Expansion second_x = exact_difference(second.x, query.x);
    const Expansion second_y = exact_difference(second.y, query.y);
    const Expansion third_x = exact_difference(third.x, query.x);
    const Expansion third_y = exact_difference(third.y, query.y);
    const auto exact_cross = [](const Expansion& left_x, const Expansion& left_y,
                                const Expansion& right_x, const Expansion& right_y){
        return expansion_sum(
            expansion_product(left_x, right_y),
            negate_expansion(expansion_product(left_y, right_x))
        );
    };
    const auto exact_norm = [](const Expansion& x, const Expansion& y){
        return expansion_sum(expansion_product(x, x), expansion_product(y, y));
    };
    Expansion value = expansion_product(
        exact_cross(second_x, second_y, third_x, third_y),
        exact_norm(first_x, first_y)
    );
    value = expansion_sum(value, expansion_product(
        exact_cross(third_x, third_y, first_x, first_y),
        exact_norm(second_x, second_y)
    ));
    value = expansion_sum(value, expansion_product(
        exact_cross(first_x, first_y, second_x, second_y),
        exact_norm(third_x, third_y)
    ));
    return expansion_sign(value);
}

inline bool in_circumcircle_exact(
    const Point& first,
    const Point& second,
    const Point& third,
    const Point& query
){
    const Point first_offset = first - query;
    const Point second_offset = second - query;
    const Point third_offset = third - query;
    const auto term = [](const Point& left, const Point& right, const Point& lifted,
                         long double& permanent){
        const long double norm = lifted.x * lifted.x + lifted.y * lifted.y;
        permanent += (std::abs(left.x * right.y) + std::abs(left.y * right.x)) * norm;
        return cross(left, right) * norm;
    };
    long double permanent = 0.0L;
    const long double value =
        term(second_offset, third_offset, first_offset, permanent)
        + term(third_offset, first_offset, second_offset, permanent)
        + term(first_offset, second_offset, third_offset, permanent);
    // 誤差の上界（Shewchuk の静的誤差評価より十分大きい）を超えれば符号は確定する。
    const int sign = robust_sign(value, permanent);
    if(sign != 0) return sign > 0;
    return exact_circumcircle_sign(first, second, third, query) > 0;
}

class Builder{
    struct DirectedEdge{
        int to = 0;
        int counterclockwise = 0;
        int clockwise = 0;
        int reverse = 0;
        bool enabled = false;
    };

public:
    explicit Builder(std::vector<Point> positions)
        : positions_(std::move(positions)){
        if(positions_.size() >= 2){
            static_cast<void>(solve_range(0, static_cast<int>(positions_.size())));
        }
    }

    std::vector<std::pair<int, int>> edges() const{
        std::vector<std::pair<int, int>> result;
        for(int edge = 0; edge < static_cast<int>(edges_.size()); ++edge){
            if(!edges_[static_cast<std::size_t>(edge)].enabled) continue;
            const int reverse = edges_[static_cast<std::size_t>(edge)].reverse;
            if(edge < reverse) continue;
            int first = edges_[static_cast<std::size_t>(edge)].to;
            int second = edges_[static_cast<std::size_t>(reverse)].to;
            if(first > second) std::swap(first, second);
            result.push_back({first, second});
        }
        std::sort(result.begin(), result.end());
        result.erase(std::unique(result.begin(), result.end()), result.end());
        return result;
    }

private:
    int allocate_edge(){
        if(free_edges_.empty()){
            edges_.push_back({});
            return static_cast<int>(edges_.size()) - 1;
        }
        const int result = free_edges_.back();
        free_edges_.pop_back();
        return result;
    }

    std::pair<int, int> add_edge(int first, int second){
        const int forward = allocate_edge();
        const int backward = allocate_edge();
        edges_[static_cast<std::size_t>(forward)] = {
            second, forward, forward, backward, true
        };
        edges_[static_cast<std::size_t>(backward)] = {
            first, backward, backward, forward, true
        };
        return {forward, backward};
    }

    void erase_directed_edge(int edge){
        DirectedEdge& current = edges_[static_cast<std::size_t>(edge)];
        edges_[static_cast<std::size_t>(current.counterclockwise)].clockwise =
            current.clockwise;
        edges_[static_cast<std::size_t>(current.clockwise)].counterclockwise =
            current.counterclockwise;
        current.enabled = false;
    }

    void erase_edge(int edge){
        const int reverse = edges_[static_cast<std::size_t>(edge)].reverse;
        erase_directed_edge(edge);
        erase_directed_edge(reverse);
        free_edges_.push_back(edge);
        free_edges_.push_back(reverse);
    }

    void insert_counterclockwise_after(int edge, int after){
        const int next = edges_[static_cast<std::size_t>(after)].counterclockwise;
        edges_[static_cast<std::size_t>(edge)].counterclockwise = next;
        edges_[static_cast<std::size_t>(next)].clockwise = edge;
        edges_[static_cast<std::size_t>(edge)].clockwise = after;
        edges_[static_cast<std::size_t>(after)].counterclockwise = edge;
    }

    void insert_clockwise_after(int edge, int after){
        const int next = edges_[static_cast<std::size_t>(after)].clockwise;
        edges_[static_cast<std::size_t>(edge)].clockwise = next;
        edges_[static_cast<std::size_t>(next)].counterclockwise = edge;
        edges_[static_cast<std::size_t>(edge)].counterclockwise = after;
        edges_[static_cast<std::size_t>(after)].clockwise = edge;
    }

    int orientation(int first, int second, int third) const{
        return delaunay_triangulation_detail::orientation(
            positions_[static_cast<std::size_t>(first)],
            positions_[static_cast<std::size_t>(second)],
            positions_[static_cast<std::size_t>(third)]
        );
    }

    std::pair<int, int> next_vertex(int edge) const{
        const int vertex = edges_[static_cast<std::size_t>(edge)].to;
        const int next = edges_[static_cast<std::size_t>(
            edges_[static_cast<std::size_t>(edge)].reverse
        )].counterclockwise;
        return {vertex, next};
    }

    std::pair<int, int> previous_vertex(int edge) const{
        const int previous_edge = edges_[static_cast<std::size_t>(edge)].clockwise;
        return {
            edges_[static_cast<std::size_t>(previous_edge)].to,
            edges_[static_cast<std::size_t>(previous_edge)].reverse
        };
    }

    std::tuple<int, int, int, int> lower_tangent(
        int first,
        int first_edge,
        int second,
        int second_edge
    ) const{
        while(true){
            const auto [previous, previous_edge] = previous_vertex(first_edge);
            if(orientation(second, first, previous) > 0){
                first = previous;
                first_edge = previous_edge;
                continue;
            }
            const auto [next, next_edge] = next_vertex(second_edge);
            if(orientation(first, second, next) < 0){
                second = next;
                second_edge = next_edge;
                continue;
            }
            break;
        }
        return {first, first_edge, second, second_edge};
    }

    std::pair<int, int> extreme_vertex(int vertex, int edge, bool minimum) const{
        std::pair<int, int> result = {vertex, edge};
        int current_vertex = vertex;
        int current_edge = edge;
        do{
            std::tie(current_vertex, current_edge) = next_vertex(current_edge);
            if(minimum) result = std::min(result, std::pair{current_vertex, current_edge});
            else result = std::max(result, std::pair{current_vertex, current_edge});
        }while(current_edge != edge);
        return result;
    }

    bool in_circumcircle(int first, int second, int third, int query) const{
        return delaunay_triangulation_detail::in_circumcircle_exact(
            positions_[static_cast<std::size_t>(first)],
            positions_[static_cast<std::size_t>(second)],
            positions_[static_cast<std::size_t>(third)],
            positions_[static_cast<std::size_t>(query)]
        );
    }

    std::pair<int, int> merge_triangulations(
        int first,
        int first_edge,
        int second,
        int second_edge
    ){
        std::tie(first, first_edge) = extreme_vertex(first, first_edge, false);
        std::tie(second, second_edge) = extreme_vertex(second, second_edge, true);
        auto [lower_first, lower_first_edge, lower_second, lower_second_edge] =
            lower_tangent(first, first_edge, second, second_edge);
        auto [upper_second, upper_second_edge, upper_first, upper_first_edge] =
            lower_tangent(second, second_edge, first, first_edge);
        lower_second_edge = edges_[static_cast<std::size_t>(lower_second_edge)].clockwise;
        upper_second_edge = edges_[static_cast<std::size_t>(upper_second_edge)].clockwise;

        const auto [base_forward, base_backward] = add_edge(lower_first, lower_second);
        insert_clockwise_after(base_forward, lower_first_edge);
        insert_counterclockwise_after(base_backward, lower_second_edge);
        if(lower_first == upper_first) upper_first_edge = base_forward;
        if(lower_second == upper_second) upper_second_edge = base_backward;

        int first_vertex = lower_first;
        int current_first_edge = lower_first_edge;
        int second_vertex = lower_second;
        int current_second_edge = lower_second_edge;
        while(first_vertex != upper_first || second_vertex != upper_second){
            const int next_first_vertex =
                edges_[static_cast<std::size_t>(current_first_edge)].to;
            const int next_second_vertex =
                edges_[static_cast<std::size_t>(current_second_edge)].to;
            int next_first_edge =
                edges_[static_cast<std::size_t>(current_first_edge)].counterclockwise;
            int next_second_edge =
                edges_[static_cast<std::size_t>(current_second_edge)].clockwise;

            if(current_first_edge != upper_first_edge && next_first_edge != base_forward){
                const int candidate = edges_[static_cast<std::size_t>(next_first_edge)].to;
                if(in_circumcircle(
                    first_vertex, second_vertex, next_first_vertex, candidate
                )){
                    erase_edge(current_first_edge);
                    current_first_edge = next_first_edge;
                    continue;
                }
            }
            if(current_second_edge != upper_second_edge
                && next_second_edge != base_backward){
                const int candidate = edges_[static_cast<std::size_t>(next_second_edge)].to;
                if(in_circumcircle(
                    next_second_vertex, first_vertex, second_vertex, candidate
                )){
                    erase_edge(current_second_edge);
                    current_second_edge = next_second_edge;
                    continue;
                }
            }

            bool choose_first = current_second_edge == upper_second_edge;
            if(current_first_edge != upper_first_edge
                && current_second_edge != upper_second_edge){
                if(orientation(first_vertex, second_vertex, next_second_vertex) < 0){
                    choose_first = true;
                }else if(orientation(next_first_vertex, first_vertex, second_vertex) < 0){
                    choose_first = false;
                }else{
                    choose_first = in_circumcircle(
                        first_vertex,
                        second_vertex,
                        next_second_vertex,
                        next_first_vertex
                    );
                }
            }

            if(choose_first){
                next_first_edge = edges_[static_cast<std::size_t>(
                    edges_[static_cast<std::size_t>(current_first_edge)].reverse
                )].counterclockwise;
                const auto [forward, backward] = add_edge(
                    next_first_vertex, second_vertex
                );
                insert_clockwise_after(forward, next_first_edge);
                insert_counterclockwise_after(backward, current_second_edge);
                current_first_edge = next_first_edge;
                first_vertex = next_first_vertex;
            }else{
                next_second_edge = edges_[static_cast<std::size_t>(
                    edges_[static_cast<std::size_t>(current_second_edge)].reverse
                )].clockwise;
                const auto [backward, forward] = add_edge(
                    next_second_vertex, first_vertex
                );
                insert_counterclockwise_after(backward, next_second_edge);
                insert_clockwise_after(forward, current_first_edge);
                current_second_edge = next_second_edge;
                second_vertex = next_second_vertex;
            }
        }
        return {lower_first, base_forward};
    }

    std::pair<int, int> solve_range(int left, int right){
        if(right - left == 2){
            const auto [forward, backward] = add_edge(left, left + 1);
            static_cast<void>(backward);
            return {left, forward};
        }
        if(right - left == 3){
            const int first = left;
            const int second = left + 1;
            const int third = left + 2;
            const auto [first_second, second_first] = add_edge(first, second);
            const auto [second_third, third_second] = add_edge(second, third);
            const int direction = orientation(first, second, third);
            if(direction == 0){
                insert_counterclockwise_after(second_first, second_third);
                return {first, first_second};
            }
            const auto [first_third, third_first] = add_edge(first, third);
            if(direction > 0){
                insert_clockwise_after(first_second, first_third);
                insert_clockwise_after(second_third, second_first);
                insert_clockwise_after(third_first, third_second);
                return {first, first_second};
            }
            insert_counterclockwise_after(first_second, first_third);
            insert_counterclockwise_after(second_third, second_first);
            insert_counterclockwise_after(third_first, third_second);
            return {second, second_first};
        }
        const int middle = (left + right) / 2;
        const auto [first, first_edge] = solve_range(left, middle);
        const auto [second, second_edge] = solve_range(middle, right);
        return merge_triangulations(first, first_edge, second, second_edge);
    }

    std::vector<Point> positions_;
    std::vector<DirectedEdge> edges_;
    std::vector<int> free_edges_;
};

inline bool direction_less(const Point& first, const Point& second){
    const auto lower_half = [](const Point& direction){
        return direction.y < 0.0L
            || (direction.y == 0.0L && direction.x < 0.0L);
    };
    const bool first_lower = lower_half(first);
    const bool second_lower = lower_half(second);
    if(first_lower != second_lower) return !first_lower;
    const long double direction = cross(first, second);
    if(direction != 0.0L) return direction > 0.0L;
    const long double first_norm = first.x * first.x + first.y * first.y;
    const long double second_norm = second.x * second.x + second.y * second.y;
    if(first_norm != second_norm) return first_norm < second_norm;
    if(first.x != second.x) return first.x < second.x;
    return first.y < second.y;
}

template<class Emit>
void for_each_bounded_face(
    const std::vector<Point>& points,
    const std::vector<std::pair<int, int>>& edges,
    Emit emit
){
    std::vector<std::size_t> offset(points.size() + 1);
    for(const auto& [first, second]: edges){
        ++offset[first + 1];
        ++offset[second + 1];
    }
    std::partial_sum(offset.begin(), offset.end(), offset.begin());
    std::vector<std::size_t> outgoing(offset.back());
    {
        auto cursor = offset;
        for(std::size_t index = 0; index < edges.size(); ++index){
            const auto [first, second] = edges[index];
            outgoing[cursor[first]++] = 2 * index;
            outgoing[cursor[second]++] = 2 * index + 1;
        }
    }
    const auto target = [&](std::size_t half_edge){
        const auto& [first, second] = edges[half_edge / 2];
        return (half_edge & 1) ? first : second;
    };
    const auto lower_half = [](const Point& direction){
        return direction.y < 0.0L
            || (direction.y == 0.0L && direction.x < 0.0L);
    };
    std::vector<std::size_t> around_face(outgoing.size());
    for(std::size_t vertex = 0; vertex < points.size(); ++vertex){
        const auto begin = offset[vertex], end = offset[vertex + 1];
        std::sort(outgoing.begin() + begin, outgoing.begin() + end,
            [&](std::size_t first, std::size_t second){
                const Point& first_point = points[target(first)];
                const Point& second_point = points[target(second)];
                const Point first_direction = first_point - points[vertex];
                const Point second_direction = second_point - points[vertex];
                if(lower_half(first_direction) == lower_half(second_direction)){
                    const int direction = orientation(points[vertex], first_point, second_point);
                    if(direction != 0) return direction > 0;
                }
                return direction_less(first_direction, second_direction);
            });
        for(std::size_t index = begin; index < end; ++index){
            // An incoming half-edge continues at the preceding outgoing ray.
            around_face[outgoing[index] ^ 1] = outgoing[index == begin ? end - 1 : index - 1];
        }
    }

    std::vector<unsigned char> visited(around_face.size());
    std::vector<int> face;
    for(std::size_t start = 0; start < around_face.size(); ++start){
        if(visited[start]) continue;
        face.clear();
        std::size_t half_edge = start;
        do{
            visited[half_edge] = 1;
            face.push_back(target(half_edge ^ 1));
            half_edge = around_face[half_edge];
        }while(!visited[half_edge]);
        if(half_edge != start || face.size() < 3) continue;
        if(face.size() == 3){
            if(orientation(points[face[0]], points[face[1]], points[face[2]]) > 0) emit(face);
            continue;
        }

        long double twice_area = 0.0L;
        long double magnitude = 0.0L;
        for(std::size_t index = 0; index < face.size(); ++index){
            const Point& current = points[face[index]];
            const Point& next = points[face[(index + 1) % face.size()]];
            const long double term = cross(current, next);
            twice_area += term;
            magnitude += std::abs(term);
        }
        if(robust_sign(twice_area, magnitude) > 0) emit(face);
    }
}

inline void canonicalize_triangle(std::array<std::size_t, 3>& triangle){
    const auto minimum = std::min_element(triangle.begin(), triangle.end());
    std::rotate(triangle.begin(), minimum, triangle.end());
}

}  // namespace delaunay_triangulation_detail

inline DelaunayTriangulationResult delaunay_triangulation(
    const std::vector<Point>& points
){
    long double coordinate_bound = 0.0L;
    for(const Point& point: points){
        if(!std::isfinite(point.x) || !std::isfinite(point.y)){
            throw std::invalid_argument("Delaunay sites must be finite");
        }
        coordinate_bound = std::max({
            coordinate_bound,
            std::abs(point.x),
            std::abs(point.y),
        });
    }
    const long double safe_bound = std::pow(
        std::numeric_limits<long double>::max() / 256.0L,
        0.25L
    );
    if(coordinate_bound > safe_bound){
        throw std::overflow_error("Delaunay coordinates are too large");
    }

    DelaunayTriangulationResult result;
    result.representative.resize(points.size());

    std::vector<std::size_t> order(points.size());
    for(std::size_t index = 0; index < points.size(); ++index) order[index] = index;
    std::sort(order.begin(), order.end(), [&](std::size_t first, std::size_t second){
        if(points[first].x != points[second].x) return points[first].x < points[second].x;
        if(points[first].y != points[second].y) return points[first].y < points[second].y;
        return first < second;
    });

    std::vector<Point> unique_points;
    std::set<std::pair<long double, std::size_t>> active_sites;
    std::size_t active_left = 0;
    for(std::size_t index: order){
        while(active_left < unique_points.size()
            && geometry_sign(points[index].x - unique_points[active_left].x) > 0){
            active_sites.erase({unique_points[active_left].y, active_left});
            ++active_left;
        }

        std::size_t site_index = std::numeric_limits<std::size_t>::max();
        auto candidate = active_sites.lower_bound({
            points[index].y - GEOMETRY_EPS, 0
        });
        while(candidate != active_sites.end()
            && geometry_sign(candidate->first - points[index].y) <= 0){
            const std::size_t current_site = candidate->second;
            if(delaunay_triangulation_detail::point_equal(
                unique_points[current_site], points[index]
            )){
                site_index = std::min(site_index, current_site);
            }
            ++candidate;
        }

        if(site_index == std::numeric_limits<std::size_t>::max()){
            site_index = unique_points.size();
            unique_points.push_back(points[index]);
            result.sites.push_back(index);
            active_sites.emplace(points[index].y, site_index);
        }
        result.representative[index] = result.sites[site_index];
    }

    if(unique_points.size() < 2) return result;
    const auto unique_edges = delaunay_triangulation_detail::Builder(unique_points).edges();
    result.edges.reserve(unique_edges.size());
    const auto append_edge = [&](int first, int second){
        auto first_index = result.sites[first];
        auto second_index = result.sites[second];
        if(first_index > second_index) std::swap(first_index, second_index);
        result.edges.push_back({first_index, second_index});
    };
    for(const auto& [first, second]: unique_edges) append_edge(first, second);
    delaunay_triangulation_detail::for_each_bounded_face(unique_points, unique_edges,
        [&](const std::vector<int>& face){
            for(std::size_t index = 1; index + 1 < face.size(); ++index){
                std::array<std::size_t, 3> triangle = {
                    result.sites[face[0]],
                    result.sites[face[index]],
                    result.sites[face[index + 1]],
                };
                delaunay_triangulation_detail::canonicalize_triangle(triangle);
                result.triangles.push_back(triangle);
                if(index + 2 < face.size()) append_edge(face[0], face[index + 1]);
            }
        });
    std::sort(result.triangles.begin(), result.triangles.end());
    result.triangles.erase(
        std::unique(result.triangles.begin(), result.triangles.end()),
        result.triangles.end()
    );

    std::sort(result.edges.begin(), result.edges.end());
    result.edges.erase(std::unique(result.edges.begin(), result.edges.end()), result.edges.end());
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_GEOMETRY_2D_RESULT_POINT_SET_DELAUNAY_TRIANGULATION_POINTS_HPP_INCLUDED
