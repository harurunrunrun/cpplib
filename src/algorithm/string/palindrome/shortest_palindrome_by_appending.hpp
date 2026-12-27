#ifndef CPPLIB_SRC_ALGORITHM_STRING_PALINDROME_SHORTEST_PALINDROME_BY_APPENDING_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_PALINDROME_SHORTEST_PALINDROME_BY_APPENDING_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

inline std::string shortest_palindrome_by_appending(std::string_view text){
    const auto n = text.size();
    if(n < 2 || std::equal(text.begin(), text.begin() + n / 2, text.rbegin())){
        return std::string(text);
    }

    // Match the reversed text without building a reversed copy.
    const auto pattern = text.rbegin();
    std::vector<std::size_t> prefix(n / 2);
    const auto advance = [&](std::size_t matched, char c){
        while(matched > 0 && pattern[matched] != c) matched = prefix[matched - 1];
        return matched + (pattern[matched] == c);
    };
    for(std::size_t i = 1; i < prefix.size(); ++i){
        prefix[i] = advance(prefix[i - 1], pattern[i]);
    }

    // The earliest remaining suffix starts at read - matched. Once its
    // matching ends meet (or leave a single center), it is a palindrome.
    std::size_t read = 0, matched = 0;
    while(n - read > matched + 1){
        matched = advance(matched, text[read++]);
    }
    const auto extra = read - matched;
    std::string result;
    result.reserve(n + extra);
    result.append(text);
    result.append(text.substr(0, extra));
    std::reverse(result.begin() + n, result.end());
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_PALINDROME_SHORTEST_PALINDROME_BY_APPENDING_HPP_INCLUDED
