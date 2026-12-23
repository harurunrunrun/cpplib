#ifndef CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_RESOURCE_SORTED_SUBSET_SUMS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_RESOURCE_SORTED_SUBSET_SUMS_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstddef>
#include <initializer_list>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

#include "bitset_knapsack.hpp"

namespace sorted_subset_sums_detail {

// Count only small weights so that a large outlier cannot inflate the histogram.
inline std::vector<int> group_weights(
    const std::vector<int>& weights, int scale, int cutoff
){
    std::vector<int> items;
    std::vector<int> freq(static_cast<std::size_t>(cutoff) + 1);
    for(int weight: weights){
        if(weight == 0) continue;
        const int w = weight / scale;
        if(w <= cutoff) ++freq[w];
        else items.push_back(w);
    }
    for(int w = 1; w <= cutoff; ++w){
        // Groups of 1, 2, 4, ... copies and the remainder cover every multiplicity.
        for(long long block = 1; freq[w]; block *= 2){
            const int take = static_cast<int>(std::min<long long>(block, freq[w]));
            items.push_back(take * w);
            freq[w] -= take;
        }
    }
    std::sort(items.begin(), items.end());
    return items;
}

// Merge each union of closed intervals with its shifted copy. An empty vector
// signals that the work budget was exhausted (a valid result always contains 0).
inline std::vector<int> by_intervals(const std::vector<int>& items, int scale, int limit){
    using Range = std::pair<int, int>;
    std::vector<Range> runs(1, {0, 0}), merged;
    std::size_t budget = 128 + limit / 16;
    for(int w: items){
        if(runs.size() == 1 && w - 1 <= runs.front().second){
            runs.front().second += w;
            continue;
        }
        if(runs.size() > budget) return {};
        budget -= runs.size();
        merged.clear();
        merged.push_back(runs.front());
        std::size_t a = 1, b = 0;
        while(b < runs.size()){
            Range next;
            if(a < runs.size() && runs[a].first <= runs[b].first + w){
                next = runs[a++];
            }else{
                next = runs[b++];
                next.first += w;
                next.second += w;
            }
            if(merged.back().second < next.first - 1) merged.push_back(next);
            else merged.back().second = std::max(merged.back().second, next.second);
        }
        runs.swap(merged);
    }
    std::size_t count = 0;
    for(auto [l, r]: runs) count += static_cast<std::size_t>(r - l) + 1;
    std::vector<int> sums(count);
    auto out = sums.begin();
    for(auto [l, r]: runs){
        for(long long s = l; s <= r; ++s) *out++ = static_cast<int>(s * scale);
    }
    return sums;
}

inline std::vector<int> by_bitset(const std::vector<int>& items, int scale, int limit){
    // Complementary subsets determine the upper half, with at most one shared sum.
    BitsetKnapsack dp(limit / 2);
    for(int w: items) dp.add(w);
    std::size_t low = 0;
    for(auto word: dp.bits) low += std::popcount(word);
    const bool middle = limit % 2 == 0 && dp.reachable(limit / 2);
    std::vector<int> sums;
    sums.reserve(2 * low - middle);
    int base = 0;
    for(auto word: dp.bits){
        for(; word; word &= word - 1){
            sums.push_back((base + std::countr_zero(word)) * scale);
        }
        base += 64;
    }
    for(std::size_t i = low - middle; i > 0; --i) sums.push_back(limit * scale - sums[i - 1]);
    return sums;
}

inline std::vector<int> by_differences(const std::vector<int>& items, int scale, int limit){
    // 0: absent, 1: reachable before this step, 2: discovered during this step.
    const int initial = items.front();
    std::vector<unsigned char> seen(static_cast<std::size_t>(limit) + 1);
    seen[0] = seen[initial] = 1;
    std::size_t count = 2;
    std::vector<int> previous{initial}, current;
    long long step = initial, prefix = initial;
    for(std::size_t i = 1; i < items.size(); ++i){
        const int w = items[i];
        prefix += w;
        current.clear();
        for(int p: previous){
            // Each new progression starts at one of these two candidates.
            for(long long x: {p + step, prefix - p}){
                while(w <= x && x <= prefix && !seen[x] && seen[x - w] == 1){
                    seen[x] = 2;
                    current.push_back(static_cast<int>(x));
                    x += step;
                }
            }
        }
        for(int x: current) seen[x] = 1;
        count += current.size();
        previous.swap(current);
        step = w;
    }
    std::vector<int> sums;
    sums.reserve(count);
    for(std::size_t s = 0; s < seen.size(); ++s){
        if(seen[s]) sums.push_back(static_cast<int>(s) * scale);
    }
    return sums;
}

}  // namespace sorted_subset_sums_detail

// All distinct attainable sums in increasing order, including the empty sum.
[[nodiscard]] inline std::vector<int> sorted_subset_sums(const std::vector<int>& weights){
    int total = 0, scale = 0, largest = 0, positive = 0;
    for(int w: weights){
        if(w < 0)[[unlikely]]{
            throw std::invalid_argument("negative weight (sorted_subset_sums)");
        }
        if(w > std::numeric_limits<int>::max() - total)[[unlikely]]{
            throw std::overflow_error("weight sum exceeds int range (sorted_subset_sums)");
        }
        if(w == 0) continue;
        total += w;
        ++positive;
        if(scale != 1 && scale != w) scale = std::gcd(scale, w);
        largest = std::max(largest, w);
    }
    if(total == 0) return {0};

    const int limit = total / scale;
    const int cutoff = std::min(largest / scale, positive);
    const auto items = sorted_subset_sums_detail::group_weights(weights, scale, cutoff);
    auto sums = sorted_subset_sums_detail::by_intervals(items, scale, limit);
    if(!sums.empty()) return sums;
    // Bound the total number of 64-bit word visits by using at most 128 shifts.
    if(items.size() <= 128) return sorted_subset_sums_detail::by_bitset(items, scale, limit);
    return sorted_subset_sums_detail::by_differences(items, scale, limit);
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_RESOURCE_SORTED_SUBSET_SUMS_HPP_INCLUDED
