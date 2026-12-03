#ifndef CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MULTIPLICATIVE_COUNTING_SQUAREFREES_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MULTIPLICATIVE_COUNTING_SQUAREFREES_HPP_INCLUDED

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace math{

inline constexpr std::uint64_t counting_squarefrees_max_n =
    1'000'000'000'000'000'000ULL;

namespace counting_squarefrees_internal{

inline bool power_leq(
    std::uint64_t base,
    int exponent,
    std::uint64_t limit
){
    std::uint64_t value = 1;
    for(int count = 0; count < exponent; ++count){
        if(base != 0 && value > limit / base) return false;
        value *= base;
    }
    return value <= limit;
}

inline std::uint64_t integer_fifth_root(std::uint64_t value){
    if(value == 0) return 0;
    std::uint64_t result = static_cast<std::uint64_t>(
        std::pow(static_cast<long double>(value), 0.2L)
    );
    while(power_leq(result + 1, 5, value)) ++result;
    while(!power_leq(result, 5, value)) --result;
    return result;
}

inline std::uint64_t integer_square_root(std::uint64_t value){
    if(value == 0) return 0;
    std::uint64_t result = static_cast<std::uint64_t>(
        std::sqrt(static_cast<long double>(value))
    );
    while(result + 1 <= value / (result + 1)) ++result;
    while(result > value / result) --result;
    return result;
}

struct MobiusPrefix{
    std::vector<std::int8_t> odd_mobius;
    std::vector<std::int32_t> mertens_values;

    explicit MobiusPrefix(std::size_t limit):
        odd_mobius((limit + 1) / 2, 1),
        mertens_values(limit - limit / 4 + 1)
    {
        std::vector<bool> composite(odd_mobius.size(), false);
        for(std::size_t prime = 3; prime <= limit; prime += 2){
            if(composite[prime / 2]) continue;
            const bool has_square = prime <= limit / prime;
            if(has_square){
                for(std::size_t multiple = prime * prime;
                    multiple <= limit;
                    multiple += 2 * prime){
                    composite[multiple / 2] = true;
                }
            }
            for(std::size_t multiple = prime;
                multiple <= limit;
                multiple += 2 * prime){
                auto& sign = odd_mobius[multiple / 2];
                sign = static_cast<std::int8_t>(-sign);
            }
            if(has_square){
                const std::size_t square = prime * prime;
                for(std::size_t multiple = square;
                    multiple <= limit;
                    multiple += 2 * square){
                    odd_mobius[multiple / 2] = 0;
                }
            }
        }

        std::int32_t sum = 0;
        std::size_t value = 1, output = 1;
        // For odd d, mu(2d) = -mu(d), and every multiple of four has mu = 0.
        for(; value + 2 <= limit; value += 4){
            sum += odd_mobius[value / 2];
            mertens_values[output++] = sum;
            sum -= odd_mobius[value / 4];
            mertens_values[output++] = sum;
            sum += odd_mobius[value / 2 + 1];
            mertens_values[output++] = sum;
        }
        if(value <= limit){
            sum += odd_mobius[value / 2];
            mertens_values[output++] = sum;
        }
        if(value + 1 <= limit) mertens_values[output] = sum - odd_mobius[value / 4];
    }

    std::int32_t mertens(std::size_t value) const{ return mertens_values[value - value / 4]; }
};

} // namespace counting_squarefrees_internal

inline std::uint64_t count_squarefree_numbers(std::uint64_t n){
    if(n > counting_squarefrees_max_n)[[unlikely]]{
        throw std::invalid_argument("count_squarefree_numbers supports n <= 10^18");
    }
    if(n == 0) return 0;

    using namespace counting_squarefrees_internal;
    const std::uint64_t split_count = std::max<std::uint64_t>(
        1, integer_fifth_root(n)
    );
    const std::uint64_t sieve_limit = integer_square_root(n / split_count);
    MobiusPrefix prefix(static_cast<std::size_t>(sieve_limit));

    std::uint64_t direct_limit = sieve_limit;
    if(sieve_limit >= 4096){
        direct_limit = std::min(sieve_limit,
            2 * static_cast<std::uint64_t>(std::cbrt(static_cast<double>(n))));
    }
    std::int64_t small_part = 0;
    for(std::uint64_t divisor = 1; divisor <= direct_limit; divisor += 2){
        const auto sign = prefix.odd_mobius[divisor / 2];
        if(sign == 0) continue;
        const std::uint64_t quotient = n / (divisor * divisor);
        const std::uint64_t twice_quotient = divisor <= direct_limit / 2 ? quotient / 4 : 0;
        small_part += sign * static_cast<std::int64_t>(quotient - twice_quotient);
    }
    if(direct_limit < sieve_limit){
        // Near the end of the sieve, many consecutive divisors have the same quotient.
        std::uint64_t previous = direct_limit;
        const std::uint64_t start = direct_limit + 1;
        const std::uint64_t last_quotient = n / (sieve_limit * sieve_limit);
        for(std::uint64_t quotient = n / (start * start); quotient > last_quotient; --quotient){
            const std::uint64_t limit = n / quotient;
            auto right = static_cast<std::uint64_t>(std::sqrt(static_cast<double>(limit)));
            // Products fit in 64 bits because limit is at most n <= 10^18.
            while((right + 1) * (right + 1) <= limit) ++right;
            while(right * right > limit) --right;
            small_part += static_cast<std::int64_t>(prefix.mertens(right) - prefix.mertens(previous))
                * static_cast<std::int64_t>(quotient);
            previous = right;
        }
        small_part += static_cast<std::int64_t>(prefix.mertens(sieve_limit) - prefix.mertens(previous))
            * static_cast<std::int64_t>(last_quotient);
    }

    std::vector<std::int64_t> large_mertens(
        static_cast<std::size_t>(split_count)
    );
    std::int64_t large_mertens_sum = 0;
    for(std::uint64_t index = split_count; index-- > 1;){
        const auto value = static_cast<std::uint32_t>(integer_square_root(n / index));
        const auto root = static_cast<std::uint32_t>(integer_square_root(value));
        std::int64_t mertens_value = 1;
        for(std::uint32_t left = 2; left <= root; ++left){
            const std::uint32_t quotient = value / left;
            if(quotient <= sieve_limit){
                mertens_value -= prefix.mertens(quotient);
            }else{
                const std::uint64_t mapped_index = index * left * left;
                if(mapped_index >= split_count)[[unlikely]]{
                    throw std::logic_error("invalid squarefree Mertens mapping");
                }
                mertens_value -= large_mertens[mapped_index];
            }
        }
        // Larger divisors share quotients, all of which are within the sieve.
        std::uint32_t previous = root;
        for(std::uint32_t quotient = value / (root + 1); quotient != 0; --quotient){
            const std::uint32_t right = value / quotient;
            mertens_value -= static_cast<std::int64_t>(right - previous) * prefix.mertens(quotient);
            previous = right;
        }
        large_mertens[index] = mertens_value;
        large_mertens_sum += mertens_value;
    }

    const std::int64_t large_part = large_mertens_sum -
        static_cast<std::int64_t>(split_count - 1) *
        prefix.mertens(sieve_limit);
    const std::int64_t answer = small_part + large_part;
    if(answer < 0 || static_cast<std::uint64_t>(answer) > n)[[unlikely]]{
        throw std::logic_error("invalid squarefree count");
    }
    return static_cast<std::uint64_t>(answer);
}

inline std::uint64_t count_squarefree(std::uint64_t n){
    return count_squarefree_numbers(n);
}

} // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MULTIPLICATIVE_COUNTING_SQUAREFREES_HPP_INCLUDED
