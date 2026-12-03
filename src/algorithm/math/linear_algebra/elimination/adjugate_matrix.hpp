#ifndef CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_ELIMINATION_ADJUGATE_MATRIX_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_ELIMINATION_ADJUGATE_MATRIX_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wsign-conversion"
#endif
#include "../../../../structure/matrix/matrix.hpp"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

template<int MOD>
struct Modint;
template<int MOD>
struct FastModint;

namespace adjugate_matrix_detail{

template<class T>
T dot_product(const T* left, const T* right, std::size_t count){
    T result{};
    for(std::size_t i = 0; i < count; ++i) result += left[i] * right[i];
    return result;
}

template<int MOD, class Mint>
Mint modular_dot_product(const Mint* left, const Mint* right, std::size_t count){
    if constexpr(MOD == 1) return {};
    else{
        constexpr std::uint64_t max_residue = MOD - 1;
        constexpr std::uint64_t block =
            (std::numeric_limits<std::uint64_t>::max() - max_residue) / (max_residue * max_residue);
        std::uint64_t sum = 0;
        for(std::size_t first = 0; first < count;){
            const auto last = first + std::min<std::uint64_t>(block, count - first);
            for(; first < last; ++first){
                sum += static_cast<std::uint64_t>(left[first].val()) * right[first].val();
            }
            sum %= MOD;
        }
        return Mint::raw(static_cast<int>(sum));
    }
}

template<int MOD>
Modint<MOD> dot_product(const Modint<MOD>* left, const Modint<MOD>* right, std::size_t count){
    return modular_dot_product<MOD>(left, right, count);
}

template<int MOD>
FastModint<MOD> dot_product(const FastModint<MOD>* left, const FastModint<MOD>* right, std::size_t count){
    return modular_dot_product<MOD>(left, right, count);
}

template<class T>
std::pair<std::size_t, std::size_t> nonzero_range(const T* row, std::size_t first, std::size_t last){
    while(first < last && row[first] == T{}) ++first;
    while(first < last && row[last - 1] == T{}) --last;
    return {first, last};
}

template<class T>
void solve_full_rank(
    const std::vector<T>& factors,
    const std::vector<T>& inverse_pivots,
    const std::vector<std::size_t>& row_ids,
    const T& determinant,
    std::vector<std::vector<T>>& result
){
    const std::size_t size = row_ids.size();
    std::vector<std::pair<std::size_t, std::size_t>> lower_ranges(size), upper_ranges(size);
    for(std::size_t row = 0; row < size; ++row){
        const T* values = factors.data() + row * size;
        lower_ranges[row] = nonzero_range(values, 0, row);
        upper_ranges[row] = nonzero_range(values, row + 1, size);
    }

    std::vector<T> column(size);
    for(std::size_t j = 0; j < size; ++j){
        column[j] = inverse_pivots[j];
        for(std::size_t row = j + 1; row < size; ++row){
            const auto [first_nonzero, last] = lower_ranges[row];
            const auto first = std::max(j, first_nonzero);
            column[row] = first < last
                ? -(dot_product(factors.data() + row * size + first, column.data() + first, last - first)
                    * inverse_pivots[row])
                : T{};
        }
        for(std::size_t row = size; row-- > 0;){
            const auto [first, last] = upper_ranges[row];
            const T rhs = row < j ? T{} : column[row];
            column[row] = rhs - dot_product(factors.data() + row * size + first, column.data() + first, last - first);
            result[row][row_ids[j]] = determinant * column[row];
        }
    }
}

}  // namespace adjugate_matrix_detail

template<class T>
std::vector<std::vector<T>> adjugate_matrix(
    const std::vector<std::vector<T>>& matrix
){
    const std::size_t size = matrix.size();
    for(const auto& row: matrix){
        if(row.size() != size)[[unlikely]]{
            throw std::invalid_argument(
                "library assertion fault: square violation (adjugate_matrix)."
            );
        }
    }
    if(size == 0) return {};

    std::vector<T> reduced(size * size);
    std::vector<T> inverse_pivots(size);
    for(std::size_t row = 0; row < size; ++row){
        for(std::size_t column = 0; column < size; ++column){
            reduced[row * size + column] = matrix[row][column];
        }
    }
    std::vector<std::size_t> row_ids(size);
    std::iota(row_ids.begin(), row_ids.end(), std::size_t{0});
    std::vector<std::size_t> pivot_columns;
    pivot_columns.reserve(size);
    T pivot_product = T(1);
    bool odd_permutation = false;

    for(std::size_t column = 0; column < size; ++column){
        const std::size_t rank = pivot_columns.size();
        std::size_t pivot = rank;
        while(pivot < size && reduced[pivot * size + column] == T{}) ++pivot;
        if(pivot == size) continue;
        if(pivot != rank){
            for(std::size_t entry = 0; entry < size; ++entry){
                std::swap(
                    reduced[pivot * size + entry],
                    reduced[rank * size + entry]
                );
            }
            odd_permutation = !odd_permutation;
            std::swap(row_ids[pivot], row_ids[rank]);
        }

        const T pivot_value = reduced[rank * size + column];
        pivot_product *= pivot_value;
        const T inverse = T(1) / pivot_value;
        inverse_pivots[rank] = inverse;
        for(std::size_t entry = column; entry < size; ++entry){
            reduced[rank * size + entry] *= inverse;
        }
        for(std::size_t row = rank + 1; row < size; ++row){
            const T factor = reduced[row * size + column];
            if(factor == T{}) continue;
            // Keep the elimination factor below the pivot in the same matrix.
            for(std::size_t entry = column + 1; entry < size; ++entry){
                reduced[row * size + entry] -=
                    factor * reduced[rank * size + entry];
            }
        }
        pivot_columns.push_back(column);
    }

    const std::size_t rank = pivot_columns.size();
    std::vector<std::vector<T>> result(size, std::vector<T>(size));
    if(rank + 1 < size) return result;
    if(odd_permutation) pivot_product = -pivot_product;

    if(rank == size){
        adjugate_matrix_detail::solve_full_rank(reduced, inverse_pivots, row_ids, pivot_product, result);
        return result;
    }

    std::vector<bool> is_pivot(size, false);
    for(const std::size_t column: pivot_columns) is_pivot[column] = true;
    std::size_t free_column = 0;
    while(is_pivot[free_column]) ++free_column;

    std::vector<T> right_kernel(size);
    right_kernel[free_column] = T(1);
    for(std::size_t pivot = rank; pivot-- > 0;){
        T value = -reduced[pivot * size + free_column];
        for(std::size_t next = pivot + 1; next < rank; ++next){
            const auto column = pivot_columns[next];
            value -= reduced[pivot * size + column] * right_kernel[column];
        }
        right_kernel[pivot_columns[pivot]] = value;
    }
    std::vector<T> permuted_left_kernel(size), left_kernel(size);
    permuted_left_kernel[rank] = T(1);
    for(std::size_t row = size; row-- > 0;){
        if(row < rank) permuted_left_kernel[row] *= inverse_pivots[row];
        left_kernel[row_ids[row]] = permuted_left_kernel[row];
        for(std::size_t column = 0; column < row; ++column){
            permuted_left_kernel[column] -= permuted_left_kernel[row]
                * reduced[row * size + pivot_columns[column]];
        }
    }

    T scale = pivot_product;
    // Moving the free row to the end adds rank - free_row transpositions.
    // Combined with the cofactor sign, this gives rank + free_column.
    if(((rank + free_column) & 1U) != 0U) scale = -scale;
    for(std::size_t row = 0; row < size; ++row){
        const T row_scale = scale * right_kernel[row];
        for(std::size_t column = 0; column < size; ++column){
            result[row][column] = row_scale * left_kernel[column];
        }
    }
    return result;
}

template<class T, int MAX_ROW, int MAX_COL>
Matrix<T, MAX_ROW, MAX_COL> adjugate_matrix(
    const Matrix<T, MAX_ROW, MAX_COL>& matrix
){
    if(matrix.rows() != matrix.cols())[[unlikely]]{
        throw std::invalid_argument(
            "library assertion fault: square violation (adjugate_matrix)."
        );
    }
    std::vector<std::vector<T>> values(
        static_cast<std::size_t>(matrix.rows()),
        std::vector<T>(static_cast<std::size_t>(matrix.cols()))
    );
    for(int row = 0; row < matrix.rows(); ++row){
        for(int column = 0; column < matrix.cols(); ++column){
            values[static_cast<std::size_t>(row)]
                [static_cast<std::size_t>(column)] = matrix(row, column);
        }
    }
    const auto result = adjugate_matrix(values);
    Matrix<T, MAX_ROW, MAX_COL> fixed_result(matrix.rows(), matrix.cols());
    for(int row = 0; row < matrix.rows(); ++row){
        for(int column = 0; column < matrix.cols(); ++column){
            fixed_result(row, column) = result[static_cast<std::size_t>(row)]
                [static_cast<std::size_t>(column)];
        }
    }
    return fixed_result;
}

#endif  // CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_ELIMINATION_ADJUGATE_MATRIX_HPP_INCLUDED
