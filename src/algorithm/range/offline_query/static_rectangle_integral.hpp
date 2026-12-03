#ifndef CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_STATIC_RECTANGLE_INTEGRAL_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_STATIC_RECTANGLE_INTEGRAL_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

template<class T>
struct WeightedRectangle{
    std::int64_t left, lower, right, upper;
    T weight;
};

struct RectangleIntegralQuery{
    std::int64_t left, lower, right, upper;
};

// Integrate the sum of constant rectangle densities over query rectangles.
template<class T>
std::vector<T> static_rectangle_integral(
    const std::vector<WeightedRectangle<T>>& rectangles,
    const std::vector<RectangleIntegralQuery>& queries){
    struct Event{
        std::int64_t coordinate;
        std::size_t id;
        bool query, end;
    };
    struct Ranks{ std::size_t lower, upper; };
    std::vector<Event> events;
    events.reserve(2 * (rectangles.size() + queries.size()));
    for(std::size_t id = 0; id < rectangles.size(); ++id){
        const auto& r = rectangles[id];
        if(r.left > r.right || r.lower > r.upper) throw std::invalid_argument("rectangle integral bounds");
        if(r.left == r.right || r.lower == r.upper) continue;
        events.push_back({r.lower, id, false, false});
        events.push_back({r.upper, id, false, true});
    }
    const std::size_t rectangle_event_count = events.size();
    for(std::size_t id = 0; id < queries.size(); ++id){
        const auto& r = queries[id];
        if(r.left > r.right || r.lower > r.upper) throw std::invalid_argument("rectangle integral query bounds");
        if(r.left == r.right || r.lower == r.upper) continue;
        events.push_back({r.lower, id, true, false});
        events.push_back({r.upper, id, true, true});
    }
    std::vector<T> answer(queries.size());
    if(rectangle_event_count == 0 || rectangle_event_count == events.size()) return answer;

    const auto by_coordinate = [](const Event& a, const Event& b){
        return a.coordinate < b.coordinate;
    };
    std::vector<Ranks> rectangle_ranks(rectangles.size()), query_ranks(queries.size());
    const auto set_rank_and_x = [&](Event& event, std::size_t rank){
        if(event.query){
            const auto& rectangle = queries[event.id];
            auto& ranks = query_ranks[event.id];
            (event.end ? ranks.upper : ranks.lower) = rank;
            event.coordinate = event.end ? rectangle.right : rectangle.left;
        }else{
            const auto& rectangle = rectangles[event.id];
            auto& ranks = rectangle_ranks[event.id];
            (event.end ? ranks.upper : ranks.lower) = rank;
            event.coordinate = event.end ? rectangle.right : rectangle.left;
        }
    };
    std::size_t y_count = 0;
    const auto [min_y, max_y] = std::minmax_element(
        events.begin(), events.begin() + static_cast<std::ptrdiff_t>(rectangle_event_count), by_coordinate
    );
    const auto lower_y = min_y->coordinate, upper_y = max_y->coordinate;
    const auto y_offset = static_cast<std::uint64_t>(lower_y);
    const std::uint64_t y_span = static_cast<std::uint64_t>(upper_y) - y_offset;
    constexpr std::uint64_t direct_coordinate_limit = 4096;
    if(y_span < direct_coordinate_limit && y_span < rectangle_event_count){
        std::vector<std::size_t> ranks(y_span + 1);
        for(const auto& event: events){
            if(!event.query) ranks[static_cast<std::uint64_t>(event.coordinate) - y_offset] = 1;
        }
        for(auto& rank: ranks){
            const auto present = rank;
            rank = y_count;
            y_count += present;
        }
        for(auto& event: events){
            const auto y = event.coordinate;
            const auto rank = y < lower_y ? 0 :
                (y > upper_y ? y_count : ranks[static_cast<std::uint64_t>(y) - y_offset]);
            set_rank_and_x(event, rank);
        }
    }else{
        std::sort(events.begin(), events.end(), by_coordinate);
        // A query uses a strict prefix, so equal y coordinates share the same rank.
        for(std::size_t first = 0; first < events.size();){
            std::size_t last = first + 1;
            while(last < events.size() && events[last].coordinate == events[first].coordinate) ++last;
            bool has_rectangle = false;
            for(; first < last; ++first){
                auto& event = events[first];
                has_rectangle |= !event.query;
                set_rank_and_x(event, y_count);
            }
            y_count += has_rectangle;
        }
    }

    const auto [min_x, max_x] = std::minmax_element(events.begin(), events.end(), by_coordinate);
    const auto x_offset = static_cast<std::uint64_t>(min_x->coordinate);
    const std::uint64_t x_span = static_cast<std::uint64_t>(max_x->coordinate) - x_offset;
    if(x_span < direct_coordinate_limit && x_span < events.size()){
        const auto bucket = [x_offset](const Event& event){
            return static_cast<std::size_t>(static_cast<std::uint64_t>(event.coordinate) - x_offset);
        };
        std::vector<std::size_t> ends(x_span + 1), next(ends.size());
        for(const auto& event: events) ++ends[bucket(event)];
        for(std::size_t i = 1; i < ends.size(); ++i){
            next[i] = ends[i - 1];
            ends[i] += next[i];
        }
        // Each cursor advances as events reach the bucket for their x coordinate.
        for(std::size_t i = 0; i < ends.size(); ++i){
            while(next[i] < ends[i]){
                auto& event = events[next[i]];
                const auto destination = bucket(event);
                if(destination == i) ++next[i];
                else std::swap(event, events[next[destination]++]);
            }
        }
    }else{
        std::sort(events.begin(), events.end(), by_coordinate);
    }

    std::vector<std::array<T, 4>> bit(y_count + 1);
    const auto add = [&](std::size_t p, const T& y, const T& weight, const T& weighted_x){
        const std::array<T, 4> coefficients{weight, weighted_x, weight * y, weighted_x * y};
        for(++p; p < bit.size(); p += p & -p){
            for(std::size_t j = 0; j < 4; ++j) bit[p][j] += coefficients[j];
        }
    };
    const auto prefix = [&](std::size_t p, const T& x, const T& y){
        std::array<T, 4> coefficients{};
        for(; p > 0; p -= p & -p){
            for(std::size_t j = 0; j < 4; ++j) coefficients[j] += bit[p][j];
        }
        return coefficients[0] * x * y - coefficients[1] * y - coefficients[2] * x + coefficients[3];
    };
    for(const auto& e: events){
        const T x(e.coordinate);
        if(e.query){
            const auto& r = queries[e.id];
            const auto [lower, upper] = query_ranks[e.id];
            const T from_lower = prefix(lower, x, T(r.lower));
            const T from_upper = prefix(upper, x, T(r.upper));
            answer[e.id] += e.end ? -from_lower : from_lower;
            answer[e.id] += e.end ? from_upper : -from_upper;
        }else{
            const auto& r = rectangles[e.id];
            const auto [lower, upper] = rectangle_ranks[e.id];
            const T weight = e.end ? -r.weight : r.weight;
            const T weighted_x = weight * x;
            add(lower, T(r.lower), weight, weighted_x);
            add(upper, T(r.upper), -weight, -weighted_x);
        }
    }
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_STATIC_RECTANGLE_INTEGRAL_HPP_INCLUDED
