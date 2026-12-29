#ifndef CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_INTERVAL_PARTITION_MINIMIZE_MAXIMUM_PARTITION_SUM_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_INTERVAL_PARTITION_MINIMIZE_MAXIMUM_PARTITION_SUM_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

namespace minimize_maximum_partition_sum_internal{

using WideInteger = __int128_t;

struct SegmentCountRange{
    std::size_t minimum = std::numeric_limits<std::size_t>::max();
    std::size_t maximum = 0;

    bool reachable() const{
        return minimum != std::numeric_limits<std::size_t>::max();
    }
};

class SuffixRangeTree{
    std::size_t coordinate_count_;
    std::vector<std::size_t> minimum_data_;
    std::vector<std::size_t> maximum_data_;

public:
    explicit SuffixRangeTree(std::size_t coordinate_count)
        : coordinate_count_(coordinate_count),
          minimum_data_(coordinate_count + 1,
              std::numeric_limits<std::size_t>::max()),
          maximum_data_(coordinate_count + 1, 0){}

    void clear(){
        std::fill(
            minimum_data_.begin(),
            minimum_data_.end(),
            std::numeric_limits<std::size_t>::max()
        );
        std::fill(maximum_data_.begin(), maximum_data_.end(), 0);
    }

    void add(std::size_t coordinate, SegmentCountRange value){
        std::size_t index = coordinate_count_ - coordinate;
        while(index <= coordinate_count_){
            minimum_data_[index] = std::min(minimum_data_[index], value.minimum);
            maximum_data_[index] = std::max(maximum_data_[index], value.maximum);
            const std::size_t next = index + (index & (~index + 1));
            if(next <= index) break;
            index = next;
        }
    }

    SegmentCountRange suffix(std::size_t first_coordinate) const{
        SegmentCountRange result;
        std::size_t index = coordinate_count_ - first_coordinate;
        while(index > 0){
            result.minimum = std::min(result.minimum, minimum_data_[index]);
            result.maximum = std::max(result.maximum, maximum_data_[index]);
            index -= index & (~index + 1);
        }
        return result;
    }
};

inline long long narrow_answer(WideInteger answer){
    if(answer < static_cast<WideInteger>(std::numeric_limits<long long>::lowest())
        || answer > static_cast<WideInteger>(std::numeric_limits<long long>::max())){
        throw std::overflow_error(
            "library assertion fault: result is not representable by long long "
            "(minimize_maximum_partition_sum)."
        );
    }
    return static_cast<long long>(answer);
}

inline bool feasible(
    const std::vector<std::size_t>& ranks,
    const std::vector<WideInteger>& coordinates,
    std::size_t partition_count,
    WideInteger limit,
    SuffixRangeTree& range_tree,
    std::vector<std::size_t>& first
){
    // The lower bounds for sorted prefix sums minus a common limit
    // are nondecreasing, so one scan supplies all suffix queries.
    std::size_t left = 0;
    for(std::size_t i = 0; i < coordinates.size(); ++i){
        const WideInteger threshold = coordinates[i] - limit;
        while(left < coordinates.size() && coordinates[left] < threshold) ++left;
        first[i] = left;
    }

    range_tree.clear();
    range_tree.add(ranks.front(), {0, 0});
    SegmentCountRange last;
    for(std::size_t position = 1; position < ranks.size(); ++position){
        const std::size_t rank = ranks[position];
        const SegmentCountRange predecessor = range_tree.suffix(first[rank]);
        if(!predecessor.reachable()) continue;
        const SegmentCountRange current{
            predecessor.minimum + 1,
            predecessor.maximum + 1
        };
        range_tree.add(rank, current);
        if(position + 1 == ranks.size()) last = current;
    }
    return last.reachable()
        && last.minimum <= partition_count
        && partition_count <= last.maximum;
}

} // namespace minimize_maximum_partition_sum_internal

inline long long minimize_maximum_partition_sum(
    const std::vector<long long>& values,
    std::size_t partition_count
){
    using minimize_maximum_partition_sum_internal::WideInteger;
    if(values.empty()){
        throw std::invalid_argument(
            "library assertion fault: values must not be empty "
            "(minimize_maximum_partition_sum)."
        );
    }
    if(partition_count == 0 || partition_count > values.size()){
        throw std::invalid_argument(
            "library assertion fault: range violation "
            "(minimize_maximum_partition_sum)."
        );
    }

    if(partition_count == values.size()){
        return *std::max_element(values.begin(), values.end());
    }

    using minimize_maximum_partition_sum_internal::narrow_answer;
    WideInteger negative = 0;
    WideInteger upper = 0;
    for(long long value: values){
        if(value < 0) negative += value;
        else upper += value;
    }
    const WideInteger total = negative + upper;
    if(partition_count == 1) return narrow_answer(total);

    // At least one part reaches the average. Truncation towards zero
    // gives a valid integer lower bound for both signs.
    WideInteger lower = total / static_cast<WideInteger>(partition_count);
    const auto search = [&](const auto& can_partition){
        while(lower < upper){
            const WideInteger middle = lower + (upper - lower) / 2;
            if(can_partition(middle)) upper = middle;
            else lower = middle + 1;
        }
        return narrow_answer(lower);
    };
    if(negative == 0){
        lower = std::max<WideInteger>(lower, *std::max_element(values.begin(), values.end()));
        // Take the longest possible parts. Any part can be split further.
        return search([&](WideInteger limit){
            WideInteger sum = 0;
            std::size_t count = 1;
            for(long long value: values){
                if(sum + value > limit){
                    if(++count > partition_count) return false;
                    sum = 0;
                }
                sum += value;
            }
            return true;
        });
    }
    if(upper == 0){
        // End each part as early as possible. Any leftover suffix can
        // be appended to the last part without increasing its sum.
        return search([&](WideInteger limit){
            WideInteger sum = 0;
            std::size_t count = 0;
            for(long long value: values){
                sum += value;
                if(sum <= limit){
                    sum = 0;
                    if(++count == partition_count) return true;
                }
            }
            return false;
        });
    }

    // No part can exceed the maximum subarray sum.
    upper = 0;
    WideInteger smallest_prefix = 0;
    std::vector<WideInteger> coordinates(values.size() + 1, 0);
    for(std::size_t i = 0; i < values.size(); ++i){
        coordinates[i + 1] = coordinates[i] + values[i];
        upper = std::max(upper, coordinates[i + 1] - smallest_prefix);
        smallest_prefix = std::min(smallest_prefix, coordinates[i + 1]);
    }
    std::sort(coordinates.begin(), coordinates.end());
    coordinates.erase(
        std::unique(coordinates.begin(), coordinates.end()),
        coordinates.end()
    );
    std::vector<std::size_t> ranks;
    ranks.reserve(values.size() + 1);
    WideInteger prefix = 0;
    for(std::size_t i = 0; i <= values.size(); ++i){
        if(i != 0) prefix += values[i - 1];
        ranks.push_back(static_cast<std::size_t>(
            std::lower_bound(coordinates.begin(), coordinates.end(), prefix)
                - coordinates.begin()
        ));
    }
    std::vector<std::size_t> first(coordinates.size());
    minimize_maximum_partition_sum_internal::SuffixRangeTree range_tree(
        coordinates.size()
    );

    return search([&](WideInteger limit){
        return minimize_maximum_partition_sum_internal::feasible(
            ranks, coordinates, partition_count, limit, range_tree, first
        );
    });
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_INTERVAL_PARTITION_MINIMIZE_MAXIMUM_PARTITION_SUM_HPP_INCLUDED
