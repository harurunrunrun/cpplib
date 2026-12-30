#ifndef CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_ASSIGNMENT_SUBSET_MINIMUM_ORDERED_PAIR_ASSIGNMENT_COST_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_ASSIGNMENT_SUBSET_MINIMUM_ORDERED_PAIR_ASSIGNMENT_COST_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <functional>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

struct OrderedPairAssignmentCosts {
    long long opening_cost;
    long long closing_cost;
};

inline long long minimum_ordered_pair_assignment_cost(
    const std::vector<OrderedPairAssignmentCosts>& ordered_costs
){
    if(ordered_costs.size() % 2 != 0)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: item count must be even "
            "(minimum_ordered_pair_assignment_cost)."
        );
    }
    if(ordered_costs.size() >
       static_cast<std::size_t>(std::numeric_limits<int>::max()))[[unlikely]]{
        throw std::length_error(
            "library assertion fault: item sequence is too long "
            "(minimum_ordered_pair_assignment_cost)."
        );
    }

    using Wide = __int128_t;
    if(ordered_costs.empty()) return 0;
    const auto delta = [](const OrderedPairAssignmentCosts& costs){
        return static_cast<Wide>(costs.opening_cost) - costs.closing_cost;
    };
    // The first item opens and the last closes. In a nondecreasing
    // prefix of 2k interior deltas, greedy takes exactly the first k.
    Wide result = static_cast<Wide>(ordered_costs.front().opening_cost)
                + ordered_costs.back().closing_cost;
    const std::size_t end = ordered_costs.size() - 1;
    std::size_t sorted = 1;
    while(sorted < end && (sorted == 1 ||
          delta(ordered_costs[sorted - 1]) <= delta(ordered_costs[sorted]))) ++sorted;
    const std::size_t taken = (sorted - 1) / 2;
    for(std::size_t i = 1; i <= taken; ++i){
        result += static_cast<Wide>(ordered_costs[i].opening_cost)
                + ordered_costs[i + taken].closing_cost;
    }
    const std::size_t start = 2 * taken + 1;
    const auto finish = [&]<class Delta>(){
        std::vector<Delta> pending;
        pending.reserve(ordered_costs.size() / 2 - 1);
        // The remaining sorted deltas already form a min-heap.
        for(std::size_t i = taken + 1; i < start; ++i){
            pending.push_back(static_cast<Delta>(delta(ordered_costs[i])));
        }
        const auto greater = std::greater<Delta>{};
        for(std::size_t i = start; i < end; i += 2){
            const auto& a = ordered_costs[i];
            const auto& b = ordered_costs[i + 1];
            result += static_cast<Wide>(a.closing_cost) + b.closing_cost;
            Delta small = static_cast<Delta>(delta(a)), large = static_cast<Delta>(delta(b));
            if(large < small) std::swap(small, large);
            if(!pending.empty() && pending.front() < small){
                std::pop_heap(pending.begin(), pending.end(), greater);
                std::swap(small, pending.back());
                std::push_heap(pending.begin(), pending.end(), greater);
            }
            result += small;
            pending.push_back(large);
            std::push_heap(pending.begin(), pending.end(), greater);
        }
    };
    if(start < end){
        // Narrow only the heap keys, never the cost arithmetic.
        const bool fits = std::all_of(ordered_costs.begin() + taken + 1, ordered_costs.begin() + end,
            [&](const auto& costs){
                const Wide key = delta(costs);
                return std::numeric_limits<long long>::min() <= key &&
                       key <= std::numeric_limits<long long>::max();
            });
        if(fits) finish.template operator()<long long>();
        else finish.template operator()<Wide>();
    }

    if(result < std::numeric_limits<long long>::min() ||
       result > std::numeric_limits<long long>::max())[[unlikely]]{
        throw std::overflow_error(
            "library assertion fault: result overflow "
            "(minimum_ordered_pair_assignment_cost)."
        );
    }
    return static_cast<long long>(result);
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_ASSIGNMENT_SUBSET_MINIMUM_ORDERED_PAIR_ASSIGNMENT_COST_HPP_INCLUDED
