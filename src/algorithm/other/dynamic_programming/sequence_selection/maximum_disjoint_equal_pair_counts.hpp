#ifndef CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_SEQUENCE_SELECTION_MAXIMUM_DISJOINT_EQUAL_PAIR_COUNTS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_SEQUENCE_SELECTION_MAXIMUM_DISJOINT_EQUAL_PAIR_COUNTS_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstddef>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "../../offline_query/batch_framework/mo.hpp"

template<class T>
std::vector<int> maximum_disjoint_equal_pair_counts(
    const std::vector<T>& values,
    const std::vector<std::pair<int, int>>& ranges
){
    if(values.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: size overflow "
            "(maximum_disjoint_equal_pair_counts)."
        );
    }

    const int n = static_cast<int>(values.size());
    if(ranges.empty()) return {};
    Mo mo(n);
    for(const auto& [left, right]: ranges) mo.add_query(left, right);
    std::vector<int> result(ranges.size());
    if(n < 2) return result;

    std::vector<int> compressed(values.size());
    int kinds = 0;
    if constexpr(std::is_integral_v<T> && !std::is_same_v<T, bool>){
        const auto [lo, hi] = std::minmax_element(values.begin(), values.end());
        using U = std::make_unsigned_t<T>;
        const auto offset = [&](T value){
            return static_cast<U>(static_cast<U>(value) - static_cast<U>(*lo));
        };
        if(offset(*hi) < values.size()){
            std::vector<int> rank(static_cast<std::size_t>(offset(*hi)) + 1, -1);
            for(int i = 0; i < n; ++i){
                int& id = rank[offset(values[i])];
                if(id == -1) id = kinds++;
                compressed[i] = id;
            }
        }
    }
    if(kinds == 0){
        // Sort indices once instead of looking up every value by binary search.
        std::vector<int> order(values.size());
        std::iota(order.begin(), order.end(), 0);
        std::sort(order.begin(), order.end(), [&](int a, int b){ return values[a] < values[b]; });
        for(int i = 0; i < n; ++i){
            if(i == 0 || !(values[order[i]] == values[order[i - 1]])) ++kinds;
            compressed[order[i]] = kinds - 1;
        }
    }
    if(kinds == n) return result;
    if(kinds <= 64){
        // Each odd frequency leaves exactly one element unpaired.
        std::vector<unsigned long long> prefix(values.size() + 1);
        for(int i = 0; i < n; ++i){
            prefix[i + 1] = prefix[i] ^ (1ULL << compressed[i]);
        }
        for(std::size_t i = 0; i < ranges.size(); ++i){
            const auto [left, right] = ranges[i];
            const int odd = std::popcount(prefix[right] ^ prefix[left]);
            result[i] = (right - left - odd) / 2;
        }
        return result;
    }

    std::vector<unsigned char> parity(kinds);
    int pair_count = 0;
    const auto add = [&](int index){
        auto& odd = parity[compressed[index]];
        pair_count += odd;
        odd ^= 1;
    };
    const auto erase = [&](int index){
        auto& odd = parity[compressed[index]];
        odd ^= 1;
        pair_count -= odd;
    };
    mo.solve(add, erase, [&](int query_index){
        result[static_cast<std::size_t>(query_index)] = pair_count;
    });
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_SEQUENCE_SELECTION_MAXIMUM_DISJOINT_EQUAL_PAIR_COUNTS_HPP_INCLUDED
