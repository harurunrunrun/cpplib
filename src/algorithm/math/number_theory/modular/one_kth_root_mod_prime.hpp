#ifndef CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MODULAR_ONE_KTH_ROOT_MOD_PRIME_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MODULAR_ONE_KTH_ROOT_MOD_PRIME_HPP_INCLUDED

#include <cstddef>
#include <cstdint>
#include <numeric>
#include <optional>
#include <stdexcept>

#include "modular_kth_root.hpp"
#include "../arithmetic/basic_number_theory.hpp"
#include "../../../../structure/hash/robin_hood_hash_table.hpp"
#include "../prime/prime_factorization.hpp"

namespace math{
namespace one_kth_root_internal{

inline u64 prime_power_root(
    u64 value, u64 prime_factor, int exponent, const prime_factorization_internal::Montgomery64& ring
){
    const u64 prime = ring.modulus(), order = prime - 1, one = ring.one();
    u64 coprime = order, prime_power = 1;
    int valuation = 0;
    while(coprime % prime_factor == 0){
        coprime /= prime_factor;
        ++valuation;
    }
    for(int i = 0; i < exponent; ++i) prime_power *= prime_factor;
    const u64 inverse = modular_kth_root_internal::inverse_coprime(prime_power % coprime, coprime);
    u64 result = ring.pow(value, inverse);
    if(valuation == exponent) return result;

    const u64 subgroup_order = order / coprime;
    const u64 powered_exponent = static_cast<u128>(inverse) * prime_power % order;
    const u64 residual_exponent = powered_exponent <= 1
        ? 1 - powered_exponent : prime - powered_exponent;
    u64 residual = ring.pow(value, residual_exponent);
    if(residual == one) return result;

    u64 generator, digit_generator;
    for(u64 candidate = 2;; ++candidate){
        const u64 encoded = ring.encode(candidate);
        digit_generator = ring.pow(encoded, order / prime_factor);
        if(digit_generator != one){
            generator = ring.pow(encoded, coprime);
            break;
        }
    }
    const auto lift = [&](auto digit_log){
        u64 inverse_basis_power = ring.pow(generator, subgroup_order - prime_power);
        u64 projection = subgroup_order / prime_power / prime_factor;
        const int digits = valuation - exponent;
        for(int i = 0; i < digits; ++i){
            const u64 digit = digit_log(ring.pow(residual, projection));
            if(digit == prime_factor) throw std::logic_error("prime-power root lifting failed");
            if(digit != 0) result = ring.multiply(result, ring.pow(generator, digit));
            if(i + 1 == digits) break;

            // Track value / result^prime_power as one digit of result changes.
            if(digit != 0) residual = ring.multiply(residual, ring.pow(inverse_basis_power, digit));
            generator = ring.pow(generator, prime_factor);
            inverse_basis_power = ring.pow(inverse_basis_power, prime_factor);
            projection /= prime_factor;
        }
        return result;
    };
    if(prime_factor <= 16){
        return lift([&](u64 target){
            u64 current = one;
            for(u64 digit = 0; digit < prime_factor; ++digit){
                if(current == target) return digit;
                current = ring.multiply(current, digit_generator);
            }
            return prime_factor;
        });
    }

    // An odd prime factor of the even group order fits in signed 64 bits.
    u64 block = math::isqrt(static_cast<long long>(prime_factor));
    if(static_cast<u128>(block) * block < prime_factor) ++block;
    const auto size = static_cast<std::size_t>(block);
    RobinHoodHashTable<u64, std::uint32_t> baby(size + size / 2);
    u64 current = one;
    for(u64 j = 0; j < block; ++j){
        baby.insert_or_assign(current, static_cast<std::uint32_t>(j));
        current = ring.multiply(current, digit_generator);
    }
    const u64 inverse_giant = ring.pow(digit_generator, prime_factor - block);
    const u64 maximum_giant = (prime_factor - 1) / block;
    return lift([&](u64 target){
        for(u64 giant = 0; giant <= maximum_giant; ++giant){
            if(const auto* small = baby.find(target); small != nullptr){
                const u64 digit = giant * block + *small;
                if(digit < prime_factor) return digit;
            }
            target = ring.multiply(target, inverse_giant);
        }
        return prime_factor;
    });
}

} // namespace one_kth_root_internal

// Returns any root, avoiding enumeration of gcd(exponent,p-1) roots and avoiding
// a discrete logarithm in the full multiplicative group. Exponent zero is valid.
inline std::optional<u64> one_kth_root_mod_prime(u64 value,u64 exponent,u64 prime){
    if(!is_prime_miller_rabin(prime)) throw std::invalid_argument("root modulus must be prime");
    value%=prime;
    if(exponent==0) return value==1?std::optional<u64>(1):std::nullopt;
    if(value==0) return u64(0);
    if(prime==2) return u64(1);
    const u64 order=prime-1;
    exponent%=order;
    const u64 divisor=std::gcd(exponent,order);
    if(value == 1) return u64(1);
    if(exponent == 0) return std::nullopt;
    const prime_factorization_internal::Montgomery64 ring(prime);
    const u64 encoded = ring.encode(value);
    const u64 reduced_order = order / divisor;
    if(divisor != 1 && ring.pow(encoded, reduced_order) != ring.one()) return std::nullopt;
    const u64 inverse = modular_kth_root_internal::inverse_coprime(exponent / divisor, reduced_order);
    u64 result = ring.pow(encoded, inverse);
    for(const auto& [factor, power]: factorize_pollard_rho(divisor)){
        result = one_kth_root_internal::prime_power_root(result, factor, power, ring);
    }
    return ring.multiply(result, 1);
}

} // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MODULAR_ONE_KTH_ROOT_MOD_PRIME_HPP_INCLUDED
