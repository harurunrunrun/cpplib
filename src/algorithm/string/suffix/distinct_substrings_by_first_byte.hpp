#ifndef CPPLIB_SRC_ALGORITHM_STRING_SUFFIX_DISTINCT_SUBSTRINGS_BY_FIRST_BYTE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_SUFFIX_DISTINCT_SUBSTRINGS_BY_FIRST_BYTE_HPP_INCLUDED

#include <array>
#include <cstddef>
#include <string>

#include "suffix_array.hpp"
#include "suffix_automaton.hpp"

inline std::array<long long, 256>
distinct_substrings_by_first_byte(const std::string& text){
    (void)suffix_automaton_internal::checked_byte_suffix_automaton_state_capacity(text.size());
    std::array<long long, 256> result{};
    const auto suffixes = suffix_array(text);
    const auto lcp = lcp_array(text, suffixes);
    const int size = static_cast<int>(text.size());
    for(std::size_t rank = 0; rank < suffixes.size(); ++rank){
        const int begin = suffixes[rank];
        const int common = rank > 0 ? lcp[rank - 1] : 0;
        const auto byte = static_cast<unsigned char>(text[begin]);
        result[byte] += size - begin - common;
    }
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_SUFFIX_DISTINCT_SUBSTRINGS_BY_FIRST_BYTE_HPP_INCLUDED
