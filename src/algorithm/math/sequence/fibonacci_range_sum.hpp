#ifndef CPPLIB_SRC_ALGORITHM_MATH_SEQUENCE_FIBONACCI_RANGE_SUM_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_SEQUENCE_FIBONACCI_RANGE_SUM_HPP_INCLUDED

#include <bit>
#include <cstdint>
#include <stdexcept>
#include <utility>

namespace math{

namespace fibonacci_range_sum_internal{

using Pair = std::pair<std::uint64_t, std::uint64_t>;

// Read the index from the most significant bit, starting at a known prefix.
template<class Wide>
inline Pair advance(
    Pair state, std::uint64_t index, std::uint64_t mask,
    std::uint64_t stop, std::uint64_t modulus
){
    auto [a, b] = state;
    for(; mask > stop; mask >>= 1){
        // The documented bound modulus <= 2^63 keeps sums of residues in range.
        const auto difference = b >= a ? b - a : modulus - (a - b);
        auto factor = b + difference;
        if(factor >= modulus) factor -= modulus;
        const auto c = static_cast<std::uint64_t>(static_cast<Wide>(a) * factor % modulus);
        const auto d = static_cast<std::uint64_t>(
            (static_cast<Wide>(a) * a + static_cast<Wide>(b) * b) % modulus
        );
        if(index & mask){
            a = d;
            b = c + d;
            if(b >= modulus) b -= modulus;
        }else{
            a = c;
            b = d;
        }
    }
    return {a, b};
}

inline Pair pair(std::uint64_t index, std::uint64_t modulus){
    if(modulus == 1) return {0, 0};
    if(modulus <= (std::uint64_t{1} << 31)){
        return advance<std::uint64_t>({0, 1}, index, std::bit_floor(index), 0, modulus);
    }
    return advance<unsigned __int128>({0, 1}, index, std::bit_floor(index), 0, modulus);
}

template<class Wide>
inline std::uint64_t difference(std::uint64_t low, std::uint64_t high, std::uint64_t modulus){
    const auto split = std::bit_floor(low ^ high);
    const auto top = std::bit_floor(high);
    const auto prefix = advance<Wide>({0, 1}, high, top, split, modulus);
    const auto low_mask = split == top ? std::bit_floor(low) : split;
    const auto a = advance<Wide>(prefix, low, low_mask, 0, modulus).first;
    const auto b = advance<Wide>(prefix, high, split, 0, modulus).first;
    return b >= a ? b - a : modulus - (a - b);
}

} // namespace fibonacci_range_sum_internal

inline std::uint64_t fibonacci_range_sum(
    std::uint64_t left,
    std::uint64_t right,
    std::uint64_t modulus = 1'000'000'007ULL
){
    if(left > right || modulus == 0)[[unlikely]]{
        throw std::invalid_argument("invalid fibonacci_range_sum range or modulus");
    }
    if(modulus == 1) return 0;
    if(left == right) return fibonacci_range_sum_internal::pair(left, modulus).first;
    // At most two squares of residues must fit in the intermediate type.
    if(modulus <= (std::uint64_t{1} << 31)){
        return fibonacci_range_sum_internal::difference<std::uint64_t>(left + 1, right + 2, modulus);
    }
    return fibonacci_range_sum_internal::difference<unsigned __int128>(left + 1, right + 2, modulus);
}

} // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_SEQUENCE_FIBONACCI_RANGE_SUM_HPP_INCLUDED
