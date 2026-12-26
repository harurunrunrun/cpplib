#ifndef CPPLIB_SRC_STRUCTURE_INTERVAL_STATIC_INTERVAL_COVERAGE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_INTERVAL_STATIC_INTERVAL_COVERAGE_HPP_INCLUDED

#include "../array/static_or_vector.hpp"
#include <stdexcept>
#include <utility>
#include <vector>

template<int MAX_COORDINATE = -1>
class StaticIntervalCoverage{
    std::vector<int> coverage_;

public:
    StaticIntervalCoverage(
        int coordinate_count,
        const std::vector<std::pair<int, int>>& closed_intervals
    ){
        if(coordinate_count < 0 || (MAX_COORDINATE >= 0 && MAX_COORDINATE < coordinate_count))[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: size out of range "
                "(StaticIntervalCoverage)."
            );
        }
        (void)cpplib_detail::checked_int_size(closed_intervals.size());
        // Use the output buffer for differences, including a right sentinel.
        coverage_.resize(static_cast<std::size_t>(coordinate_count) + 1);
        for(const auto& [left, right]: closed_intervals){
            if(left < 0 || right < left || coordinate_count <= right)[[unlikely]]{
                throw std::runtime_error(
                    "library assertion fault: interval out of range "
                    "(StaticIntervalCoverage)."
                );
            }
            ++coverage_[static_cast<std::size_t>(left)];
            --coverage_[static_cast<std::size_t>(right + 1)];
        }
        coverage_.pop_back();
        int current = 0;
        for(int& count: coverage_){
            current += count;
            count = current;
        }
    }

    int size() const{ return static_cast<int>(coverage_.size()); }

    int coverage_at(int position) const{
        if(position < 0 || size() <= position)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: index out of range "
                "(StaticIntervalCoverage)."
            );
        }
        return coverage_[static_cast<std::size_t>(position)];
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_INTERVAL_STATIC_INTERVAL_COVERAGE_HPP_INCLUDED
