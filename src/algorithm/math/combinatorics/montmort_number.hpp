#ifndef CPPLIB_SRC_ALGORITHM_MATH_COMBINATORICS_MONTMORT_NUMBER_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_COMBINATORICS_MONTMORT_NUMBER_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

inline std::vector<std::uint32_t> montmort_numbers(
    std::size_t maximum_size, std::uint32_t modulus
){
    if(modulus == 0){
        throw std::invalid_argument("montmort_numbers requires modulus > 0");
    }
    std::vector<std::uint32_t> result(maximum_size + 1);
    if(modulus == 1) return result;
    result[0] = 1;
    // D_n = n D_{n-1} + (-1)^n. Only the first modulus terms are needed.
    const std::size_t first = result.size() < modulus
        ? result.size() : static_cast<std::size_t>(modulus);
    std::uint64_t previous = 0;
    for(std::size_t i = 2; i < first; ++i){
        previous = (i * previous + ((i & 1) ? modulus - 1 : 1)) % modulus;
        result[i] = static_cast<std::uint32_t>(previous);
    }
    // D_{m+k} = (-1)^m D_k (mod m), starting with D_m = (-1)^m.
    std::size_t filled = first;
    if(modulus & 1){
        const auto count = std::min(first, result.size() - first);
        for(std::size_t i = 0; i < count; ++i){
            result[first + i] = result[i] == 0 ? 0 : modulus - result[i];
        }
        filled += count;
    }
    while(filled < result.size()){
        const auto count = std::min(filled, result.size() - filled);
        std::copy_n(result.data(), count, result.data() + filled);
        filled += count;
    }
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_MATH_COMBINATORICS_MONTMORT_NUMBER_HPP_INCLUDED
