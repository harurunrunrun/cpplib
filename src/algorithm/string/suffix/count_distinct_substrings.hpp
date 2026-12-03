#ifndef CPPLIB_SRC_ALGORITHM_STRING_SUFFIX_COUNT_DISTINCT_SUBSTRINGS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_SUFFIX_COUNT_DISTINCT_SUBSTRINGS_HPP_INCLUDED

#include <string>

#include "suffix_array.hpp"
#include "suffix_automaton.hpp"

template<class Sequence>
long long count_distinct_substrings(const Sequence& sequence){
    const std::vector<int> sa = suffix_array(sequence);
    const std::vector<int> lcp = lcp_array(sequence, sa);
    const long long size = static_cast<long long>(sequence.size());
    long long result = size * (size + 1) / 2;
    for(int common_prefix_length: lcp){
        result -= common_prefix_length;
    }
    return result;
}

inline long long count_distinct_substrings(const std::string& sequence){
    // Preserve the byte-string overload's established input limit.
    (void)suffix_automaton_internal::checked_byte_suffix_automaton_state_capacity(sequence.size());
    return count_distinct_substrings<std::string>(sequence);
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_SUFFIX_COUNT_DISTINCT_SUBSTRINGS_HPP_INCLUDED
