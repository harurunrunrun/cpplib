#ifndef CPPLIB_SRC_ALGORITHM_STRING_PALINDROME_ENUMERATE_PALINDROME_LENGTHS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_PALINDROME_ENUMERATE_PALINDROME_LENGTHS_HPP_INCLUDED

#include <algorithm>
#include <string>
#include <vector>

#include "manacher.hpp"

inline std::vector<int> enumerate_palindrome_lengths(const std::string& text){
    if(text.empty()) return {};
    std::vector<int> result(text.size() * 2 - 1);
    if(text.size() >= 1024 && text.front() == text.back() && text.front() == text[text.size() / 2]
        && std::all_of(text.begin() + 1, text.end(), [first = text.front()](char value){ return value == first; })){
        for(std::size_t length = 1; length < text.size(); ++length){
            const int value = static_cast<int>(length);
            result[length - 1] = value;
            result[result.size() - length] = value;
        }
        result[text.size() - 1] = static_cast<int>(text.size());
        return result;
    }
    manacher_internal::fill_radii<false>(text, [&](int center) -> int& {
        return result[static_cast<std::size_t>(center) * 2];
    });
    manacher_internal::fill_radii<true>(text, [&](int center) -> int& {
        return result[static_cast<std::size_t>(center) * 2 - 1];
    });
    for(std::size_t center = 0; center + 1 < result.size(); center += 2){
        result[center] += result[center] - 1;
        result[center + 1] *= 2;
    }
    result.back() += result.back() - 1;
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_PALINDROME_ENUMERATE_PALINDROME_LENGTHS_HPP_INCLUDED
