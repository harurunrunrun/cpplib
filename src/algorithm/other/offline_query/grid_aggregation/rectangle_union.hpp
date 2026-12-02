#ifndef CPPLIB_SRC_ALGORITHM_OTHER_OFFLINE_QUERY_GRID_AGGREGATION_RECTANGLE_UNION_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_OFFLINE_QUERY_GRID_AGGREGATION_RECTANGLE_UNION_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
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
struct Event{
    T x;
    int y1;
    int y2;
    int delta;
};

template<class T>
class SegmentTree{
    int n;
    const std::vector<T>& ys;
    std::vector<int> count;
    std::vector<T> length;

    void pull(std::size_t node, int left, int right){
        if(count[node] > 0){
            length[node] = ys[right] - ys[left];
        }else if(left + 1 == right){
            length[node] = T(0);
        }else{
            length[node] = length[node * 2] + length[node * 2 + 1];
        }
    }

    void add(std::size_t node, int left, int right, int query_left, int query_right, int delta){
        if(left == query_left && right == query_right){
            count[node] += delta;
        }else{
            const int middle = left + (right - left) / 2;
            if(query_left < middle){
                add(node * 2, left, middle, query_left, std::min(middle, query_right), delta);
            }
            if(middle < query_right){
                add(node * 2 + 1, middle, right, std::max(middle, query_left), query_right, delta);
            }
        }
        pull(node, left, right);
    }

public:
    explicit SegmentTree(const std::vector<T>& ys_) : n(static_cast<int>(ys_.size()) - 1), ys(ys_){
        const std::size_t capacity = 4 * ys.size();
        count.assign(capacity, 0);
        length.assign(capacity, T(0));
    }

    void add(int left, int right, int delta){
        if(left >= right || n <= 0) return;
        add(1, 0, n, left, right, delta);
    }

    T all() const{
        return length[1];
    }
};

} // namespace rectangle_union_internal

template<class T>
T rectangle_union_area(std::vector<RectangleUnionRectangle<T>> rectangles){
    std::vector<T> ys;
    ys.reserve(rectangles.size() * 2);
    for(auto& rect: rectangles){
        if(rect.x1 > rect.x2) std::swap(rect.x1, rect.x2);
        if(rect.y1 > rect.y2) std::swap(rect.y1, rect.y2);
        if(rect.x1 == rect.x2 || rect.y1 == rect.y2) continue;
        ys.push_back(rect.y1);
        ys.push_back(rect.y2);
    }
    if(ys.empty()) return T(0);
    const std::size_t event_count = ys.size();
    std::sort(ys.begin(), ys.end());
    ys.erase(std::unique(ys.begin(), ys.end()), ys.end());
    if(ys.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
        ys.size() > std::numeric_limits<std::size_t>::max() / 4){
        throw std::length_error("too many rectangle union coordinates");
    }
    std::vector<rectangle_union_internal::Event<T>> events;
    events.reserve(event_count);
    for(const auto& rect: rectangles){
        if(rect.x1 == rect.x2 || rect.y1 == rect.y2) continue;
        const int y1 = static_cast<int>(std::lower_bound(ys.begin(), ys.end(), rect.y1) - ys.begin());
        const int y2 = static_cast<int>(std::lower_bound(ys.begin(), ys.end(), rect.y2) - ys.begin());
        events.push_back({rect.x1, y1, y2, 1});
        events.push_back({rect.x2, y1, y2, -1});
    }
    std::sort(events.begin(), events.end(), [](const auto& lhs, const auto& rhs){
        return lhs.x < rhs.x;
    });
    rectangle_union_internal::SegmentTree<T> seg(ys);
    T answer = T(0);
    T previous_x = events[0].x;
    for(std::size_t i = 0; i < events.size();){
        T x = events[i].x;
        answer += seg.all() * (x - previous_x);
        while(i < events.size() && events[i].x == x){
            seg.add(events[i].y1, events[i].y2, events[i].delta);
            i++;
        }
        previous_x = x;
    }
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_OFFLINE_QUERY_GRID_AGGREGATION_RECTANGLE_UNION_HPP_INCLUDED
