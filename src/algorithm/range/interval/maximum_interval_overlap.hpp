#ifndef CPPLIB_SRC_ALGORITHM_RANGE_INTERVAL_MAXIMUM_INTERVAL_OVERLAP_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_RANGE_INTERVAL_MAXIMUM_INTERVAL_OVERLAP_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

enum class IntervalEndpointPolicy{
    half_open,
    closed,
};

template<class T>
int maximum_interval_overlap(
    const std::vector<std::pair<T, T>>& intervals,
    IntervalEndpointPolicy endpoint_policy = IntervalEndpointPolicy::half_open
){
    if(
        endpoint_policy != IntervalEndpointPolicy::half_open &&
        endpoint_policy != IntervalEndpointPolicy::closed
    )[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: invalid endpoint policy (maximum_interval_overlap)."
        );
    }

    const bool half_open = endpoint_policy == IntervalEndpointPolicy::half_open;
    struct Endpoint{ T value; };
    std::vector<Endpoint> starts, ends;
    auto first = intervals.begin();
    if(half_open){
        while(first != intervals.end() && !(first->first < first->second)
              && !(first->second < first->first)) ++first;
    }
    if(first == intervals.end()) return 0;
    const auto count = static_cast<std::size_t>(intervals.end() - first);
    starts.reserve(count);
    ends.reserve(count);
    for(; first != intervals.end(); ++first){
        const auto& [left, right] = *first;
        if(right < left)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (maximum_interval_overlap)."
            );
        }
        if(half_open && !(left < right)){
            continue;
        }
        starts.push_back({left});
        ends.push_back({right});
    }

    const auto less = [](const Endpoint& a, const Endpoint& b){
        return a.value < b.value;
    };
    const auto sort_if_needed = [&](auto& endpoints){
        if(!std::is_sorted(endpoints.begin(), endpoints.end(), less)){
            std::sort(endpoints.begin(), endpoints.end(), less);
        }
    };
    sort_if_needed(starts);
    sort_if_needed(ends);
    // Reuse the earliest finish if possible. Otherwise every slot
    // is occupied at this start, so the maximum increases by one.
    std::size_t reused = 0;
    for(const auto& start: starts){
        if(half_open ? !less(start, ends[reused]) : less(ends[reused], start)){
            ++reused;
        }
    }
    return static_cast<int>(starts.size() - reused);
}

#endif  // CPPLIB_SRC_ALGORITHM_RANGE_INTERVAL_MAXIMUM_INTERVAL_OVERLAP_HPP_INCLUDED
