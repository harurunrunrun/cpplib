#ifndef CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MODULAR_SQRT_MOD_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MODULAR_SQRT_MOD_HPP_INCLUDED

#include <bit>
#include <cstdint>
#include <optional>
#include <stdexcept>

#include "../prime/prime_factorization.hpp"

namespace math{

// Tonelli--Shanks for a prime modulus.  The smaller of the two roots is
// returned to make the result deterministic.
inline std::optional<std::uint64_t> sqrt_mod(
    std::uint64_t value,
    std::uint64_t prime
){
    using Word = std::uint64_t;
    if(prime < 2 || value >= prime)[[unlikely]]{
        throw std::invalid_argument("library assertion fault: invalid argument (sqrt_mod). ");
    }
    if(value == 0) return Word(0);
    if(prime == 2) return value;

    const prime_factorization_internal::Montgomery64 ring(prime);
    const Word encoded = ring.encode(value);
    const Word one = ring.one();
    const auto smaller_root = [&](Word root){
        const Word normal = ring.multiply(root, 1);
        return normal < prime - normal ? normal : prime - normal;
    };

    if(prime % 4 == 3){
        const Word root = ring.pow(encoded, prime / 4 + 1);
        if(ring.multiply(root, root) != encoded) return std::nullopt;
        return smaller_root(root);
    }
    if(prime % 8 == 5){
        // For a quadratic residue, twist = (2 * value)^((prime - 1) / 4)
        // satisfies twist^2 = -1 because 2 is a nonresidue in this case.
        const Word doubled = ring.add(encoded, encoded);
        const Word power = ring.pow(doubled, (prime - 5) / 8);
        const Word twist = ring.multiply(doubled, ring.multiply(power, power));
        const Word minus_one = prime - one;
        if(twist == one || twist == minus_one) return std::nullopt;
        const Word root = ring.multiply(ring.multiply(encoded, power), ring.add(twist, minus_one));
        return smaller_root(root);
    }

    const int exponent_of_two = std::countr_zero(prime - 1);
    const Word odd_part = (prime - 1) >> exponent_of_two;
    const Word power = ring.pow(encoded, (odd_part - 1) / 2);
    Word root = ring.multiply(power, encoded);
    Word remainder = ring.multiply(root, power);
    if(remainder == one) return smaller_root(root);

    const auto legendre = [&](Word residue){
        for(int i = 1; i < exponent_of_two; ++i) residue = ring.multiply(residue, residue);
        return residue;
    };
    if(legendre(remainder) != one) return std::nullopt;
    const Word minus_one = prime - one;
    Word base;
    for(Word candidate = 2;; ++candidate){
        base = ring.pow(ring.encode(candidate), odd_part);
        if(legendre(base) == minus_one) break;
    }
    int order = exponent_of_two;

    while(remainder != one){
        int index = 0;
        Word squared = remainder;
        while(squared != one && index < order){
            squared = ring.multiply(squared, squared);
            ++index;
        }
        if(index == order) return std::nullopt;

        Word multiplier = base;
        for(int squaring = 0; squaring + index + 1 < order; ++squaring){
            multiplier = ring.multiply(multiplier, multiplier);
        }
        root = ring.multiply(root, multiplier);
        const Word multiplier_squared = ring.multiply(multiplier, multiplier);
        remainder = ring.multiply(remainder, multiplier_squared);
        base = multiplier_squared;
        order = index;
    }

    return smaller_root(root);
}

} // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MODULAR_SQRT_MOD_HPP_INCLUDED
