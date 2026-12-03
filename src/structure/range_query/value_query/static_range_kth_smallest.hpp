#ifndef CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_STATIC_RANGE_KTH_SMALLEST_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_STATIC_RANGE_KTH_SMALLEST_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

#include "../../array/static_or_vector.hpp"
#include "../../wavelet_matrix/static/wavelet_matrix.hpp"

template<class Value, int MAX_SIZE = -1>
class StaticRangeKthSmallest{
    static_assert(MAX_SIZE == -1 || MAX_SIZE > 0);

    static constexpr int rank_bits = MAX_SIZE < 0 ? std::numeric_limits<int>::digits
        : std::max(1, static_cast<int>(std::bit_width(static_cast<unsigned>(MAX_SIZE - 1))));

    int size_;
    std::vector<Value> distinct_;
    WaveletMatrix<unsigned, MAX_SIZE, rank_bits> matrix_;

    static int checked_size(std::size_t size){
        if(MAX_SIZE >= 0 && static_cast<std::size_t>(MAX_SIZE) < size)[[unlikely]]{
            throw std::length_error(
                "StaticRangeKthSmallest size capacity exceeded"
            );
        }
        return cpplib_detail::checked_int_size(size);
    }

    static std::vector<Value> distinct_values(const std::vector<Value>& values){
        auto distinct = values;
        std::sort(distinct.begin(), distinct.end());
        distinct.erase(std::unique(distinct.begin(), distinct.end(),
            [](const Value& left, const Value& right){ return !(left < right) && !(right < left); }),
            distinct.end());
        return distinct;
    }

    static std::vector<unsigned> ranks(const std::vector<Value>& values, const std::vector<Value>& distinct){
        std::vector<unsigned> encoded;
        encoded.reserve(values.size());
        for(const Value& value: values){
            encoded.push_back(static_cast<unsigned>(
                std::lower_bound(distinct.begin(), distinct.end(), value) - distinct.begin()));
        }
        return encoded;
    }

public:
    explicit StaticRangeKthSmallest(const std::vector<Value>& values):
        size_(checked_size(values.size())), distinct_(distinct_values(values)),
        matrix_(ranks(values, distinct_)){}

    StaticRangeKthSmallest(const StaticRangeKthSmallest&) = delete;
    StaticRangeKthSmallest& operator=(const StaticRangeKthSmallest&) = delete;
    StaticRangeKthSmallest(StaticRangeKthSmallest&&) = default;
    StaticRangeKthSmallest& operator=(StaticRangeKthSmallest&&) = default;

    int size() const noexcept{ return size_; }
    bool empty() const noexcept{ return size_ == 0; }

    Value kth_smallest(int left, int right, int order) const{
        if(left < 0 || right < left || size_ < right)[[unlikely]]{
            throw std::out_of_range(
                "StaticRangeKthSmallest query range is out of range"
            );
        }
        if(order < 0 || right - left <= order)[[unlikely]]{
            throw std::out_of_range(
                "StaticRangeKthSmallest order is out of range"
            );
        }
        return distinct_[matrix_.kth_smallest(left, right, order)];
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_STATIC_RANGE_KTH_SMALLEST_HPP_INCLUDED
