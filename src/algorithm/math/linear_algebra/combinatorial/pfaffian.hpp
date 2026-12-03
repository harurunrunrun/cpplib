#ifndef CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_COMBINATORIAL_PFAFFIAN_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_COMBINATORIAL_PFAFFIAN_HPP_INCLUDED

#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../../../structure/matrix/matrix.hpp"

namespace pfaffian_detail{

template<class T>
void validate_alternating_matrix(const std::vector<std::vector<T>>& matrix){
    const std::size_t size = matrix.size();
    if(size % 2 != 0)[[unlikely]]{
        throw std::invalid_argument(
            "library assertion fault: odd size (pfaffian)."
        );
    }
    for(const auto& row: matrix){
        if(row.size() != size)[[unlikely]]{
            throw std::invalid_argument(
                "library assertion fault: square violation (pfaffian)."
            );
        }
    }
    for(std::size_t row = 0; row < size; ++row){
        if(matrix[row][row] != T{})[[unlikely]]{
            throw std::invalid_argument(
                "library assertion fault: diagonal violation (pfaffian)."
            );
        }
        for(std::size_t column = row + 1; column < size; ++column){
            if(matrix[column][row] != -matrix[row][column])[[unlikely]]{
                throw std::invalid_argument(
                    "library assertion fault: alternating violation (pfaffian)."
                );
            }
        }
    }
}

}  // namespace pfaffian_detail

template<class T>
T pfaffian(std::vector<std::vector<T>> matrix){
    pfaffian_detail::validate_alternating_matrix(matrix);
    const std::size_t size = matrix.size();
    T result = T(1);
    for(std::size_t first = 0; first < size; first += 2){
        std::size_t pivot = first + 1;
        while(pivot < size && matrix[first][pivot] == T{}) ++pivot;
        if(pivot == size) return T{};
        if(pivot != first + 1){
            const std::size_t second = first + 1;
            std::swap(matrix[first][second], matrix[first][pivot]);
            // Exchange indices using the upper triangle of the alternating matrix.
            for(std::size_t index = second + 1; index < pivot; ++index){
                const T prior = matrix[second][index];
                matrix[second][index] = -matrix[index][pivot];
                matrix[index][pivot] = -prior;
            }
            matrix[second][pivot] = -matrix[second][pivot];
            for(std::size_t index = pivot + 1; index < size; ++index){
                std::swap(matrix[second][index], matrix[pivot][index]);
            }
            result = -result;
        }

        const T pivot_value = matrix[first][first + 1];
        result *= pivot_value;
        const T inverse = T(1) / pivot_value;
        const auto& first_row = matrix[first];
        const auto& second_row = matrix[first + 1];
        for(std::size_t row = first + 2; row < size; ++row){
            if(first_row[row] == T{} && second_row[row] == T{}) continue;
            const T first_factor = first_row[row] * inverse;
            const T second_factor = second_row[row] * inverse;
            for(std::size_t column = row + 1; column < size; ++column){
                matrix[row][column] -= first_factor * second_row[column]
                    - second_factor * first_row[column];
            }
        }
    }
    return result;
}

template<class T, int MAX_ROW, int MAX_COL>
T pfaffian(const Matrix<T, MAX_ROW, MAX_COL>& matrix){
    if(matrix.rows() != matrix.cols())[[unlikely]]{
        throw std::invalid_argument(
            "library assertion fault: square violation (pfaffian)."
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
    return pfaffian(std::move(values));
}

#endif  // CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_COMBINATORIAL_PFAFFIAN_HPP_INCLUDED
