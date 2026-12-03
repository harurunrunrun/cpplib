#ifndef CPPLIB_SRC_ALGORITHM_STRING_SUFFIX_LONGEST_COMMON_SUBSTRING_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_SUFFIX_LONGEST_COMMON_SUBSTRING_HPP_INCLUDED

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>

#include "suffix_automaton.hpp"

struct LongestCommonSubstringResult{
    int first_pos;
    int second_pos;
    int length;
};

namespace longest_common_substring_internal{

template<bool Swapped>
LongestCommonSubstringResult scan(const std::string& source, const std::string& text){
    using suffix_automaton_internal::ByteSuffixAutomaton;
    const ByteSuffixAutomaton automaton(source);
    LongestCommonSubstringResult best{0, 0, 0};
    int state = 0;
    int matched = 0;
    for(int position = 0; position < static_cast<int>(text.size()); ++position){
        const unsigned char byte =
            static_cast<unsigned char>(text[static_cast<std::size_t>(position)]);
        int next = automaton.next(state, byte);
        while(state != 0 && next == -1){
            state = automaton[state].link;
            matched = automaton[state].length;
            next = automaton.next(state, byte);
        }
        if(next == -1){
            state = 0;
            matched = 0;
            continue;
        }
        state = next;
        ++matched;
        if(best.length < matched || (Swapped && matched == best.length)){
            const int source_pos = automaton[state].first_end - matched + 1;
            const int text_pos = position - matched + 1;
            if constexpr(!Swapped) best = {source_pos, text_pos, matched};
            else if(best.length < matched || source_pos < best.second_pos){
                best = {text_pos, source_pos, matched};
            }
            if(matched == static_cast<int>(source.size())) break;
        }
    }
    return best;
}

} // namespace longest_common_substring_internal

inline LongestCommonSubstringResult longest_common_substring(const std::string& a, const std::string& b){
    if(a.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
       b.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())){
        throw std::length_error("library assertion fault: input string is too long.");
    }
    (void)suffix_automaton_internal::checked_byte_suffix_automaton_state_capacity(a.size());
    if(a.empty() || b.empty()) return {0, 0, 0};
    if(a == b) return {0, 0, static_cast<int>(a.size())};

    if(b.size() < a.size()) return longest_common_substring_internal::scan<true>(b, a);
    return longest_common_substring_internal::scan<false>(a, b);
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_SUFFIX_LONGEST_COMMON_SUBSTRING_HPP_INCLUDED
