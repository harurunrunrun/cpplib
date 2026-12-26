#ifndef CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_PRIME_COUNT_PRIME_ALTERNATING_DIGIT_SUM_NUMBERS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_PRIME_COUNT_PRIME_ALTERNATING_DIGIT_SUM_NUMBERS_HPP_INCLUDED

#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>

namespace math{

namespace prime_alternating_digit_sum_internal{

inline constexpr bool is_prime(int value){
    if(value < 2) return false;
    for(int divisor = 2; divisor * divisor <= value; ++divisor){
        if(value % divisor == 0) return false;
    }
    return true;
}

// A uint64_t has at most 20 digits. At most ten digits have either sign.
// A free suffix has at most 19 digits, so its count fits in uint64_t.
inline constexpr int offset = 90;
inline constexpr auto suffix_counts = []{
    std::array<std::array<std::uint64_t, 2 * offset + 1>, 20> ways{};
    for(int diff = -offset; diff <= offset; ++diff){
        ways[0][offset + diff] = is_prime(diff);
    }
    for(int length = 1; length < 20; ++length){
        // Only fill differences reachable before this suffix.
        const int low = -offset + 9 * ((length + 1) / 2);
        const int high = offset - 9 * (length / 2);
        // The ten possible next differences form a sliding window.
        const auto& previous = ways[length - 1];
        int first = offset + low - (length % 2 == 0 ? 0 : 9);
        std::uint64_t sum = 0;
        for(int i = 0; i < 10; ++i) sum += previous[first + i];
        ways[length][offset + low] = sum;
        for(int diff = low + 1; diff <= high; ++diff){
            sum -= previous[first];
            sum += previous[first + 10];
            ++first;
            ways[length][offset + diff] = sum;
        }
    }
    return ways;
}();

inline std::uint64_t count_up_to(std::uint64_t limit){
    std::array<int, 20> digits;
    int length = 0;
    while(limit != 0){
        digits[length++] = static_cast<int>(limit % 10);
        limit /= 10;
    }
    std::uint64_t result = 0;
    int index = offset;
    while(length > 0){
        const int sign = length % 2 == 0 ? 1 : -1;
        const int current = digits[--length];
        for(int digit = 0; digit < current; ++digit){
            result += suffix_counts[length][index + sign * digit];
        }
        index += sign * current;
    }
    return result + suffix_counts[0][index];
}

} // namespace prime_alternating_digit_sum_internal

inline std::uint64_t count_prime_alternating_digit_sum_numbers(
    std::uint64_t lower,
    std::uint64_t upper
){
    if(lower > upper)[[unlikely]]{
        throw std::invalid_argument(
            "count_prime_alternating_digit_sum_numbers requires lower <= upper"
        );
    }
    const std::uint64_t before_lower = lower == 0 ? 0 :
        prime_alternating_digit_sum_internal::count_up_to(lower - 1);
    return prime_alternating_digit_sum_internal::count_up_to(upper) -
        before_lower;
}

} // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_PRIME_COUNT_PRIME_ALTERNATING_DIGIT_SUM_NUMBERS_HPP_INCLUDED
