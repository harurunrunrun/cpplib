#ifndef CPPLIB_SRC_ALGORITHM_STRING_SUFFIX_MAXIMUM_SUBSTRING_OCCURRENCES_BY_LENGTH_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_SUFFIX_MAXIMUM_SUBSTRING_OCCURRENCES_BY_LENGTH_HPP_INCLUDED

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "suffix_array.hpp"

template<int MAX_LENGTH = -1, int ALPHABET = 26, char OFFSET = 'a'>
std::vector<long long> maximum_substring_occurrences_by_length(
    std::string_view text
){
    static_assert(MAX_LENGTH >= -1);
    static_assert(MAX_LENGTH == -1 || MAX_LENGTH <= (std::numeric_limits<int>::max() - 1) / 2);
    static_assert(ALPHABET > 0);
    if(text.size() > static_cast<std::size_t>(MAX_LENGTH)
       || text.size() > static_cast<std::size_t>((std::numeric_limits<int>::max() - 1) / 2))[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: capacity exceeded "
            "(maximum_substring_occurrences_by_length)."
        );
    }

    for(char character: text){
        const int id = character - OFFSET;
        if(id < 0 || ALPHABET <= id)[[unlikely]]{
            throw std::runtime_error("library assertion fault: character is out of alphabet.");
        }
    }
    if(text.empty()) return {};

    const auto lcp = lcp_array(text, suffix_array(std::string(text)));
    const int gaps = static_cast<int>(lcp.size());
    std::vector<long long> result(text.size(), 1);
    std::vector<int> stack;
    stack.reserve(lcp.size());
    for(int right = 0; right <= gaps; ++right){
        const int next = right == gaps ? 0 : lcp[right];
        while(!stack.empty() && lcp[stack.back()] > next){
            const int length = lcp[stack.back()];
            stack.pop_back();
            const int previous = stack.empty() ? -1 : stack.back();
            // A range of adjacent LCP entries covers one more suffix than it has entries.
            result[length - 1] = std::max(result[length - 1], static_cast<long long>(right - previous));
        }
        if(right < gaps) stack.push_back(right);
    }
    for(int length = gaps; length > 0; --length){
        result[length - 1] = std::max(result[length - 1], result[length]);
    }
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_SUFFIX_MAXIMUM_SUBSTRING_OCCURRENCES_BY_LENGTH_HPP_INCLUDED
