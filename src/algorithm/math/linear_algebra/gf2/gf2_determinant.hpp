#ifndef CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_GF2_GF2_DETERMINANT_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_GF2_GF2_DETERMINANT_HPP_INCLUDED

#include "gf2_matrix_rank.hpp"

inline int gf2_determinant(const std::vector<std::string>& matrix){
    const auto size = matrix.size();
    auto rows = gf2_matrix_internal::pack(matrix, size,
        "gf2_determinant requires a square matrix",
        "gf2_determinant accepts only binary characters");
    return gf2_matrix_internal::eliminate<true>(rows, size) == size ? 1 : 0;
}

#endif  // CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_GF2_GF2_DETERMINANT_HPP_INCLUDED
