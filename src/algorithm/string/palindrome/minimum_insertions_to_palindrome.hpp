#ifndef CPPLIB_SRC_ALGORITHM_STRING_PALINDROME_MINIMUM_INSERTIONS_TO_PALINDROME_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_PALINDROME_MINIMUM_INSERTIONS_TO_PALINDROME_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "../sequence/longest_common_subsequence.hpp"

inline std::size_t minimum_insertions_to_palindrome_bytes(
    std::string_view sequence
){
    while(sequence.size() >= 2 && sequence.front() == sequence.back()){
        sequence.remove_prefix(1);
        sequence.remove_suffix(1);
    }
    const std::size_t n = sequence.size();
    if(n <= 1) return 0;
    using Word = std::uint64_t;
    if(n <= 64){
        std::array<Word, 256> matches{};
        for(std::size_t i = 0; i < n; ++i){
            matches[static_cast<unsigned char>(sequence[i])] |= Word{1} << i;
        }
        Word row = 0;
        for(std::size_t i = n; i > 0; --i){
            const Word x = row | matches[static_cast<unsigned char>(sequence[i - 1])];
            row = x & ~(x - ((row << 1) | 1));
        }
        return n - std::popcount(row);
    }

    const std::size_t words = (n - 1) / 64 + 1;
    const auto matches = longest_common_subsequence_detail::match_masks(sequence, words);
    // A zero bit marks a column where the LCS length increases.
    std::vector<Word> row(words, ~Word{0});
    std::size_t pairs = 0, best = 0;
    for(std::size_t i = n; i-- > 0;){
        // Later splits have at most i pairs and one central character.
        if(i < best / 2) break;
        // Match the prefix before i against the reversed suffix after i.
        // Removing column i leaves room for an optional central character.
        const std::size_t last = i / 64;
        const Word center = Word{1} << (i % 64);
        pairs -= (row[last] & center) == 0;
        best = std::max(best, 2 * pairs + 1);

        const auto symbol = static_cast<unsigned char>(sequence[i]);
        const Word* mask = matches.data() + symbol * words;
        // Adding matches propagates each new match to the next zero bit.
        // A carry into column i means the shorter prefix gained one pair.
        Word carry = 0;
        for(std::size_t j = 0; j < last; ++j){
            const Word old = row[j];
            const Word hits = old & mask[j];
            const Word sum = old + hits;
            const Word next = sum + carry;
            carry = (sum < old) | (next < sum);
            row[j] = next | (old ^ hits);
        }
        const Word old = row[last];
        const Word hits = old & mask[last];
        const Word next = old + hits + carry;
        row[last] = next | (old ^ hits);
        // Column i matches itself, so old and hits have the same bit
        // there and the sum bit is exactly the incoming carry.
        pairs += (next & center) != 0;
        best = std::max(best, 2 * pairs);
    }
    return n - best;
}

inline int minimum_insertions_to_palindrome(std::string_view sequence){
    if(sequence.size() > static_cast<std::size_t>(
        std::numeric_limits<int>::max()
    ))[[unlikely]]{
        throw std::length_error(
            "minimum_insertions_to_palindrome result does not fit in int"
        );
    }
    return static_cast<int>(minimum_insertions_to_palindrome_bytes(sequence));
}

inline int minimum_insertions_to_palindrome(const std::string& sequence){
    return minimum_insertions_to_palindrome(std::string_view(sequence));
}

template<class Sequence>
int minimum_insertions_to_palindrome(const Sequence& sequence){
    Sequence reversed = sequence;
    std::reverse(reversed.begin(), reversed.end());
    return static_cast<int>(sequence.size())
        - longest_common_subsequence_length(sequence, reversed);
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_PALINDROME_MINIMUM_INSERTIONS_TO_PALINDROME_HPP_INCLUDED
