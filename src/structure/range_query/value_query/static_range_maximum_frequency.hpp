#ifndef CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_STATIC_RANGE_MAXIMUM_FREQUENCY_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_STATIC_RANGE_MAXIMUM_FREQUENCY_HPP_INCLUDED

#include <algorithm>
#include <optional>
#include <stdexcept>
#include <vector>

#include "../aggregation/sparse_table.hpp"
#include "../extrema/static_range_minimum.hpp"
#include "../../types/monoid/common_monoids.hpp"

template<class T, int MAX_SIZE = -1>
class StaticRangeMaximumFrequency{
    static_assert(MAX_SIZE == -1 || MAX_SIZE > 0);
    static constexpr MaxMonoid<int> maximum_{};
    std::vector<int> group_;
    std::vector<int> offset_;
    int common_frequency_ = 0;
    std::optional<SparseTable<maximum_>> small_table_;
    std::optional<StaticRangeMinimum<int, MAX_SIZE>> table_;

public:
    explicit StaticRangeMaximumFrequency(const std::vector<T>& values){
        if(!std::is_sorted(values.begin(), values.end()))[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: values are not sorted "
                "(StaticRangeMaximumFrequency)."
            );
        }
        const int count = cpplib_detail::checked_int_size(values.size());
        group_.resize(values.size());
        std::vector<int> frequencies;
        for(int left = 0; left < count;){
            int right = left + 1;
            while(right < count
                && values[static_cast<std::size_t>(right)]
                    == values[static_cast<std::size_t>(left)]) ++right;
            const int group = static_cast<int>(frequencies.size());
            offset_.push_back(left);
            frequencies.push_back(right - left);
            std::fill(group_.begin() + left, group_.begin() + right, group);
            left = right;
        }
        offset_.push_back(count);
        if(frequencies.size() > static_cast<std::size_t>(MAX_SIZE))[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (constructor).");
        }
        if(frequencies.empty()) return;
        if(std::all_of(frequencies.begin(), frequencies.end(), [&](int value){
            return value == frequencies.front();
        })){
            common_frequency_ = frequencies.front();
        }else if(frequencies.size() <= 8192){
            small_table_.emplace(frequencies);
        }else{
            for(int& frequency: frequencies) frequency = -frequency;
            table_.emplace(frequencies);
        }
    }

    int size() const{ return static_cast<int>(group_.size()); }

    int maximum_frequency(int left, int right) const{
        if(left < 0 || right <= left || size() < right)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: invalid range "
                "(StaticRangeMaximumFrequency)."
            );
        }
        const int left_group = group_[static_cast<std::size_t>(left)];
        const int right_group = group_[static_cast<std::size_t>(right - 1)];
        if(left_group == right_group) return right - left;
        const int ends = std::max(offset_[left_group + 1] - left, right - offset_[right_group]);
        if(left_group + 1 == right_group) return ends;
        if(small_table_){
            return std::max(ends, small_table_->prod(left_group + 1, right_group));
        }
        const int middle = table_ ? -table_->minimum(left_group + 1, right_group) : common_frequency_;
        return std::max(ends, middle);
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_STATIC_RANGE_MAXIMUM_FREQUENCY_HPP_INCLUDED
