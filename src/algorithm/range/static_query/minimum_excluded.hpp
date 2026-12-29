#ifndef CPPLIB_SRC_ALGORITHM_RANGE_STATIC_QUERY_MINIMUM_EXCLUDED_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_RANGE_STATIC_QUERY_MINIMUM_EXCLUDED_HPP_INCLUDED

#include <bit>
#include <concepts>
#include <cstddef>
#include <limits>
#include <type_traits>
#include <vector>

template<std::integral Integer>
std::size_t minimum_excluded(const std::vector<Integer>& values){
    // At most n distinct values can occur, so n itself need not be marked.
    const std::size_t n = values.size();
    using Word = unsigned long long;
    constexpr std::size_t bits = std::numeric_limits<Word>::digits;
    // Widen before converting to unsigned so narrow negative values stay out of range.
    using Index = std::make_unsigned_t<std::common_type_t<Integer, std::size_t>>;
    if(n <= bits){
        Word mask = 0;
        for(const Integer value: values){
            const auto x = static_cast<Index>(value);
            if(x < n) mask |= Word{1} << x;
        }
        return std::countr_one(mask);
    }

    std::vector<Word> present(n / bits + 1);
    for(const Integer value: values){
        const auto x = static_cast<Index>(value);
        if(x < n) present[x / bits] |= Word{1} << (x % bits);
    }
    // Bit n is always clear, including when n is a multiple of the word size.
    std::size_t block = 0;
    while(present[block] == ~Word{0}) ++block;
    return block * bits + std::countr_one(present[block]);
}

#endif  // CPPLIB_SRC_ALGORITHM_RANGE_STATIC_QUERY_MINIMUM_EXCLUDED_HPP_INCLUDED
