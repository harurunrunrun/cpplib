#ifndef CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_RANGE_TREE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_RANGE_TREE_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

template<class Coordinate, class Payload = int>
class RangeTree{
public:
    struct Point{ Coordinate x, y; Payload payload; };

private:
    std::vector<Point> points_;
    std::vector<Coordinate> sorted_y_;
    // 各深さで [left, right) の点を y 順に並べ、各位置より前に
    // 左の子から取り込んだ点の個数を記録する。
    std::vector<int> order_;
    std::vector<int> left_count_;

    void build(std::size_t offset, int left, int right){
        if(right - left == 1){
            order_[offset + left] = left;
            return;
        }
        if(right - left == 2){
            const bool reverse = points_[left + 1].y < points_[left].y;
            order_[offset + left] = left + reverse;
            order_[offset + left + 1] = left + !reverse;
            return;
        }
        const int middle = left + (right - left) / 2;
        const std::size_t next = offset + points_.size();
        build(next, left, middle);
        build(next, middle, right);
        int l = left, r = middle;
        int i = left;
        while(l < middle && r < right){
            left_count_[offset + i] = l - left;
            const int a = order_[next + l], b = order_[next + r];
            if(points_[b].y < points_[a].y){
                order_[offset + i++] = b;
                ++r;
            }else{
                order_[offset + i++] = a;
                ++l;
            }
        }
        while(l < middle){
            left_count_[offset + i] = l - left;
            order_[offset + i++] = order_[next + l++];
        }
        while(r < right){
            left_count_[offset + i] = middle - left;
            order_[offset + i++] = order_[next + r++];
        }
    }

    void report(std::size_t offset, int left, int right, int query_left, int query_right,
                int first, int last, std::vector<Payload>& result) const {
        if(first == last) return;
        if(query_left <= left && right <= query_right){
            const auto count = static_cast<std::size_t>(last - first);
            if(count > result.capacity() - result.size()){
                result.reserve(result.size() + std::max(count, result.size()));
            }
            for(int i = first; i < last; ++i){
                result.push_back(points_[order_[offset + i]].payload);
            }
            return;
        }
        if(right - left == 2){
            for(int i = first; i < last; ++i){
                const int index = order_[offset + i];
                if(query_left <= index && index < query_right) result.push_back(points_[index].payload);
            }
            return;
        }
        const int middle = left + (right - left) / 2;
        // 親の [first, last) を、両端より前の左の点数と右の点数で分割する。
        const int before = left_count_[offset + first];
        const int after = last == right ? middle - left : left_count_[offset + last];
        const std::size_t next = offset + points_.size();
        if(query_left < middle){
            report(next, left, middle, query_left, query_right,
                   left + before, left + after, result);
        }
        if(middle < query_right){
            report(next, middle, right, query_left, query_right,
                   middle + (first - left - before), middle + (last - left - after), result);
        }
    }

public:
    RangeTree() = default;
    explicit RangeTree(std::vector<Point> points): points_(std::move(points)){
        std::sort(points_.begin(), points_.end(), [](const Point& a, const Point& b){
            if(a.x != b.x) return a.x < b.x;
            return a.y < b.y;
        });
        if(!points_.empty()){
            const std::size_t n = points_.size();
            // 2 点以下の区間では子の配列を作らない。
            const auto levels = std::max(1, static_cast<int>(std::bit_width(n - 1)));
            order_.resize(n * levels);
            left_count_.resize(n * (levels - 1));
            build(0, 0, size());
            sorted_y_.reserve(n);
            for(std::size_t i = 0; i < n; ++i) sorted_y_.push_back(points_[order_[i]].y);
        }
    }
    int size() const noexcept { return static_cast<int>(points_.size()); }
    std::vector<Payload> report(const Coordinate& lower_x, const Coordinate& upper_x,
                                const Coordinate& lower_y, const Coordinate& upper_y) const {
        if(upper_x < lower_x || upper_y < lower_y) throw std::invalid_argument("RangeTree: invalid rectangle");
        std::vector<Payload> result;
        if(points_.empty() || !(lower_x < upper_x) || !(lower_y < upper_y)) return result;
        const int left = static_cast<int>(std::lower_bound(points_.begin(), points_.end(), lower_x,
            [](const Point& point, const Coordinate& x){ return point.x < x; }) - points_.begin());
        const int right = static_cast<int>(std::lower_bound(points_.begin(), points_.end(), upper_x,
            [](const Point& point, const Coordinate& x){ return point.x < x; }) - points_.begin());
        if(left == right) return result;
        if(!(points_[left].x != points_[right - 1].x)){
            // x が全て同じなら、元の点列も y 順に並んでいる。
            const auto end = points_.begin() + right;
            auto it = std::lower_bound(points_.begin() + left, end, lower_y,
                [](const Point& point, const Coordinate& y){ return point.y < y; });
            for(; it != end && it->y < upper_y; ++it) result.push_back(it->payload);
            return result;
        }
        auto lower_bound_y = [&](const Coordinate& y){
            return static_cast<int>(std::lower_bound(
                sorted_y_.begin(), sorted_y_.end(), y
            ) - sorted_y_.begin());
        };
        report(0, 0, size(), left, right, lower_bound_y(lower_y), lower_bound_y(upper_y), result);
        return result;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_RANGE_TREE_HPP_INCLUDED
