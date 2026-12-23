#ifndef CPPLIB_SRC_ALGORITHM_OTHER_OFFLINE_QUERY_RANGE_COUNT_OFFLINE_INTERVAL_CONTAINMENT_COUNT_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_OFFLINE_QUERY_RANGE_COUNT_OFFLINE_INTERVAL_CONTAINMENT_COUNT_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include "../point_rectangle/offline_point_add_rectangle_sum.hpp"

template<class Coordinate = long long>
class OfflineIntervalContainmentCount{
    enum class Kind{ Initial, Add, Contained, Containing };
    struct Operation{
        Kind kind;
        Coordinate left, right;
    };

    std::vector<Operation> operations_;
    std::size_t query_count_ = 0;

    void append(Kind kind, const Coordinate& left, const Coordinate& right){
        if(right < left)[[unlikely]]{
            throw std::invalid_argument("OfflineIntervalContainmentCount interval is reversed");
        }
        operations_.push_back({kind, left, right});
    }

public:
    void add_initial_interval(const Coordinate& left, const Coordinate& right){
        append(Kind::Initial, left, right);
    }

    void add_interval(const Coordinate& left, const Coordinate& right){
        append(Kind::Add, left, right);
    }

    // Count stored [a, b) with left <= a and b <= right.
    std::size_t count_contained_in(const Coordinate& left, const Coordinate& right){
        append(Kind::Contained, left, right);
        return query_count_++;
    }

    // Count stored [a, b) with a <= left and right <= b.
    std::size_t count_containing(const Coordinate& left, const Coordinate& right){
        append(Kind::Containing, left, right);
        return query_count_++;
    }

    std::size_t query_count() const noexcept{ return query_count_; }

    std::vector<std::size_t> solve() const{
        const std::size_t intervals = operations_.size() - query_count_;
        if(query_count_ == 0 || intervals == 0) return std::vector<std::size_t>(query_count_);

        // Use rank boundaries instead of adding one to a possibly maximal endpoint.
        std::vector<Coordinate> endpoints;
        endpoints.reserve(2 * intervals);
        for(const auto& op: operations_){
            if(op.kind == Kind::Initial || op.kind == Kind::Add){
                endpoints.push_back(op.left);
                endpoints.push_back(op.right);
            }
        }
        std::sort(endpoints.begin(), endpoints.end());
        const auto lower = [&](const Coordinate& x){
            return static_cast<std::size_t>(
                std::lower_bound(endpoints.begin(), endpoints.end(), x) - endpoints.begin()
            );
        };
        const auto upper = [&](const Coordinate& x){
            return static_cast<std::size_t>(
                std::upper_bound(endpoints.begin(), endpoints.end(), x) - endpoints.begin()
            );
        };

        OfflinePointAddRectangleSum<std::size_t, std::size_t> points;
        const std::size_t end = endpoints.size();
        for(const auto& op: operations_){
            switch(op.kind){
            case Kind::Initial:
                points.add_initial_point(lower(op.left), lower(op.right), 1);
                break;
            case Kind::Add:
                points.add_point(lower(op.left), lower(op.right), 1);
                break;
            case Kind::Contained:
                points.rectangle_sum(lower(op.left), 0, end, upper(op.right));
                break;
            case Kind::Containing:
                points.rectangle_sum(0, lower(op.right), upper(op.left), end);
                break;
            }
        }
        return points.solve();
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_OFFLINE_QUERY_RANGE_COUNT_OFFLINE_INTERVAL_CONTAINMENT_COUNT_HPP_INCLUDED
