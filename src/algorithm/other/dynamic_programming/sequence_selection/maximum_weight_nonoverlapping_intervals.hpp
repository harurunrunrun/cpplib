#ifndef CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_SEQUENCE_SELECTION_MAXIMUM_WEIGHT_NONOVERLAPPING_INTERVALS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_SEQUENCE_SELECTION_MAXIMUM_WEIGHT_NONOVERLAPPING_INTERVALS_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

struct WeightedInterval {
    long long begin;
    long long end;
    long long weight;
};

inline long long maximum_weight_nonoverlapping_intervals(
    std::vector<WeightedInterval> intervals
){
    for(const auto& interval: intervals){
        if(interval.begin >= interval.end || interval.weight < 0)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: invalid weighted interval "
                "(maximum_weight_nonoverlapping_intervals)."
            );
        }
    }
    const auto by_end = [](const auto& left, const auto& right){
        return left.end < right.end;
    };
    if(!std::is_sorted(intervals.begin(), intervals.end(), by_end)){
        std::sort(intervals.begin(), intervals.end(), by_end);
    }

    // Reuse the processed prefix for (end, best weight) breakpoints.
    // Both fields increase strictly, so only improvements need storing.
    std::size_t size = 0;
    long long best = 0;
    for(const auto interval: intervals){
        if(interval.weight == 0) continue;
        long long previous = best;
        if(size != 0 && intervals[size - 1].end > interval.begin){
            const auto next = std::upper_bound(
                intervals.begin(), intervals.begin() + size, interval.begin,
                [](long long begin, const WeightedInterval& entry){
                    return begin < entry.end;
                }
            );
            previous = next == intervals.begin() ? 0 : (next - 1)->weight;
        }
        if(previous > std::numeric_limits<long long>::max() - interval.weight)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: result overflow "
                "(maximum_weight_nonoverlapping_intervals)."
            );
        }
        const long long take = previous + interval.weight;
        if(take <= best) continue;
        best = take;
        if(size == 0 || intervals[size - 1].end != interval.end) ++size;
        intervals[size - 1] = {interval.begin, interval.end, best};
    }
    return best;
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_SEQUENCE_SELECTION_MAXIMUM_WEIGHT_NONOVERLAPPING_INTERVALS_HPP_INCLUDED
