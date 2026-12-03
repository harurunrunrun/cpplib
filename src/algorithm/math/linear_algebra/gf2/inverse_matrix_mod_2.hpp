#ifndef CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_GF2_INVERSE_MATRIX_MOD_2_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_GF2_INVERSE_MATRIX_MOD_2_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <bitset>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>
#include "../elimination/gaussian_elimination.hpp"

namespace inverse_matrix_mod_2_detail{

template<std::size_t MAX_SIZE>
bool eliminate_blocks(std::vector<std::bitset<MAX_SIZE>>& left,
    std::vector<std::bitset<MAX_SIZE>>& right, std::size_t size){
    constexpr std::size_t block = 6;
    std::vector<std::bitset<MAX_SIZE>> combinations_left(1U << block);
    std::vector<std::bitset<MAX_SIZE>> combinations_right(1U << block);
    const auto add_row = [&](std::size_t to, std::size_t from){
        left[to] ^= left[from];
        right[to] ^= right[from];
    };
    for(std::size_t first = 0; first < size; first += block){
        const std::size_t width = std::min(block, size - first);
        const auto pattern = [&](std::size_t row){
            return gf2_block_internal::subset_index(left[row], first, width);
        };
        std::array<unsigned, block> pivots{};
        for(std::size_t index = 0; index < width; ++index){
            const std::size_t slot = first + index;
            const unsigned bit = 1U << index;
            std::size_t pivot = slot;
            for(; pivot < size; ++pivot){
                unsigned bits = pattern(pivot);
                for(std::size_t prior = 0; prior < index; ++prior){
                    if(bits & (1U << prior)) bits ^= pivots[prior];
                }
                if(bits & bit) break;
            }
            if(pivot == size) return false;
            if(pivot != slot){
                std::swap(left[pivot], left[slot]);
                std::swap(right[pivot], right[slot]);
            }
            for(std::size_t prior = 0; prior < index; ++prior){
                if(left[slot][first + prior]) add_row(slot, first + prior);
            }
            pivots[index] = pattern(slot);
        }

        // Make the pivot columns an identity block before indexing combinations.
        for(std::size_t column = width; column-- > 0;){
            for(std::size_t row = 0; row < column; ++row){
                if(left[first + row][first + column]) add_row(first + row, first + column);
            }
        }
        for(unsigned mask = 1; mask < (1U << width); ++mask){
            const auto row = first + std::countr_zero(mask);
            const auto rest = mask & (mask - 1);
            combinations_left[mask] = combinations_left[rest] ^ left[row];
            combinations_right[mask] = combinations_right[rest] ^ right[row];
        }
        const auto finish_row = [&](std::size_t row){
            const unsigned mask = pattern(row);
            if(mask != 0){
                left[row] ^= combinations_left[mask];
                right[row] ^= combinations_right[mask];
            }
        };
        for(std::size_t row = 0; row < first; ++row) finish_row(row);
        for(std::size_t row = first + width; row < size; ++row) finish_row(row);
    }
    return true;
}

} // namespace inverse_matrix_mod_2_detail

template<std::size_t MAX_SIZE>
std::optional<std::vector<std::bitset<MAX_SIZE>>> inverse_matrix_mod_2(
    std::vector<std::bitset<MAX_SIZE>> matrix,
    std::size_t size
){
    if(size > MAX_SIZE || matrix.size() != size)[[unlikely]]{
        throw std::invalid_argument(
            "library assertion fault: shape violation (inverse_matrix_mod_2)."
        );
    }

    std::vector<std::bitset<MAX_SIZE>> inverse(size);
    for(std::size_t row = 0; row < size; ++row) inverse[row].set(row);
    if(gf2_block_internal::use_subset_table(matrix, size)){
        if(!inverse_matrix_mod_2_detail::eliminate_blocks(matrix, inverse, size)) return std::nullopt;
        return inverse;
    }

    for(std::size_t column = 0; column < size; ++column){
        std::size_t pivot = column;
        while(pivot < size && !matrix[pivot].test(column)) ++pivot;
        if(pivot == size) return std::nullopt;
        if(pivot != column){
            std::swap(matrix[pivot], matrix[column]);
            std::swap(inverse[pivot], inverse[column]);
        }
        for(std::size_t row = column + 1; row < size; ++row){
            if(matrix[row].test(column)){
                matrix[row] ^= matrix[column];
                inverse[row] ^= inverse[column];
            }
        }
    }

    for(std::size_t column = size; column-- > 0;){
        for(std::size_t row = 0; row < column; ++row){
            if(matrix[row].test(column)){
                matrix[row] ^= matrix[column];
                inverse[row] ^= inverse[column];
            }
        }
    }
    return inverse;
}

inline std::optional<std::vector<std::vector<bool>>> inverse_matrix_mod_2(
    const std::vector<std::vector<bool>>& input, std::size_t size
){
    if(input.size() != size) throw std::invalid_argument("GF(2) inverse shape");
    auto matrix = gf2_dynamic_internal::pack(input, size);
    for(std::size_t row = 0; row < size; ++row){
        matrix[row].resize((size * 2 + 63) / 64);
        matrix[row][(size + row) / 64] |= std::uint64_t(1) << ((size + row) % 64);
    }
    if(gf2_dynamic_internal::eliminate(matrix, size, true).size() != size) return std::nullopt;
    std::vector<std::vector<bool>> result(size, std::vector<bool>(size));
    for(std::size_t row = 0; row < size; ++row)
        for(std::size_t column = 0; column < size; ++column)
            result[row][column] = gf2_dynamic_internal::bit(matrix[row], size + column);
    return result;
}
inline std::optional<std::vector<std::vector<bool>>> inverse_matrix_mod_2(
    const std::vector<std::vector<bool>>& input
){ return inverse_matrix_mod_2(input, input.size()); }

#endif  // CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_GF2_INVERSE_MATRIX_MOD_2_HPP_INCLUDED
