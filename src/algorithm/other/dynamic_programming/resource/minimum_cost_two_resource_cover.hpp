#ifndef CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_RESOURCE_MINIMUM_COST_TWO_RESOURCE_COVER_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_RESOURCE_MINIMUM_COST_TWO_RESOURCE_COVER_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

struct TwoResourceItem {
    int first_resource;
    int second_resource;
    long long cost;
};

inline long long minimum_cost_two_resource_cover(
    int required_first,
    int required_second,
    const std::vector<TwoResourceItem>& items
){
    if(required_first < 0 || required_second < 0)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: negative resource requirement "
            "(minimum_cost_two_resource_cover)."
        );
    }
    const std::size_t height = static_cast<std::size_t>(required_first) + 1;
    const std::size_t width = static_cast<std::size_t>(required_second) + 1;
    if(height > std::numeric_limits<std::size_t>::max() / width)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: state space is too large "
            "(minimum_cost_two_resource_cover)."
        );
    }
    constexpr __int128 infinity = static_cast<__int128>(1) << 126;
    std::vector<__int128> dp(height * width, infinity);
    dp[0] = 0;
    std::size_t max_first = 0, max_second = 0;
    for(const auto& item: items){
        if(item.first_resource < 0 || item.second_resource < 0 ||
           item.cost < 0)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: negative item value "
                "(minimum_cost_two_resource_cover)."
            );
        }
        if(item.cost >= dp.back()) continue;
        const auto a = static_cast<std::size_t>(item.first_resource);
        const auto b = static_cast<std::size_t>(item.second_resource);
        if(a == 0 && b == 0) continue;
        if(a >= height - 1 && b >= width - 1){
            // Adding other items cannot improve on this item alone.
            dp.back() = item.cost;
            continue;
        }
        // Each destination is at or after its source. Visiting sources
        // backwards prevents a second use of the same item, even at the caps.
        for(std::size_t first = max_first + 1; first-- > 0;){
            const auto source = first * width;
            const auto dest = std::min(height - 1, first + a) * width;
            for(std::size_t second = max_second + 1; second-- > 0;){
                const auto current = dp[source + second];
                if(current == infinity) continue;
                auto& result = dp[dest + std::min(width - 1, second + b)];
                result = std::min(result, current + item.cost);
            }
        }
        max_first = std::min(height - 1, max_first + a);
        max_second = std::min(width - 1, max_second + b);
    }
    const __int128 answer = dp.back();
    if(answer == infinity) return -1;
    if(answer > std::numeric_limits<long long>::max())[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: result overflow "
            "(minimum_cost_two_resource_cover)."
        );
    }
    return static_cast<long long>(answer);
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_RESOURCE_MINIMUM_COST_TWO_RESOURCE_COVER_HPP_INCLUDED
