#ifndef CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_ORTHOGONAL_RANGE_REPORTING_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_ORTHOGONAL_RANGE_REPORTING_HPP_INCLUDED

#include <algorithm>
#include <bit>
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
    std::vector<std::size_t> tree_begin_;
    std::vector<int> tree_size_;
    std::size_t leaf_count_ = 1;

    static bool y_less(const YEntry& left, const YEntry& right){
        if(left.y < right.y) return true;
        if(right.y < left.y) return false;
        return left.input_index < right.input_index;
    }

    void append(
        std::size_t node,
        const Coordinate& lower_y,
        const Coordinate& upper_y,
        std::vector<int>& result
    ) const {
        const auto begin = tree_.begin() + tree_begin_[node];
        const auto end = begin + tree_size_[node];
        const auto first = std::lower_bound(
            begin, end, lower_y,
            [](const YEntry& entry, const Coordinate& bound){
                return entry.y < bound;
            }
        );
        const auto last = std::lower_bound(
            begin, end, upper_y,
            [](const YEntry& entry, const Coordinate& bound){
                return entry.y < bound;
            }
        );
        for(auto iterator = first; iterator != last; ++iterator){
            result.push_back(iterator->input_index);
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
        while(leaf_count_ < points_.size()) leaf_count_ *= 2;
        tree_begin_.resize(leaf_count_ * 2);
        tree_size_.resize(leaf_count_ * 2);
        tree_.reserve(
            points_.size() * std::bit_width(leaf_count_)
        );
        for(std::size_t index = 0; index < points_.size(); ++index){
            const std::size_t node = leaf_count_ + index;
            tree_begin_[node] = tree_.size();
            tree_size_[node] = 1;
            tree_.push_back({
                points_[index].y, points_[index].input_index
            });
        }
        for(std::size_t node = leaf_count_; node-- > 1; ){
            const std::size_t left_node = node * 2;
            const std::size_t right_node = left_node + 1;
            const auto left = tree_.begin() + tree_begin_[left_node];
            const auto left_end = left + tree_size_[left_node];
            const auto right = tree_.begin() + tree_begin_[right_node];
            const auto right_end = right + tree_size_[right_node];
            tree_begin_[node] = tree_.size();
            tree_size_[node] = tree_size_[left_node] + tree_size_[right_node];
            std::merge(
                left, left_end, right, right_end,
                std::back_inserter(tree_), y_less
            );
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
        left += leaf_count_;
        right += leaf_count_;
        std::vector<int> result;
        while(left < right){
            if((left & 1U) != 0U) append(left++, lower_y, upper_y, result);
            if((right & 1U) != 0U) append(--right, lower_y, upper_y, result);
            left /= 2;
            right /= 2;
        }
        return result;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_ORTHOGONAL_RANGE_REPORTING_HPP_INCLUDED
