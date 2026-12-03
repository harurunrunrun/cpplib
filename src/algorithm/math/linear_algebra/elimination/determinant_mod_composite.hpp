#ifndef CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_ELIMINATION_DETERMINANT_MOD_COMPOSITE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_ELIMINATION_DETERMINANT_MOD_COMPOSITE_HPP_INCLUDED

#include <climits>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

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
    long long answer = 1;
    for(int column = 0; column < n; ++column){
        auto& pivot = matrix[column];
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
                if(quotient == 1){
                    for(int next = column + 1; next < n; ++next){
                        const long long value = target[next] - pivot[next];
                        target[next] = value < 0 ? value + modulus : value;
                    }
                }else{
                    for(int next = column + 1; next < n; ++next){
                        const auto value = squared_modulus + target[next] - quotient * pivot[next];
                        target[next] = reduce(value);
                    }
                }
            }
        }
        if(pivot[column] == 0) return 0;
        answer = reduce(answer * pivot[column]);
    }
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_ELIMINATION_DETERMINANT_MOD_COMPOSITE_HPP_INCLUDED
