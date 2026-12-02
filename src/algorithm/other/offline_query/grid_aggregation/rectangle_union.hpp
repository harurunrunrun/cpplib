#ifndef CPPLIB_SRC_ALGORITHM_OTHER_OFFLINE_QUERY_GRID_AGGREGATION_RECTANGLE_UNION_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_OFFLINE_QUERY_GRID_AGGREGATION_RECTANGLE_UNION_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

template<class T>
struct RectangleUnionRectangle{
    T x1;
    T y1;
    T x2;
    T y2;
};

namespace rectangle_union_internal{

template<class T>
using Measure = typename decltype([]{
    if constexpr(std::is_integral_v<T> && !std::is_same_v<T, bool>){
        using Unsigned = std::make_unsigned_t<T>;
        return std::type_identity<std::conditional_t<(sizeof(T) < sizeof(unsigned)), unsigned, Unsigned>>{};
    }else{
        return std::type_identity<T>{};
    }
}())::type;

template<class T>
struct Event{
    T x;
    int y1;
    int y2;
    int delta;
};

template<class T>
class SegmentTree{
    using Length = Measure<T>;
    const std::vector<T>& ys;
    std::size_t leaf_count;
    std::vector<int> count;
    std::vector<Length> length;

    void pull(std::size_t node, std::size_t width){
        if(count[node] > 0){
            const auto left = node * width - leaf_count;
            length[node] = static_cast<Length>(ys[left + width]) - static_cast<Length>(ys[left]);
        }else if(width == 1){
            length[node] = Length(0);
        }else{
            length[node] = length[node * 2] + length[node * 2 + 1];
        }
    }

public:
    explicit SegmentTree(const std::vector<T>& ys_)
        : ys(ys_), leaf_count(std::bit_ceil(ys.size() - 1)),
          count(leaf_count * 2), length(leaf_count * 2, Length(0)){}

    void add(std::size_t left, std::size_t right, int delta){
        const auto begin = leaf_count + left, end = leaf_count + right;
        if(end - begin == 1){
            count[begin] += delta;
            for(std::size_t node = begin, width = 1; node > 0; node /= 2, width *= 2){
                pull(node, width);
            }
            return;
        }
        left = begin;
        right = end;
        for(std::size_t width = 1; left < right; width *= 2){
            if(left & 1U){
                count[left] += delta;
                pull(left++, width);
            }
            if(right & 1U){
                count[--right] += delta;
                pull(right, width);
            }
            left /= 2;
            right /= 2;
        }
        // Fully covered subtrees above were updated directly. Rebuild only partial ancestors.
        for(std::size_t width = 2; width <= leaf_count; width *= 2){
            const bool partial_left = (begin & (width - 1)) != 0;
            const auto first = begin / width, last = (end - 1) / width;
            if(partial_left) pull(first, width);
            if((end & (width - 1)) != 0 && (!partial_left || first != last)) pull(last, width);
        }
    }

    Length all() const{ return length[1]; }
};

} // namespace rectangle_union_internal

template<class T>
T rectangle_union_area(std::vector<RectangleUnionRectangle<T>> rectangles){
    using Length = rectangle_union_internal::Measure<T>;
    const RectangleUnionRectangle<T>* first = nullptr;
    std::size_t rectangle_count = 0;
    bool common_x = true, common_y = true;
    for(auto& rect: rectangles){
        if(rect.x1 > rect.x2) std::swap(rect.x1, rect.x2);
        if(rect.y1 > rect.y2) std::swap(rect.y1, rect.y2);
        if(rect.x1 == rect.x2 || rect.y1 == rect.y2) continue;
        ++rectangle_count;
        if(first == nullptr){
            first = &rect;
        }else{
            common_x = common_x && rect.x1 == first->x1 && rect.x2 == first->x2;
            common_y = common_y && rect.y1 == first->y1 && rect.y2 == first->y2;
        }
    }
    if(first == nullptr) return T(0);
    if(common_x || common_y){
        std::vector<std::pair<T, T>> intervals;
        intervals.reserve(rectangle_count);
        for(const auto& rect: rectangles){
            if(rect.x1 == rect.x2 || rect.y1 == rect.y2) continue;
            if(common_y) intervals.emplace_back(rect.x1, rect.x2);
            else intervals.emplace_back(rect.y1, rect.y2);
        }
        std::sort(intervals.begin(), intervals.end(), [](const auto& a, const auto& b){ return a.first < b.first; });
        T end = intervals.front().first;
        Length covered(0);
        for(const auto& [left, right]: intervals){
            if(end < left) end = left;
            if(end < right){
                covered += static_cast<Length>(right) - static_cast<Length>(end);
                end = right;
            }
        }
        const Length thickness = common_y
            ? static_cast<Length>(first->y2) - static_cast<Length>(first->y1)
            : static_cast<Length>(first->x2) - static_cast<Length>(first->x1);
        return static_cast<T>(covered * thickness);
    }

    std::vector<T> ys;
    std::vector<rectangle_union_internal::Event<T>> events;
    {
        std::vector<std::pair<T, std::size_t>> endpoints;
        endpoints.reserve(rectangle_count * 2);
        for(std::size_t i = 0; i < rectangles.size(); ++i){
            const auto& rect = rectangles[i];
            if(rect.x1 == rect.x2 || rect.y1 == rect.y2) continue;
            endpoints.emplace_back(rect.y1, 2 * i);
            endpoints.emplace_back(rect.y2, 2 * i + 1);
        }
        std::sort(endpoints.begin(), endpoints.end(), [](const auto& lhs, const auto& rhs){
            return lhs.first < rhs.first;
        });
        std::vector<int> ranks(2 * rectangles.size());
        ys.reserve(endpoints.size());
        for(const auto& [coordinate, index]: endpoints){
            if(ys.empty() || !(ys.back() == coordinate)){
                if(ys.size() >= static_cast<std::size_t>(std::numeric_limits<int>::max())
                    || ys.size() == std::numeric_limits<std::size_t>::max() / 4){
                    throw std::length_error("too many rectangle union coordinates");
                }
                ys.push_back(coordinate);
            }
            ranks[index] = static_cast<int>(ys.size() - 1);
        }
        events.reserve(endpoints.size());
        for(std::size_t i = 0; i < rectangles.size(); ++i){
            const auto y1 = ranks[2 * i], y2 = ranks[2 * i + 1];
            if(y1 == y2) continue;
            events.push_back({rectangles[i].x1, y1, y2, 1});
            events.push_back({rectangles[i].x2, y1, y2, -1});
        }
    }
    std::sort(events.begin(), events.end(), [](const auto& lhs, const auto& rhs){
        return lhs.x < rhs.x;
    });
    rectangle_union_internal::SegmentTree<T> seg(ys);
    Length answer(0);
    T previous_x = events[0].x;
    for(std::size_t i = 0; i < events.size();){
        T x = events[i].x;
        answer += seg.all() * (static_cast<Length>(x) - static_cast<Length>(previous_x));
        while(i < events.size() && events[i].x == x){
            seg.add(events[i].y1, events[i].y2, events[i].delta);
            i++;
        }
        previous_x = x;
    }
    return static_cast<T>(answer);
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_OFFLINE_QUERY_GRID_AGGREGATION_RECTANGLE_UNION_HPP_INCLUDED
