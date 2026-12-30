#ifndef CPPLIB_SRC_ALGORITHM_OTHER_SEQUENCE_LONGEST_DECREASING_SUBSEQUENCE_WITH_PIVOT_RESET_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_SEQUENCE_LONGEST_DECREASING_SUBSEQUENCE_WITH_PIVOT_RESET_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <functional>
#include <limits>
#include <stdexcept>
#include <vector>

inline int longest_decreasing_subsequence_with_pivot_reset(
    const std::vector<int>& values,
    int pivot_index
){
    if(values.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))[[unlikely]]{
        throw std::length_error(
            "library assertion fault: sequence is too long "
            "(longest_decreasing_subsequence_with_pivot_reset)."
        );
    }
    const int n = static_cast<int>(values.size());
    if(pivot_index < 0 || pivot_index >= n)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: pivot_index is out of range "
            "(longest_decreasing_subsequence_with_pivot_reset)."
        );
    }
    // tails[len - 1] is the largest possible last value for length len.
    std::vector<int> tails;
    tails.reserve(values.size());
    int reset_length = 0;
    for(int index = 0; index < n; ++index){
        const int value = values[static_cast<std::size_t>(index)];
        // After the pivot, any value can extend the sequence ending there.
        // Longer sequences still compete under the usual strict ordering.
        const auto it = std::lower_bound(
            tails.begin() + reset_length, tails.end(), value, std::greater<int>{}
        );
        if(index == pivot_index) reset_length = static_cast<int>(it - tails.begin()) + 1;
        if(it == tails.end()) tails.push_back(value);
        else *it = value;
    }
    return static_cast<int>(tails.size());
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_SEQUENCE_LONGEST_DECREASING_SUBSEQUENCE_WITH_PIVOT_RESET_HPP_INCLUDED
