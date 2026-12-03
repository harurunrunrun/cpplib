#ifndef CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_ELIMINATION_DETERMINANT_MOD_COMPOSITE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_ELIMINATION_DETERMINANT_MOD_COMPOSITE_HPP_INCLUDED

#include <climits>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../number_theory/arithmetic/basic_number_theory.hpp"

inline long long determinant_mod_composite(
    std::vector<std::vector<long long>> matrix, long long modulus
){
    if(modulus < 1 || modulus > INT_MAX)
        throw std::invalid_argument("determinant_mod_composite: modulus outside [1, INT_MAX]");
    const int n = static_cast<int>(matrix.size());
    for(auto& row: matrix){
        if(row.size() != matrix.size())
            throw std::invalid_argument("determinant_mod_composite: matrix must be square");
        if(modulus != 1){
            for(auto& value: row){ value %= modulus; if(value < 0) value += modulus; }
        }
    }
    if(modulus == 1) return 0;
    const auto mod = static_cast<std::uint64_t>(modulus);
    const auto reciprocal = std::numeric_limits<std::uint64_t>::max() / mod;
    const auto reduce = [mod, reciprocal](std::uint64_t value){
        const auto quotient = static_cast<std::uint64_t>(
            (static_cast<__uint128_t>(value) * reciprocal) >> 64);
        const std::uint64_t remainder = value - quotient * mod;
        return static_cast<long long>(remainder < mod ? remainder : remainder - mod);
    };
    const std::uint64_t squared_modulus = mod * mod;
    const auto subtract_tail = [&](auto& target, const auto& pivot, int first, long long multiplier){
        if(multiplier == 1){
            for(int i = first; i < n; ++i){
                const long long value = target[i] - pivot[i];
                target[i] = value < 0 ? value + modulus : value;
            }
        }else{
            for(int i = first; i < n; ++i){
                const auto value = squared_modulus + target[i] - multiplier * pivot[i];
                target[i] = reduce(value);
            }
        }
    };
    long long answer = 1;
    for(int column = 0; column < n; ++column){
        auto& pivot = matrix[column];
        if(pivot[column] == 0){
            int selected = column + 1;
            while(selected < n && matrix[selected][column] == 0) ++selected;
            if(selected == n) return 0;
            pivot.swap(matrix[selected]);
            answer = answer == 0 ? 0 : modulus - answer;
        }
        const auto inverse = math::ext_gcd(pivot[column], modulus);
        if(inverse.g == 1){
            const long long unit_inverse = inverse.x < 0 ? inverse.x + modulus : inverse.x;
            for(int row = column + 1; row < n; ++row){
                auto& target = matrix[row];
                if(target[column] == 0) continue;
                const long long multiplier = unit_inverse == 1 ? target[column]
                    : reduce(target[column] * unit_inverse);
                target[column] = 0;
                subtract_tail(target, pivot, column + 1, multiplier);
            }
            answer = reduce(answer * pivot[column]);
            if(answer == 0) return 0;
            continue;
        }

        for(int row = column+1; row < n; ++row){
            auto& target = matrix[row];
            while(target[column] != 0){
                if(pivot[column] > target[column] || pivot[column] == 0){
                    pivot.swap(target);
                    answer = answer == 0 ? 0 : modulus - answer;
                    if(target[column] == 0) break;
                }
                const long long divisor = pivot[column];
                const long long quotient = divisor == 1 ? target[column] : target[column] / divisor;
                target[column] -= quotient * divisor;
                subtract_tail(target, pivot, column + 1, quotient);
            }
        }
        if(pivot[column] == 0) return 0;
        answer = reduce(answer * pivot[column]);
        if(answer == 0) return 0;
    }
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_ELIMINATION_DETERMINANT_MOD_COMPOSITE_HPP_INCLUDED
