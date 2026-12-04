#ifndef CPPLIB_SRC_ALGORITHM_OTHER_OFFLINE_QUERY_POINT_RECTANGLE_OFFLINE_POINT_ADD_RECTANGLE_SUM_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_OFFLINE_QUERY_POINT_RECTANGLE_OFFLINE_POINT_ADD_RECTANGLE_SUM_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <stdexcept>
#include <type_traits>
#include <vector>

#include "dynamic_point_add_rectangle_sum.hpp"

template<class T, class Coordinate = long long>
class OfflinePointAddRectangleSum{
    // The ordinate sums can include values outside the requested rectangle.
    using Sum = typename decltype([]{
        if constexpr(std::is_integral_v<T> && std::is_signed_v<T>){
            return std::type_identity<std::make_unsigned_t<T>>{};
        }else{
            return std::type_identity<T>{};
        }
    }())::type;

    struct Point{
        Coordinate x;
        Coordinate y;
        T value;
    };
    struct Operation{
        bool is_query;
        Point point;
        Coordinate x1;
        Coordinate y1;
        Coordinate x2;
        Coordinate y2;
    };

    std::vector<Point> initial_points_;
    std::vector<Operation> operations_;
    std::size_t query_count_ = 0;

    std::vector<T> solve_with_index() const{
        DynamicPointAddRectangleSum<Sum, Coordinate> structure;
        for(const Point& point: initial_points_) structure.reserve_point(point.x, point.y);
        for(const Operation& operation: operations_){
            if(!operation.is_query) structure.reserve_point(operation.point.x, operation.point.y);
        }
        structure.build();
        for(const Point& point: initial_points_) structure.add(point.x, point.y, point.value);

        std::vector<T> answer;
        answer.reserve(query_count_);
        for(const Operation& operation: operations_){
            if(operation.is_query){
                answer.push_back(static_cast<T>(
                    structure.sum(operation.x1, operation.y1, operation.x2, operation.y2)
                ));
            }else{
                structure.add(operation.point.x, operation.point.y, operation.point.value);
            }
        }
        return answer;
    }

public:
    void add_initial_point(Coordinate x, Coordinate y, const T& value){
        initial_points_.push_back({x, y, value});
    }

    void add_point(Coordinate x, Coordinate y, const T& value){
        operations_.push_back({
            false,
            {x, y, value},
            Coordinate{},
            Coordinate{},
            Coordinate{},
            Coordinate{}
        });
    }

    std::size_t rectangle_sum(
        Coordinate x1,
        Coordinate y1,
        Coordinate x2,
        Coordinate y2
    ){
        if(x2 < x1 || y2 < y1)[[unlikely]]{
            throw std::invalid_argument(
                "OfflinePointAddRectangleSum query range is reversed"
            );
        }
        operations_.push_back({true, {}, x1, y1, x2, y2});
        return query_count_++;
    }

    std::size_t query_count() const noexcept{ return query_count_; }

    std::vector<T> solve() const{
        const std::size_t point_count = initial_points_.size() + operations_.size() - query_count_;
        if(query_count_ == 0 || point_count == 0) return std::vector<T>(query_count_);
        if(point_count <= 128 || point_count < query_count_ / 128) return solve_with_index();
        if constexpr(std::is_floating_point_v<T>) return solve_with_index();

        std::vector<Coordinate> y_coordinates;
        y_coordinates.reserve(point_count);
        constexpr std::size_t small_x_limit = 16;
        std::vector<Coordinate> small_x;
        small_x.reserve(small_x_limit + 1);
        const auto collect = [&](const Point& point){
            y_coordinates.push_back(point.y);
            if(small_x.size() <= small_x_limit){
                const auto position = std::lower_bound(small_x.begin(), small_x.end(), point.x);
                if(position == small_x.end() || point.x < *position) small_x.insert(position, point.x);
            }
        };
        for(const Point& point: initial_points_){
            collect(point);
        }
        for(const Operation& operation: operations_){
            if(!operation.is_query) collect(operation.point);
        }
        if(small_x.size() <= small_x_limit) return solve_with_index();
        if constexpr(std::is_integral_v<Coordinate> && !std::is_same_v<Coordinate, bool>){
            const auto [low, high] = std::minmax_element(y_coordinates.begin(), y_coordinates.end());
            using Unsigned = std::make_unsigned_t<Coordinate>;
            const auto span = static_cast<Unsigned>(static_cast<Unsigned>(*high) - static_cast<Unsigned>(*low));
            if(span < 64) return solve_with_index();
        }
        std::sort(y_coordinates.begin(), y_coordinates.end());
        y_coordinates.erase(std::unique(y_coordinates.begin(), y_coordinates.end()), y_coordinates.end());
        if(y_coordinates.size() <= 64) return solve_with_index();

        constexpr bool bucket_coordinates = std::is_integral_v<Coordinate>
            && sizeof(Coordinate) <= sizeof(std::uint64_t);
        std::vector<std::size_t> bucket_offsets;
        std::uint64_t y_origin = 0;
        int y_shift = 0;
        const auto bucket = [&](const Coordinate& y){
            if constexpr(bucket_coordinates){
                return static_cast<std::size_t>((static_cast<std::uint64_t>(y) - y_origin) >> y_shift);
            }else{
                return std::size_t(0);
            }
        };
        if constexpr(bucket_coordinates){
            if(y_coordinates.size() >= 16384){
                y_origin = static_cast<std::uint64_t>(y_coordinates.front());
                const auto y_span = static_cast<std::uint64_t>(y_coordinates.back()) - y_origin;
                y_shift = std::max(0, static_cast<int>(std::bit_width(y_span)) - 11);
                bucket_offsets.resize(bucket(y_coordinates.back()) + 2);
                for(auto y: y_coordinates) ++bucket_offsets[bucket(y) + 1];
                if(*std::max_element(bucket_offsets.begin(), bucket_offsets.end()) > y_coordinates.size() / 2){
                    bucket_offsets.clear();
                }else{
                    std::partial_sum(bucket_offsets.begin(), bucket_offsets.end(), bucket_offsets.begin());
                }
            }
        }
        const auto rank = [&](const Coordinate& y){
            auto first = y_coordinates.begin(), last = y_coordinates.end();
            if(!bucket_offsets.empty()){
                if(y < y_coordinates.front()) return std::size_t(0);
                if(y_coordinates.back() < y) return y_coordinates.size();
                const auto group = bucket(y);
                first += bucket_offsets[group];
                last = y_coordinates.begin() + bucket_offsets[group + 1];
            }
            return static_cast<std::size_t>(std::lower_bound(first, last, y) - y_coordinates.begin());
        };

        struct Event{
            Coordinate x;
            const T* value;
            std::size_t low;
            std::size_t high;
            std::size_t query;
            bool subtract;
        };
        std::vector<Event> events;
        events.reserve(point_count + 2 * query_count_);
        const auto add_event = [&](const Point& point){
            events.push_back({point.x, &point.value, rank(point.y), 0, 0, false});
        };
        for(const Point& point: initial_points_) add_event(point);

        std::size_t query = 0;
        for(const Operation& operation: operations_){
            if(!operation.is_query){
                add_event(operation.point);
                continue;
            }
            const std::size_t low = rank(operation.y1), high = rank(operation.y2);
            if(low < high && operation.x1 < operation.x2){
                events.push_back({operation.x2, nullptr, low, high, query, false});
                events.push_back({operation.x1, nullptr, low, high, query, true});
            }
            ++query;
        }

        const std::size_t count = events.size();
        if(count == point_count) return std::vector<T>(query_count_);
        std::vector<Sum> answer(query_count_);
        std::vector<std::size_t> order(count), scratch(count), updates(count + 1);
        std::iota(order.begin(), order.end(), std::size_t(0));
        std::sort(order.begin(), order.end(), [&](std::size_t left, std::size_t right){
            const Event& a = events[left];
            const Event& b = events[right];
            if(a.x < b.x) return true;
            if(b.x < a.x) return false;
            return a.value == nullptr && b.value != nullptr;
        });
        for(std::size_t id = 0; id < count; ++id){
            updates[id + 1] = updates[id] + (events[id].value != nullptr);
        }

        std::vector<Sum> bit(y_coordinates.size() + 1);
        const auto accumulate = [&](const Event& event, const Sum& value){
            if(event.subtract) answer[event.query] = answer[event.query] - value;
            else answer[event.query] += value;
        };
        const auto sweep = [&](auto&& self, std::vector<std::size_t>& source,
            std::vector<std::size_t>& destination, std::size_t first,
            std::size_t middle, std::size_t last) -> void{
            const std::size_t points = updates[last] - updates[first];
            if(points == 0 || points == last - first) return;
            if(last - first <= 16){
                for(std::size_t i = first; i < last; ++i){
                    const auto id = source[i];
                    const Event& point = events[id];
                    if(!point.value) continue;
                    for(std::size_t j = i + 1; j < last; ++j){
                        const auto query_id = source[j];
                        const Event& event = events[query_id];
                        if(id < query_id && !event.value && event.low <= point.low && point.low < event.high){
                            accumulate(event, *point.value);
                        }
                    }
                }
                return;
            }

            // Each split assigns the earlier-point/later-query pairs to one x-ordered sweep.
            const bool have_points = updates[middle] != updates[first];
            std::size_t pending = (last - middle) - (updates[last] - updates[middle]);
            std::size_t left = first, right = middle, applied_end = first;
            for(std::size_t i = first; i < last; ++i){
                const std::size_t id = source[i];
                const Event& event = events[id];
                if(id < middle){
                    destination[left++] = id;
                    if(pending == 0 || !event.value) continue;
                    for(std::size_t y = event.low + 1; y < bit.size(); y += y & -y){
                        bit[y] += *event.value;
                    }
                    applied_end = i + 1;
                }else{
                    destination[right++] = id;
                    if(!have_points || event.value) continue;
                    --pending;
                    if(applied_end == first) continue;
                    Sum value{};
                    std::size_t low = event.low, high = event.high;
                    while(low != high){
                        if(low < high){
                            value += bit[high];
                            high -= high & -high;
                        }else{
                            value = value - bit[low];
                            low -= low & -low;
                        }
                    }
                    accumulate(event, value);
                }
            }
            for(std::size_t i = first; i < applied_end; ++i){
                const std::size_t id = source[i];
                if(id >= middle || !events[id].value) continue;
                for(std::size_t y = events[id].low + 1; y < bit.size(); y += y & -y) bit[y] = Sum{};
            }
            self(self, destination, source, first, first + (middle - first) / 2, middle);
            self(self, destination, source, middle, middle + (last - middle) / 2, last);
        };
        const std::size_t first_split = initial_points_.empty() ? count / 2 : initial_points_.size();
        sweep(sweep, order, scratch, 0, first_split, count);
        if constexpr(std::is_same_v<Sum, T>) return answer;
        else return std::vector<T>(answer.begin(), answer.end());
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_OFFLINE_QUERY_POINT_RECTANGLE_OFFLINE_POINT_ADD_RECTANGLE_SUM_HPP_INCLUDED
