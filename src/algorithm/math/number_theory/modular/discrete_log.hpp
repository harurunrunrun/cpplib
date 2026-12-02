#ifndef CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MODULAR_DISCRETE_LOG_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MODULAR_DISCRETE_LOG_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>

#include "../arithmetic/basic_number_theory.hpp"
#include "../prime/prime_factorization.hpp"
#include "../../../../structure/hash/robin_hood_hash_table.hpp"

namespace math{

namespace discrete_log_internal{

template<class Key, class Multiply>
long long baby_step_giant_step(
    Key one, Key base, Key target, Key step, long long width, Multiply multiply
){
    Key current = one;
    // 小さな指数や短い周期を、表の確保前に処理する。
    for(long long exponent = 1; exponent <= std::min(width, 16LL); ++exponent){
        current = multiply(current, base);
        if(current == target) return exponent;
        if(current == one) return -1;
    }

    const auto count = static_cast<std::size_t>(width);
    RobinHoodHashTable<Key, std::uint32_t> baby(count + count / 2);
    current = one;
    for(long long small = 0; small < width; ++small){
        if(current == target) return small;
        if(small != 0 && current == one) return -1;
        baby.insert_or_assign(current, static_cast<std::uint32_t>(small));
        current = multiply(current, base);
    }
    current = multiply(target, step);
    for(long long large = 1; large <= width; ++large){
        const auto* small = baby.find(current);
        if(small != nullptr) return large * width + *small;
        current = multiply(current, step);
    }
    return -1;
}

} // namespace discrete_log_internal

inline long long discrete_log_coprime(long long a, long long b, long long mod){
    if(mod <= 0)[[unlikely]]{
        throw std::runtime_error("library assertion fault: invalid argument (discrete_log_coprime).");
    }
    if(mod == 1){
        return 0;
    }
    a %= mod;
    b %= mod;
    if(a < 0){
        a += mod;
    }
    if(b < 0){
        b += mod;
    }
    if(b == 1 % mod){
        return 0;
    }
    if(gcd(a, mod) != 1)[[unlikely]]{
        throw std::runtime_error("library assertion fault: gcd is not 1 (discrete_log_coprime).");
    }
    if(b == 0) return -1;

    long long n = isqrt(mod);
    if((__int128)n * n < mod){
        n++;
    }

    using discrete_log_internal::baby_step_giant_step;
    const long long step = inv_mod(pow_mod(a, n, mod), mod);
    const auto modulus = static_cast<std::uint64_t>(mod);
    if(modulus & 1){
        const prime_factorization_internal::Montgomery64 ring(modulus);
        return baby_step_giant_step(ring.one(), ring.encode(a), ring.encode(b), ring.encode(step), n,
            [&](std::uint64_t x, std::uint64_t y){ return ring.multiply(x, y); });
    }
    if(modulus <= (1ULL << 32)){
        return baby_step_giant_step<std::uint32_t>(1, a, b, step, n,
            [&](std::uint32_t x, std::uint32_t y){ return std::uint64_t(x) * y % modulus; });
    }
    return baby_step_giant_step<std::uint64_t>(1, a, b, step, n,
        [&](std::uint64_t x, std::uint64_t y){ return __uint128_t(x) * y % modulus; });
}

inline long long discrete_log(long long a, long long b, long long mod){
    if(mod <= 0)[[unlikely]]{
        throw std::runtime_error("library assertion fault: invalid argument (discrete_log).");
    }
    if(mod == 1){
        return 0;
    }
    a %= mod;
    b %= mod;
    if(a < 0){
        a += mod;
    }
    if(b < 0){
        b += mod;
    }
    if(b == 1 % mod){
        return 0;
    }

    long long coefficient = 1 % mod;
    long long shift = 0;
    long long g;
    while((g = gcd(a, mod)) > 1){
        if(b == coefficient){
            return shift;
        }
        if(b % g != 0){
            return -1;
        }
        b /= g;
        mod /= g;
        coefficient = (long long)((__int128)coefficient * (a / g) % mod);
        shift++;
    }

    const long long rhs = (long long)((__int128)b * inv_mod(coefficient, mod) % mod);
    const long long res = discrete_log_coprime(a, rhs, mod);
    if(res == -1){
        return -1;
    }
    return res + shift;
}

} // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MODULAR_DISCRETE_LOG_HPP_INCLUDED
