#ifndef CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_ORTHOGONAL_RANGE_REPORTING_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_ORTHOGONAL_RANGE_REPORTING_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

template<class Coordinate>
class OrthogonalRangeReporting{
    struct Point{
        Coordinate x;
        Coordinate y;
        int input_index;
    };
    struct YEntry{
        Coordinate y;
        int input_index;
    };

    std::vector<Point> points_;
    std::vector<YEntry> tree_;

    // 幅は 2 の冪。末尾に余る n % width 個を除いた長さ。
    static std::size_t level_size(std::size_t n, std::size_t width){
        return n & ~(width - 1);
    }

    static bool y_less(const YEntry& left, const YEntry& right){
        if(left.y < right.y) return true;
        if(right.y < left.y) return false;
        return left.input_index < right.input_index;
    }

    void append(
        std::size_t start,
        std::size_t width,
        const Coordinate& lower_y,
        const Coordinate& upper_y,
        std::vector<int>& result
    ) const {
        const auto begin = tree_.begin() + start;
        const auto end = begin + width;
        const auto first = std::lower_bound(
            begin, end, lower_y,
            [](const YEntry& entry, const Coordinate& bound){
                return entry.y < bound;
            }
        );
        if(first == end || !(first->y < upper_y)) return;
        // 少数なら走査だけで済ませ、多数なら上端を求めて一括で容量を確保する。
        constexpr int scan_limit = 8;
        if(end - first > scan_limit && first[scan_limit].y < upper_y){
            const auto last = std::lower_bound(
                first + scan_limit + 1, end, upper_y,
                [](const YEntry& entry, const Coordinate& bound){
                    return entry.y < bound;
                }
            );
            const auto count = static_cast<std::size_t>(last - first);
            const auto start_index = result.size();
            result.resize(start_index + count);
            std::transform(first, last, result.begin() + start_index,
                [](const YEntry& entry){ return entry.input_index; });
        }else{
            auto it = first;
            do{
                result.push_back(it->input_index);
                ++it;
            }while(it != end && it->y < upper_y);
        }
    }

public:
    OrthogonalRangeReporting() = default;

    explicit OrthogonalRangeReporting(
        const std::vector<std::pair<Coordinate, Coordinate>>& points
    ){
        if(points.size() > static_cast<std::size_t>(
            std::numeric_limits<int>::max()
        ))[[unlikely]]{
            throw std::length_error(
                "too many points (OrthogonalRangeReporting)"
            );
        }
        points_.reserve(points.size());
        for(int index = 0; index < static_cast<int>(points.size()); ++index){
            points_.push_back({
                points[static_cast<std::size_t>(index)].first,
                points[static_cast<std::size_t>(index)].second,
                index
            });
        }
        std::sort(points_.begin(), points_.end(),
            [](const Point& left, const Point& right){
                if(left.x < right.x) return true;
                if(right.x < left.x) return false;
                if(left.y < right.y) return true;
                if(right.y < left.y) return false;
                return left.input_index < right.input_index;
            }
        );
        const std::size_t n = points_.size();
        if(n == 0) return;
        // 完全な区間だけを葉から段ごとに詰める。端数の区間は検索で使わない。
        std::size_t total = 0;
        for(std::size_t width = 1; width <= n; width *= 2){
            total += level_size(n, width);
        }
        tree_.reserve(total);
        for(const auto& point: points_){
            tree_.push_back({point.y, point.input_index});
        }
        std::size_t offset = 0;
        for(std::size_t width = 1; width <= n / 2; width *= 2){
            const auto* level = tree_.data() + offset;
            offset = tree_.size();
            for(std::size_t i = 0; i + 2 * width <= n; i += 2 * width){
                const auto middle = level + i + width;
                std::merge(
                    level + i, middle, middle, middle + width,
                    std::back_inserter(tree_), y_less
                );
            }
        }
    }

    int size() const noexcept {
        return static_cast<int>(points_.size());
    }

    std::vector<int> report(
        const Coordinate& lower_x,
        const Coordinate& upper_x,
        const Coordinate& lower_y,
        const Coordinate& upper_y
    ) const {
        if(upper_x < lower_x || upper_y < lower_y)[[unlikely]]{
            throw std::invalid_argument(
                "OrthogonalRangeReporting: invalid rectangle"
            );
        }
        if(!(lower_x < upper_x) || !(lower_y < upper_y)) return {};
        std::size_t left = static_cast<std::size_t>(
            std::lower_bound(
                points_.begin(), points_.end(), lower_x,
                [](const Point& point, const Coordinate& bound){
                    return point.x < bound;
                }
            ) - points_.begin()
        );
        std::size_t right = static_cast<std::size_t>(
            std::lower_bound(
                points_.begin(), points_.end(), upper_x,
                [](const Point& point, const Coordinate& bound){
                    return point.x < bound;
                }
            ) - points_.begin()
        );
        std::vector<int> result;
        // 半開区間に完全に含まれる節点だけを使うため、各節点の長さは width。
        std::size_t offset = 0;
        for(std::size_t width = 1; left < right; width *= 2){
            if((left & width) != 0){
                append(offset + left, width, lower_y, upper_y, result);
                left += width;
            }
            if((right & width) != 0){
                right -= width;
                append(offset + right, width, lower_y, upper_y, result);
            }
            offset += level_size(points_.size(), width);
        }
        return result;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_ORTHOGONAL_RANGE_REPORTING_HPP_INCLUDED
