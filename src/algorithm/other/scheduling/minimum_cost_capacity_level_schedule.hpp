#ifndef CPPLIB_SRC_ALGORITHM_OTHER_SCHEDULING_MINIMUM_COST_CAPACITY_LEVEL_SCHEDULE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_SCHEDULING_MINIMUM_COST_CAPACITY_LEVEL_SCHEDULE_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

inline long long minimum_cost_capacity_level_schedule(
    const std::vector<int>& minimum_required_levels,
    long long increase_cost_per_unit,
    long long level_cost_per_period,
    long long decrease_cost_per_unit
){
    if(increase_cost_per_unit < 0 ||
       level_cost_per_period < 0 ||
       decrease_cost_per_unit < 0)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: costs must be nonnegative "
            "(minimum_cost_capacity_level_schedule)."
        );
    }

    for(const int required_level: minimum_required_levels){
        if(required_level < 0)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: required levels must be nonnegative "
                "(minimum_cost_capacity_level_schedule)."
            );
        }
    }

    // Treat each unit of capacity independently. A drop leaves a band of
    // idle units; a later rise needs the lowest (most recently idle) ones first.
    struct IdleBand{
        int upper;
        std::size_t since;
    };
    std::vector<IdleBand> idle;
    using Wide = __int128_t;
    const Wide restart = static_cast<Wide>(decrease_cost_per_unit) + increase_cost_per_unit;
    const Wide upkeep = level_cost_per_period;
    Wide answer = 0;
    int level = 0;
    for(std::size_t period = 0; period < minimum_required_levels.size(); ++period){
        const int required = minimum_required_levels[period];
        answer += upkeep * required;
        if(required < level) idle.push_back({level, period});
        while(level < required && !idle.empty()){
            const auto [upper, since] = idle.back();
            const int top = std::min(required, upper);
            answer += (top - level) * std::min(restart, upkeep * (period - since));
            level = top;
            if(top == upper) idle.pop_back();
        }
        if(level < required){
            // These units have never been needed before.
            answer += static_cast<Wide>(required - level) * increase_cost_per_unit;
        }
        level = required;
        if(answer > std::numeric_limits<long long>::max()) break;
    }

    // After the last use there is no need to pay for another increase.
    while(!idle.empty() && answer <= std::numeric_limits<long long>::max()){
        const auto [upper, since] = idle.back();
        idle.pop_back();
        const Wide holding = upkeep * (minimum_required_levels.size() - since);
        answer += (upper - level) * std::min<Wide>(decrease_cost_per_unit, holding);
        level = upper;
    }
    if(answer > std::numeric_limits<long long>::max())[[unlikely]]{
        throw std::overflow_error(
            "library assertion fault: result overflow "
            "(minimum_cost_capacity_level_schedule)."
        );
    }
    return static_cast<long long>(answer);
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_SCHEDULING_MINIMUM_COST_CAPACITY_LEVEL_SCHEDULE_HPP_INCLUDED
