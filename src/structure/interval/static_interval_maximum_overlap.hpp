#ifndef CPPLIB_SRC_STRUCTURE_INTERVAL_STATIC_INTERVAL_MAXIMUM_OVERLAP_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_INTERVAL_STATIC_INTERVAL_MAXIMUM_OVERLAP_HPP_INCLUDED

#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

#include "../range_query/aggregation/sparse_table.hpp"
#include "../types/monoid/common_monoids.hpp"

template<class Coordinate, int MAX_ENDPOINTS = -1>
class StaticIntervalMaximumOverlap{
    static constexpr MaxMonoid<int> maximum_{};
    int interval_count_;
    std::vector<int> after_;
    std::vector<Coordinate> coordinates_;
    std::unique_ptr<SparseTable<maximum_, MAX_ENDPOINTS>> table_;

public:
    explicit StaticIntervalMaximumOverlap(
        std::vector<std::pair<Coordinate, Coordinate>> closed_intervals
    ) : interval_count_(cpplib_detail::checked_int_size(closed_intervals.size())){
        std::vector<Coordinate> starts, ends;
        starts.reserve(closed_intervals.size());
        ends.reserve(closed_intervals.size());
        for(auto& [left, right]: closed_intervals){
            if(right < left) std::swap(left, right);
            starts.push_back(left);
            ends.push_back(right);
        }
        std::sort(starts.begin(), starts.end());
        std::sort(ends.begin(), ends.end());

        std::vector<int> overlap;
        coordinates_.reserve(closed_intervals.size() * 2);
        int begun = 0, ended = 0;
        while(ended < interval_count_){
            const auto& x = begun < interval_count_ && starts[begun] < ends[ended]
                ? starts[begun] : ends[ended];
            coordinates_.push_back(x);
            // Closed intervals count both starts and ends at x.
            while(begun < interval_count_ && !(x < starts[begun])) ++begun;
            overlap.push_back(begun - ended);
            while(ended < interval_count_ && !(x < ends[ended])) ++ended;
            after_.push_back(begun - ended);
        }
        (void)cpplib_detail::checked_int_size(coordinates_.size());
        if(!overlap.empty()){
            table_ = std::make_unique<
                SparseTable<maximum_, MAX_ENDPOINTS>
            >(overlap);
        }
    }

    int interval_count() const{ return coordinates_.empty() ? 0 : interval_count_; }

    int maximum_overlap(Coordinate left, Coordinate right) const{
        if(right < left) std::swap(left, right);
        const auto first = std::lower_bound(coordinates_.begin(), coordinates_.end(), left);
        if(first == coordinates_.end()) return 0;
        const int index = static_cast<int>(first - coordinates_.begin());
        if(right < *first) return index == 0 ? 0 : after_[index - 1];

        // At a closed endpoint coverage is at least that of either adjacent gap.
        const auto last = std::upper_bound(first, coordinates_.end(), right);
        return table_->prod(index, static_cast<int>(last - coordinates_.begin()));
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_INTERVAL_STATIC_INTERVAL_MAXIMUM_OVERLAP_HPP_INCLUDED
