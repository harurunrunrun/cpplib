#ifndef CPPLIB_SRC_ALGORITHM_STRING_PALINDROME_COUNT_PALINDROMIC_SUBSTRINGS_OF_LENGTH_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_PALINDROME_COUNT_PALINDROMIC_SUBSTRINGS_OF_LENGTH_HPP_INCLUDED

#include <string>

#include "manacher.hpp"

inline long long count_palindromic_substrings_of_length(
    const std::string& text,
    int length
){
    const int size = static_cast<int>(text.size());
    if(length <= 0 || size < length) return 0;
    if(length == 1) return size;

    const int windows = size - length + 1;
    const int pairs = length / 2;
    const char* left = text.data();
    const char* right = left + (length - 1);
    int count = 0;
    if(pairs == 1){
        for(int i = 0; i < windows; ++i) count += left[i] == right[i];
        return count;
    }
    if(pairs == 2){
        for(int i = 0; i < windows; ++i){
            count += (left[i] == right[i]) & (left[i + 1] == right[i - 1]);
        }
        return count;
    }
    // With at most four windows, checking each half directly is still linear.
    if(windows <= 4){
        for(int i = 0; i < windows; ++i){
            int j = 0;
            while(j < pairs && left[i + j] == right[i - j]) ++j;
            count += j == pairs;
        }
        return count;
    }
    // A string of period two has palindromes at every odd length.
    // Even lengths work only when both alternating characters are equal.
    if(text.compare(0, size - 2, text, 2, size - 2) == 0){
        return (length % 2 != 0 || text[0] == text[1]) ? windows : 0;
    }

    // Only centers of complete windows can contribute.
    const auto radii = length % 2 ? manacher_odd(text) : manacher_even(text);
    const int required = length - pairs;
    for(int i = 0; i < windows; ++i){
        count += radii[i + pairs] >= required;
    }
    return count;
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_PALINDROME_COUNT_PALINDROMIC_SUBSTRINGS_OF_LENGTH_HPP_INCLUDED
