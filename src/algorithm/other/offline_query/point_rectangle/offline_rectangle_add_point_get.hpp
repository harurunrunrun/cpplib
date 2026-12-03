#ifndef CPPLIB_SRC_ALGORITHM_OTHER_OFFLINE_QUERY_POINT_RECTANGLE_OFFLINE_RECTANGLE_ADD_POINT_GET_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_OFFLINE_QUERY_POINT_RECTANGLE_OFFLINE_RECTANGLE_ADD_POINT_GET_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <type_traits>
#include <utility>
#include <vector>

#include "dynamic_rectangle_add_point_get.hpp"

template<class T, class Coordinate = long long>
class OfflineRectangleAddPointGet{
    struct Rectangle{
        Coordinate x1;
        Coordinate y1;
        Coordinate x2;
        Coordinate y2;
        T value;
    };
    struct Operation{
        bool is_query;
        Rectangle rectangle;
        Coordinate x;
        Coordinate y;
    };

    std::vector<Rectangle> initial_rectangles_;
    std::vector<Operation> operations_;
    std::size_t query_count_ = 0;

public:
    void add_initial_rectangle(
        Coordinate x1,
        Coordinate y1,
        Coordinate x2,
        Coordinate y2,
        const T& value
    ){
        initial_rectangles_.push_back({x1, y1, x2, y2, value});
    }

    void add_rectangle(
        Coordinate x1,
        Coordinate y1,
        Coordinate x2,
        Coordinate y2,
        const T& value
    ){
        operations_.push_back({
            false,
            {x1, y1, x2, y2, value},
            Coordinate{},
            Coordinate{}
        });
    }

    std::size_t get_point(Coordinate x, Coordinate y){
        operations_.push_back({true, {}, x, y});
        return query_count_++;
    }

    std::size_t query_count() const noexcept{ return query_count_; }

private:
    std::vector<T> solve_with_index() const{
        DynamicRectangleAddPointGet<T, Coordinate> structure;
        for(const Rectangle& rectangle: initial_rectangles_){
            structure.reserve_rectangle(
                rectangle.x1,
                rectangle.y1,
                rectangle.x2,
                rectangle.y2
            );
        }
        for(const Operation& operation: operations_){
            if(!operation.is_query){
                const Rectangle& rectangle = operation.rectangle;
                structure.reserve_rectangle(
                    rectangle.x1,
                    rectangle.y1,
                    rectangle.x2,
                    rectangle.y2
                );
            }
        }
        structure.build();

        for(const Rectangle& rectangle: initial_rectangles_){
            structure.add(
                rectangle.x1,
                rectangle.y1,
                rectangle.x2,
                rectangle.y2,
                rectangle.value
            );
        }
        std::vector<T> answer;
        answer.reserve(query_count_);
        for(const Operation& operation: operations_){
            if(operation.is_query){
                answer.push_back(structure.get(operation.x, operation.y));
            }else{
                const Rectangle& rectangle = operation.rectangle;
                structure.add(
                    rectangle.x1,
                    rectangle.y1,
                    rectangle.x2,
                    rectangle.y2,
                    rectangle.value
                );
            }
        }
        return answer;
    }

    std::vector<T> solve_with_sweep() const{
        using Sum = std::make_unsigned_t<T>;
        std::vector<Coordinate> y_coordinates;
        y_coordinates.reserve(query_count_);
        for(const auto& operation: operations_){
            if(operation.is_query) y_coordinates.push_back(operation.y);
        }
        std::sort(y_coordinates.begin(), y_coordinates.end());
        y_coordinates.erase(std::unique(y_coordinates.begin(), y_coordinates.end()), y_coordinates.end());
        const auto rank = [&](const Coordinate& value){
            return static_cast<std::size_t>(
                std::lower_bound(y_coordinates.begin(), y_coordinates.end(), value) - y_coordinates.begin()
            );
        };
        struct Event{
            Coordinate x;
            Sum delta;
            std::size_t low, high;
            std::size_t answer;

            bool is_query() const{ return low == high; }
        };
        std::vector<Event> events;
        events.reserve(2 * (initial_rectangles_.size() + operations_.size() - query_count_) + query_count_);
        const auto add_rectangle = [&](const Rectangle& rectangle){
            const auto [left, right] = std::minmax(rectangle.x1, rectangle.x2);
            const auto [bottom, top] = std::minmax(rectangle.y1, rectangle.y2);
            const std::size_t low = rank(bottom), high = rank(top);
            if(!(left < right) || low == high) return;
            const auto delta = static_cast<Sum>(rectangle.value);
            events.push_back({left, delta, low, high, 0});
            events.push_back({right, static_cast<Sum>(-delta), low, high, 0});
        };
        for(const auto& rectangle: initial_rectangles_) add_rectangle(rectangle);
        const std::size_t initial_count = events.size();
        std::size_t answer_index = 0;
        for(const auto& operation: operations_){
            if(operation.is_query){
                const auto y = rank(operation.y);
                events.push_back({operation.x, 0, y, y, answer_index++});
            }else{
                add_rectangle(operation.rectangle);
            }
        }

        const auto count = events.size();
        if(count == query_count_) return std::vector<T>(query_count_);
        std::vector<Sum> answer(query_count_);
        std::vector<std::size_t> order(count), scratch(count), updates(count + 1);
        std::iota(order.begin(), order.end(), std::size_t(0));
        std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b){
            const auto& left = events[a];
            const auto& right = events[b];
            if(left.x != right.x) return left.x < right.x;
            return !left.is_query() && right.is_query();
        });
        for(std::size_t i = 0; i < count; ++i){
            updates[i + 1] = updates[i] + !events[i].is_query();
        }
        std::vector<Sum> bit(y_coordinates.size() + 1);
        const auto visit_range = [&](const Event& event, auto&& visit){
            std::size_t low = event.low + 1, high = event.high + 1;
            while(low != high && std::min(low, high) < bit.size()){
                if(low < high){
                    visit(low, event.delta);
                    low += low & -low;
                }else{
                    visit(high, static_cast<Sum>(-event.delta));
                    high += high & -high;
                }
            }
        };
        const auto sweep = [&](auto&& self, std::vector<std::size_t>& source,
            std::vector<std::size_t>& destination, std::size_t first,
            std::size_t middle, std::size_t last) -> void{
            const auto total_updates = updates[last] - updates[first];
            if(total_updates == 0 || total_updates == last - first) return;
            if(last - first <= 16){
                for(std::size_t i = first; i < last; ++i){
                    const auto id = source[i];
                    const auto& update = events[id];
                    if(update.is_query()) continue;
                    for(std::size_t j = i + 1; j < last; ++j){
                        const auto query_id = source[j];
                        const auto& query = events[query_id];
                        if(id < query_id && query.is_query() && update.low <= query.low && query.low < update.high){
                            answer[query.answer] += update.delta;
                        }
                    }
                }
                return;
            }
            // The left range contains updates earlier than every query in the right range.
            const bool has_updates = updates[middle] != updates[first];
            std::size_t pending = (last - middle) - (updates[last] - updates[middle]);
            std::size_t left = first, right = middle, applied_end = first;
            for(std::size_t i = first; i < last; ++i){
                const auto id = source[i];
                const auto& event = events[id];
                if(id < middle){
                    destination[left++] = id;
                    if(event.is_query() || pending == 0) continue;
                    visit_range(event, [&](std::size_t y, Sum value){ bit[y] += value; });
                    applied_end = i + 1;
                }else{
                    destination[right++] = id;
                    if(!event.is_query() || !has_updates) continue;
                    --pending;
                    if(applied_end == first) continue;
                    Sum value{};
                    for(std::size_t y = event.low + 1; y > 0; y -= y & -y) value += bit[y];
                    answer[event.answer] += value;
                }
            }
            for(std::size_t i = first; i < applied_end; ++i){
                const auto id = source[i];
                if(id >= middle || events[id].is_query()) continue;
                visit_range(events[id], [&](std::size_t y, Sum){ bit[y] = 0; });
            }
            self(self, destination, source, first, first + (middle - first) / 2, middle);
            self(self, destination, source, middle, middle + (last - middle) / 2, last);
        };
        const std::size_t middle = initial_count == 0 ? count / 2 : initial_count;
        sweep(sweep, order, scratch, 0, middle, count);
        if constexpr(std::is_same_v<T, Sum>) return answer;
        else return std::vector<T>(answer.begin(), answer.end());
    }

public:
    std::vector<T> solve() const{
        if(query_count_ == 0) return {};
        if constexpr(std::is_integral_v<T> && !std::is_same_v<T, bool>
            && std::is_integral_v<Coordinate> && !std::is_same_v<Coordinate, bool>){
            if(initial_rectangles_.size() + operations_.size() >= 256) return solve_with_sweep();
        }
        return solve_with_index();
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_OFFLINE_QUERY_POINT_RECTANGLE_OFFLINE_RECTANGLE_ADD_POINT_GET_HPP_INCLUDED
