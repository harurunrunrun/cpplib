#ifndef CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_POLYNOMIAL_REVERSION_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_POLYNOMIAL_REVERSION_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <stdexcept>

#include "../../fft/formal_power_series/formal_power_series.hpp"
#include "polynomial_composition.hpp"

namespace math{

template<int MOD>
Polynomial<MOD> polynomial_reversion(
    const Polynomial<MOD>& function,
    const std::size_t size
){
    if(size == 0) return {};
    if(function.size() < 2 ||
       function[0] != Modint<MOD>(0) ||
       function[1] == Modint<MOD>(0))[[unlikely]]{
        throw std::invalid_argument(
            "polynomial reversion requires f(0)=0 and nonzero f'(0)"
        );
    }
    Polynomial<MOD> inverse(size == 1 ? 1 : 2);
    if(size == 1) return inverse;
    inverse[1] = function[1].inv();

    while(inverse.size() < size){
        const std::size_t known = inverse.size();
        const std::size_t tail_size = std::min(size - known, known);
        const std::size_t next_size = known + tail_size;
        Polynomial<MOD> error_tail = polynomial_compose<MOD>(
            function, inverse, next_size
        );
        error_tail.resize(next_size);
        error_tail.erase(error_tail.begin(), error_tail.begin() + known);

        // With E = f(g) - x, the chain rule gives 1/f'(g) = g'/(1 + E').
        // E starts at degree known, so E*g'*E' can affect only degree 2*known-1.
        Polynomial<MOD> correction =
            polynomial_composition_internal::multiply_prefix<MOD>(
                error_tail, polynomial_derivative<MOD>(inverse), tail_size
            );
        correction.resize(tail_size);
        if(tail_size == known){
            correction.back() -= Modint<MOD>(static_cast<long long>(known)) *
                error_tail.front() * error_tail.front() * inverse[1];
        }
        inverse.resize(next_size);
        for(std::size_t index = 0; index < tail_size; ++index){
            inverse[known + index] = -correction[index];
        }
    }
    return inverse;
}

}  // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_POLYNOMIAL_REVERSION_HPP_INCLUDED
