#ifndef CPPLIB_SRC_ALGORITHM_OTHER_OFFLINE_QUERY_GRID_AGGREGATION_RECTANGLE_UNION_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_OFFLINE_QUERY_GRID_AGGREGATION_RECTANGLE_UNION_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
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

template<class T, bool = std::is_integral_v<T> && !std::is_same_v<T, bool>>
struct MeasureType{
    using type = T;
};

template<class T>
struct MeasureType<T, true>{
    using type = std::conditional_t<(sizeof(T) < sizeof(unsigned)), unsigned, std::make_unsigned_t<T>>;
};

template<class T>
using Measure = typename MeasureType<T>::type;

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

    bool replace_length(std::size_t node, const Length& value){
        if(length[node] == value) return false;
        length[node] = value;
        return true;
    }

    bool pull(std::size_t node){
        if(count[node] > 0) return false;
        return replace_length(node, length[node * 2] + length[node * 2 + 1]);
    }

    bool cover(std::size_t node, std::size_t width, int delta){
        const bool covered = count[node] > 0;
        count[node] += delta;
        if(count[node] > 0){
            if(covered) return false;
            const auto left = node * width - leaf_count;
            return replace_length(node, static_cast<Length>(ys[left + width]) - static_cast<Length>(ys[left]));
        }
        if(!covered) return false;
        return width == 1 ? replace_length(node, Length(0)) : pull(node);
    }

public:
    explicit SegmentTree(const std::vector<T>& ys_)
        : ys(ys_), leaf_count(std::bit_ceil(ys.size() - 1)),
          count(leaf_count * 2), length(leaf_count * 2, Length(0)){}

    void add(std::size_t left, std::size_t right, int delta){
        const auto begin = leaf_count + left, end = leaf_count + right;
        if(end - begin == 1){
            std::size_t node = begin;
            if constexpr(std::is_unsigned_v<Length> && !std::is_same_v<Length, bool>){
                const Length previous = length[node];
                if(!cover(node, 1, delta)) return;
                const Length change = length[node] - previous;
                while((node /= 2) != 0 && count[node] == 0) length[node] += change;
            }else if(cover(node, 1, delta)){
                while((node /= 2) != 0 && pull(node)){}
            }
            return;
        }
        left = begin;
        right = end;
        std::size_t widest_change = 0;
        for(std::size_t width = 1; left < right; width *= 2){
            if((left & 1U) && cover(left++, width, delta)) widest_change = width;
            if((right & 1U) && cover(--right, width, delta)) widest_change = width;
            left /= 2;
            right /= 2;
        }
        if(widest_change == 0) return;

        for(std::size_t width = 2; width <= leaf_count; width *= 2){
            const bool partial_left = (begin & (width - 1)) != 0;
            const auto first = begin / width, last = (end - 1) / width;
            bool changed = partial_left && pull(first);
            if((end & (width - 1)) != 0 && (!partial_left || first != last) && pull(last)) changed = true;
            if(width > widest_change && !changed) break;
        }
    }

    Length all() const{ return length[1]; }
};

template<class T>
bool prefer_x_compression(const std::vector<RectangleUnionRectangle<T>>& rectangles){
    constexpr std::size_t sample_rectangles = 512;
    if(rectangles.size() < sample_rectangles) return false;
    std::array<T, 2 * sample_rectangles> xs, ys;
    std::size_t size = 0;
    for(const auto& rect: rectangles){
        if(rect.x1 == rect.x2 || rect.y1 == rect.y2) continue;
        xs[size] = rect.x1;
        ys[size++] = rect.y1;
        xs[size] = rect.x2;
        ys[size++] = rect.y2;
        if(size == xs.size()) break;
    }
    if(size != xs.size()) return false;
    const auto x_last = xs.begin() + size;
    const auto y_last = ys.begin() + size;
    std::sort(xs.begin(), x_last);
    std::sort(ys.begin(), y_last);
    const auto x_end = std::unique(xs.begin(), x_last);
    const auto y_end = std::unique(ys.begin(), y_last);
    if(x_end - xs.begin() <= 2 || 4 * (x_end - xs.begin()) > y_end - ys.begin()) return false;
    // Verify the small coordinate set before using it for the segment tree.
    return std::all_of(rectangles.begin(), rectangles.end(), [&](const auto& rect){
        return rect.x1 == rect.x2 || rect.y1 == rect.y2
            || (std::binary_search(xs.begin(), x_end, rect.x1)
                && std::binary_search(xs.begin(), x_end, rect.x2));
    });
}

template<class Result, class Index = std::size_t, class T>
Result sweep_normalized_area(const std::vector<RectangleUnionRectangle<T>>& rectangles, std::size_t rectangle_count){
    using Length = Measure<Result>;
    std::vector<T> ys;
    std::vector<rectangle_union_internal::Event<T>> events;
    {
        std::vector<std::pair<T, Index>> endpoints;
        endpoints.reserve(rectangle_count * 2);
        for(std::size_t i = 0; i < rectangles.size(); ++i){
            const auto& rect = rectangles[i];
            if(rect.x1 == rect.x2 || rect.y1 == rect.y2) continue;
            endpoints.emplace_back(rect.y1, static_cast<Index>(2 * i));
            endpoints.emplace_back(rect.y2, static_cast<Index>(2 * i + 1));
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
    return static_cast<Result>(answer);
}

template<class T>
T sweep_area(std::vector<RectangleUnionRectangle<T>> rectangles){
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

    if constexpr(std::is_integral_v<T> && sizeof(T) > sizeof(std::uint32_t) && sizeof(T) <= sizeof(std::uint64_t)){
        constexpr auto max_coordinate = std::numeric_limits<std::uint32_t>::max();
        if(rectangle_count >= 4096 && rectangle_count <= max_coordinate / 2){
            T min_x = first->x1, max_x = first->x2;
            T min_y = first->y1, max_y = first->y2;
            for(const auto& rect: rectangles){
                if(rect.x1 == rect.x2 || rect.y1 == rect.y2) continue;
                min_x = std::min(min_x, rect.x1);
                max_x = std::max(max_x, rect.x2);
                min_y = std::min(min_y, rect.y1);
                max_y = std::max(max_y, rect.y2);
            }
            const auto origin_x = static_cast<Length>(min_x), origin_y = static_cast<Length>(min_y);
            // The shifted coordinates fit in 32 bits while differences retain the full area width.
            if(static_cast<Length>(max_x) - origin_x <= max_coordinate
                && static_cast<Length>(max_y) - origin_y <= max_coordinate){
                std::vector<RectangleUnionRectangle<std::uint32_t>> compact;
                compact.reserve(rectangle_count);
                for(const auto& rect: rectangles){
                    if(rect.x1 == rect.x2 || rect.y1 == rect.y2) continue;
                    compact.push_back({
                        static_cast<std::uint32_t>(static_cast<Length>(rect.x1) - origin_x),
                        static_cast<std::uint32_t>(static_cast<Length>(rect.y1) - origin_y),
                        static_cast<std::uint32_t>(static_cast<Length>(rect.x2) - origin_x),
                        static_cast<std::uint32_t>(static_cast<Length>(rect.y2) - origin_y)});
                }
                std::vector<RectangleUnionRectangle<T>>().swap(rectangles);
                return sweep_normalized_area<T, std::uint32_t>(compact, rectangle_count);
            }
        }
    }
    return sweep_normalized_area<T>(rectangles, rectangle_count);
}

} // namespace rectangle_union_internal

template<class T>
T rectangle_union_area(std::vector<RectangleUnionRectangle<T>> rectangles){
    if constexpr(std::is_integral_v<T> && !std::is_same_v<T, bool>){
        if(rectangle_union_internal::prefer_x_compression(rectangles)){
            for(auto& rect: rectangles){
                std::swap(rect.x1, rect.y1);
                std::swap(rect.x2, rect.y2);
            }
        }
    }
    return rectangle_union_internal::sweep_area(std::move(rectangles));
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_OFFLINE_QUERY_GRID_AGGREGATION_RECTANGLE_UNION_HPP_INCLUDED
