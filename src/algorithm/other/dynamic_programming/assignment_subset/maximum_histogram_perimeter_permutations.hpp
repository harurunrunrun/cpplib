#ifndef CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_ASSIGNMENT_SUBSET_MAXIMUM_HISTOGRAM_PERIMETER_PERMUTATIONS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_ASSIGNMENT_SUBSET_MAXIMUM_HISTOGRAM_PERIMETER_PERMUTATIONS_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <stdexcept>
#include <vector>

struct HistogramPerimeterPermutations {
    long long maximum_perimeter;
    unsigned long long permutation_count;
};

inline HistogramPerimeterPermutations maximum_histogram_perimeter_permutations(
    const std::vector<int>& heights
){
    if(heights.empty()) return {0, 1};
    if(heights.size() >= 31)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: too many bars "
            "(maximum_histogram_perimeter_permutations)."
        );
    }
    const int n = static_cast<int>(heights.size());
    // Check duplicates only before the first invalid height, as in input order.
    std::array<int, 30> sorted;
    auto end = sorted.begin();
    for(int height: heights){
        if(height <= 0) break;
        *end++ = height;
    }
    std::sort(sorted.begin(), end);
    if(std::adjacent_find(sorted.begin(), end) != end)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: duplicate height "
            "(maximum_histogram_perimeter_permutations)."
        );
    }
    if(end - sorted.begin() != n)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: nonpositive height "
            "(maximum_histogram_perimeter_permutations)."
        );
    }

    // Alternate the k tallest bars with the k-1 shortest, starting and
    // ending on a peak. For even n, the remaining bar fits in any gap.
    const int k = (n + 1) / 2;
    long long vertical_half = 0;
    unsigned long long count = 1;
    for(int i = 0; i < k; ++i){
        vertical_half += sorted[n - 1 - i];
        count *= i + 1;
    }
    for(int i = 0; i < k - 1; ++i){
        vertical_half -= sorted[i];
        count *= i + 1;
    }
    if(n % 2 == 0) count *= n;
    return {2 * (vertical_half + n), count};
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_ASSIGNMENT_SUBSET_MAXIMUM_HISTOGRAM_PERIMETER_PERMUTATIONS_HPP_INCLUDED
