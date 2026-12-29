#ifndef CPPLIB_SRC_ALGORITHM_STRING_PALINDROME_COUNT_PALINDROMIC_SUBSTRINGS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_PALINDROME_COUNT_PALINDROMIC_SUBSTRINGS_HPP_INCLUDED

#include <algorithm>
#include <string>
#include <vector>

inline long long count_palindromic_substrings(const std::string& text){
    long long result = 0;
    const int size = static_cast<int>(text.size());
    // In a nonconstant period-two string exactly the odd lengths qualify.
    if(size >= 4 && text[0] == text[2] && text[1] == text[3]
        && std::equal(text.begin() + 2, text.end(), text.begin())){
        const long long n = size;
        if(text[0] == text[1]) return n * (n + 1) / 2;
        return (n / 2 + 1) * ((n + 1) / 2);
    }
    // radii[i] stores the expansion beyond the maximal equal-character
    // run starting at i. [left, right) is the farthest palindrome so far.
    std::vector<int> radii(size);
    int left = 0, right = 0;
    for(int i = 0; i < size; ){
        int end = i + 1;
        while(end < size && text[end] == text[i]) ++end;
        // Palindromes entirely inside this run have arbitrary endpoints.
        // Every longer palindrome centered in the run must cover it symmetrically.
        const long long length = end - i;
        result += length * (length + 1) / 2;
        int extra = 0;
        if(end < right){
            // The reflected run is strictly inside [left, right), so both
            // its boundaries are known and its radius has already been stored.
            const int mirror = left + (right - end);
            extra = std::min(radii[mirror], right - end);
        }
        const int limit = std::min(i, size - end);
        while(extra < limit && text[i - 1 - extra] == text[end + extra]) ++extra;
        result += extra;
        radii[i] = extra;
        if(right < end + extra){
            left = i - extra;
            right = end + extra;
        }
        i = end;
    }
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_PALINDROME_COUNT_PALINDROMIC_SUBSTRINGS_HPP_INCLUDED
