#ifndef CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_COUNT_DISTINCT_SUBSEQUENCES_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_COUNT_DISTINCT_SUBSEQUENCES_HPP_INCLUDED

#include <array>
#include <cstddef>
#include <stdexcept>
#include <string>

inline long long count_distinct_subsequences(
    const std::string& text,
    long long modulus = 1'000'000'007LL
){
    if(modulus <= 0)[[unlikely]]{
        throw std::runtime_error(
            "library assertion fault: nonpositive modulus "
            "(count_distinct_subsequences)."
        );
    }
    if(modulus == 1) return 0;
    // Adding two residues fits in the unsigned counterpart of long long.
    using Unsigned = unsigned long long;
    const Unsigned mod = static_cast<Unsigned>(modulus);
    std::array<Unsigned, 256> previous_total{};
    Unsigned total = 1;
    for(unsigned char character: text){
        const Unsigned duplicate = previous_total[character];
        previous_total[character] = total;
        const Unsigned doubled = total * 2;
        const Unsigned reduced = doubled >= mod ? doubled - mod : doubled;
        total = (reduced < duplicate ? reduced + mod : reduced) - duplicate;
    }
    return static_cast<long long>(total);
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_COUNT_DISTINCT_SUBSEQUENCES_HPP_INCLUDED
