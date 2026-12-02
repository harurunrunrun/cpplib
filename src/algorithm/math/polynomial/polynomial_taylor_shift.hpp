#ifndef CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_POLYNOMIAL_TAYLOR_SHIFT_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_POLYNOMIAL_TAYLOR_SHIFT_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include "../../fft/transform/montgomery_ntt.hpp"
#include "polynomial_common.hpp"

namespace math{
namespace polynomial_internal{

template<int MOD>
Polynomial<MOD> taylor_shift_ntt(
    const Polynomial<MOD>& polynomial,
    Modint<MOD> shift,
    std::size_t used,
    std::size_t length
){
    using Ring = montgomery_ntt_internal::Residue<MOD>;
    std::vector<Ring> reversed(length), exponential(length);
    Ring factorial(1);
    reversed[used - 1] = Ring(polynomial[0].val());
    for(std::size_t i = 1; i < used; ++i){
        factorial *= Ring(i);
        reversed[used - 1 - i] = Ring(polynomial[i].val()) * factorial;
    }

    Ring inverse_factorial = factorial.inv();
    const Ring step(shift.val());
    const Ring inverse_step = step.inv();
    Ring coefficient = inverse_factorial * step.pow(used - 1);
    for(std::size_t i = used; i-- > 0;){
        exponential[i] = coefficient;
        coefficient *= Ring(i) * inverse_step;
    }
    montgomery_ntt_internal::transform<MOD>(reversed);
    montgomery_ntt_internal::transform<MOD>(exponential);
    for(std::size_t i = 0; i < length; ++i) reversed[i] *= exponential[i];
    montgomery_ntt_internal::transform<MOD>(reversed, true);

    Polynomial<MOD> result(polynomial.size());
    for(std::size_t i = used; i-- > 0;){
        result[i] = Modint<MOD>::raw((reversed[used - 1 - i] * inverse_factorial).value());
        inverse_factorial *= Ring(i);
    }
    return result;
}

} // namespace polynomial_internal

template<int MOD>
Polynomial<MOD> polynomial_taylor_shift(
    const Polynomial<MOD>& polynomial,
    Modint<MOD> shift
){
    static_assert(MOD >= 2);
    const std::size_t size = polynomial.size();
    if(size == 0) return {};
    if(size >= static_cast<std::size_t>(MOD))[[unlikely]]{
        throw std::length_error(
            "polynomial_taylor_shift requires polynomial.size() < MOD"
        );
    }

    std::size_t used = size;
    if constexpr(convolution_internal::native_ntt_modulus<MOD>){
        if(shift == Modint<MOD>(0)) return polynomial;
        while(used > 0 && polynomial[used - 1] == Modint<MOD>(0)) --used;
        if(used <= 1) return polynomial;
        const auto length = std::bit_ceil(2 * used - 1);
        if(used > 64 && (MOD - 1) % length == 0){
            return polynomial_internal::taylor_shift_ntt<MOD>(polynomial, shift, used, length);
        }
    }

    Polynomial<MOD> reversed(used);
    Modint<MOD> factorial(1);
    reversed[used - 1] = polynomial[0];
    for(std::size_t index = 1; index < used; ++index){
        factorial *= Modint<MOD>(static_cast<long long>(index));
        reversed[used - 1 - index] = polynomial[index] * factorial;
    }
    const auto last_inverse = factorial.inv();
    if(shift == Modint<MOD>(0)) return polynomial;
    std::vector<Modint<MOD>> inverse_factorial(used);
    inverse_factorial[used - 1] = last_inverse;
    for(std::size_t index = used - 1; index > 0; --index){
        inverse_factorial[index - 1] = inverse_factorial[index] *
            Modint<MOD>(static_cast<long long>(index));
    }

    Polynomial<MOD> exponential(used);
    Modint<MOD> power = 1;
    for(std::size_t index = 0; index < used; ++index){
        exponential[index] = power * inverse_factorial[index];
        power *= shift;
    }
    const Polynomial<MOD> product = polynomial_multiply<MOD>(
        reversed, exponential
    );
    Polynomial<MOD> result(size);
    for(std::size_t position = 0; position < std::min(used, product.size()); ++position){
        const std::size_t index = used - 1 - position;
        result[index] = product[position] * inverse_factorial[index];
    }
    return result;
}

} // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_POLYNOMIAL_TAYLOR_SHIFT_HPP_INCLUDED
