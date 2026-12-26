#ifndef CPPLIB_SRC_ALGORITHM_MATH_COMBINATORICS_BIT_POPULATION_COUNT_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_COMBINATORICS_BIT_POPULATION_COUNT_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <stdexcept>

namespace math{

using WideBitCount = unsigned __int128;

constexpr WideBitCount count_bit_ones_inclusive(
    std::uint64_t maximum,
    unsigned bit
){
    if(bit >= 64)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: bit out of range (count_bit_ones_inclusive)."
        );
    }
    const std::uint64_t mask = std::uint64_t{1} << bit;
    // Each complete cycle contributes half its length. Strip the
    // incomplete cycle after halving to avoid a shift by 64 at bit 63.
    const std::uint64_t complete = (maximum >> 1) & ~(mask - 1);
    const std::uint64_t tail = (maximum & mask) ? (maximum & (mask - 1)) + 1 : 0;
    return complete + tail;
}

constexpr WideBitCount count_bit_ones_half_open(
    std::uint64_t right,
    unsigned bit
){
    if(bit >= 64)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: bit out of range (count_bit_ones_half_open)."
        );
    }
    if(right == 0) return 0;
    return count_bit_ones_inclusive(right - 1, bit);
}

constexpr std::array<WideBitCount, 64> bit_one_counts_inclusive(
    std::uint64_t maximum
){
    std::array<WideBitCount, 64> result{};
    for(unsigned bit = 0; bit < 64; ++bit){
        result[bit] = count_bit_ones_inclusive(maximum, bit);
    }
    return result;
}

constexpr std::array<WideBitCount, 64> bit_one_counts_half_open(
    std::uint64_t right
){
    std::array<WideBitCount, 64> result{};
    for(unsigned bit = 0; bit < 64; ++bit){
        result[bit] = count_bit_ones_half_open(right, bit);
    }
    return result;
}

constexpr WideBitCount total_set_bits_inclusive(std::uint64_t maximum){
    WideBitCount result = 0;
    while(maximum != 0){
        const unsigned bit = std::bit_width(maximum) - 1;
        const std::uint64_t high = std::uint64_t{1} << bit;
        // Below high, each lower bit is set in half of the numbers.
        result += static_cast<WideBitCount>(bit) * (high >> 1);
        maximum -= high;
        // From high onward the leading bit is set, leaving [0, maximum].
        result += maximum + 1;
    }
    return result;
}

constexpr WideBitCount total_set_bits_half_open(std::uint64_t right){
    return right == 0 ? 0 : total_set_bits_inclusive(right - 1);
}

} // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_COMBINATORICS_BIT_POPULATION_COUNT_HPP_INCLUDED
