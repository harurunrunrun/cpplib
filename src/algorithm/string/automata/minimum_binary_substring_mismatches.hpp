#ifndef CPPLIB_SRC_ALGORITHM_STRING_AUTOMATA_MINIMUM_BINARY_SUBSTRING_MISMATCHES_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_AUTOMATA_MINIMUM_BINARY_SUBSTRING_MISMATCHES_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include "../../fft/transform/montgomery_ntt.hpp"

inline int minimum_binary_substring_mismatches(
    const std::string& text,
    const std::string& pattern
){
    const auto is_binary = [](const std::string& value){
        return std::all_of(value.begin(), value.end(), [](char character){
            return character == '0' || character == '1';
        });
    };
    if(!is_binary(text) || !is_binary(pattern))[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: non-binary character "
            "(minimum_binary_substring_mismatches)."
        );
    }
    if(pattern.size() > text.size())[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: pattern is longer than text "
            "(minimum_binary_substring_mismatches)."
        );
    }
    if(pattern.empty()) return 0;

    constexpr std::size_t MAX_TRANSFORM_SIZE = std::size_t{1} << 23;
    const std::size_t convolution_size = text.size() + pattern.size() - 1;
    if(convolution_size > MAX_TRANSFORM_SIZE)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: transform size is too large "
            "(minimum_binary_substring_mismatches)."
        );
    }

    const std::size_t n = text.size(), m = pattern.size();
    int answer = static_cast<int>(m);
    if(m == 1) return text.find(pattern.front()) == std::string::npos ? 1 : 0;
    if(m <= 64){
        // Keep the last m text bits and count unequal positions in one word.
        std::uint64_t target = 0, window = 0;
        for(char c: pattern) target = (target << 1) | (c - '0');
        for(std::size_t i = 0; i < m - 1; ++i) window = (window << 1) | (text[i] - '0');
        const auto mask = ~std::uint64_t{0} >> (64 - m);
        for(std::size_t i = m - 1; i < n; ++i){
            window = ((window << 1) | (text[i] - '0')) & mask;
            answer = std::min(answer, std::popcount(window ^ target));
            if(answer == 0) break;
        }
        return answer;
    }
    if(pattern.find_first_not_of(pattern.front()) == std::string::npos){
        // For a constant pattern only the count of the other bit matters.
        int mismatch = 0;
        for(std::size_t i = 0; i < m; ++i) mismatch += text[i] != pattern.front();
        answer = mismatch;
        for(std::size_t i = m; i < n && answer != 0; ++i){
            mismatch -= text[i - m] != pattern.front();
            mismatch += text[i] != pattern.front();
            answer = std::min(answer, mismatch);
        }
        return answer;
    }
    if(n - m < 64){
        for(std::size_t left = 0; left <= n - m; ++left){
            int mismatch = 0;
            for(std::size_t i = 0; i < m; ++i) mismatch += text[left + i] != pattern[i];
            answer = std::min(answer, mismatch);
            if(answer == 0) break;
        }
        return answer;
    }

    // Only coefficients m-1 through n-1 are needed. With a cyclic transform
    // of length >= n, the last coefficient n+m-2 wraps to at most m-2.
    constexpr int MOD = 998244353;
    using Ring = montgomery_ntt_internal::Residue<MOD>;
    const std::size_t size = std::bit_ceil(n);
    std::vector<Ring> a(size), b(size);
    const Ring positive(1), negative(MOD - 1);
    for(std::size_t i = 0; i < n; ++i) a[i] = text[i] == '1' ? positive : negative;
    for(std::size_t i = 0; i < m; ++i) b[m - 1 - i] = pattern[i] == '1' ? positive : negative;
    montgomery_ntt_internal::convolve<MOD, false>(a, b);
    const auto scale = montgomery_ntt_internal::inverse_transform_scale<MOD>(size);
    for(std::size_t i = m - 1; i < n; ++i){
        // Correlation is m - 2 * mismatches and its magnitude is below MOD/2.
        int correlation = static_cast<int>(a[i].scaled_value(scale));
        if(correlation > MOD / 2) correlation -= MOD;
        answer = std::min(answer, (static_cast<int>(m) - correlation) / 2);
    }
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_AUTOMATA_MINIMUM_BINARY_SUBSTRING_MISMATCHES_HPP_INCLUDED
