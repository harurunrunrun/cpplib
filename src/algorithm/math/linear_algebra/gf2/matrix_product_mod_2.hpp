#ifndef CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_GF2_MATRIX_PRODUCT_MOD_2_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_GF2_MATRIX_PRODUCT_MOD_2_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <stdexcept>
#include <vector>
#include "../elimination/gaussian_elimination.hpp"

namespace matrix_product_mod_2_detail{

template<class Row>
bool use_subset_table(const std::vector<Row>& lhs, std::size_t inner_size){
    if(lhs.size() < 96 || inner_size < 32) return false;
    constexpr std::size_t sample_rows = 8, sample_columns = 16;
    const std::size_t row_step = lhs.size() / sample_rows;
    const std::size_t column_step = inner_size / sample_columns;
    int ones = 0;
    for(std::size_t i = 0; i < sample_rows; ++i){
        const auto& row = lhs[i * row_step];
        for(std::size_t j = 0; j < sample_columns; ++j){
            ones += row[j * column_step + i % column_step];
        }
    }
    return ones >= static_cast<int>(sample_rows * sample_columns / 3);
}

inline int subset_table_block_size(std::size_t rows){
    return std::min(8, static_cast<int>(std::bit_width(rows)) - 3);
}

template<class Row>
unsigned subset_index(const Row& row, std::size_t start, std::size_t length){
    unsigned pattern = 0;
    for(std::size_t bit = 0; bit < length; ++bit){
        pattern |= static_cast<unsigned>(row[start + bit]) << bit;
    }
    return pattern;
}

template<std::size_t MAX_INNER, std::size_t MAX_COLUMNS>
void multiply_with_subset_table(
    const std::vector<std::bitset<MAX_INNER>>& lhs,
    const std::vector<std::bitset<MAX_COLUMNS>>& rhs,
    std::size_t inner_size,
    std::vector<std::bitset<MAX_COLUMNS>>& result
){
    const int block_size = subset_table_block_size(lhs.size());
    std::vector<std::bitset<MAX_COLUMNS>> table(std::size_t{1} << block_size);
    for(std::size_t start = 0; start < inner_size; start += block_size){
        const std::size_t length = std::min<std::size_t>(block_size, inner_size - start);
        const unsigned patterns = 1U << length;
        for(unsigned pattern = 1; pattern < patterns; ++pattern){
            table[pattern] = table[pattern & (pattern - 1)] ^
                             rhs[start + std::countr_zero(pattern)];
        }
        for(std::size_t row = 0; row < lhs.size(); ++row){
            const unsigned pattern = subset_index(lhs[row], start, length);
            if(pattern != 0) result[row] ^= table[pattern];
        }
    }
}

inline void multiply_with_subset_table(
    const std::vector<std::vector<bool>>& lhs,
    const gf2_dynamic_internal::PackedMatrix& rhs,
    std::size_t inner_size,
    std::size_t result_columns,
    std::vector<std::vector<bool>>& result
){
    const int block_size = subset_table_block_size(lhs.size());
    const std::vector<std::uint64_t> empty_row(rhs.front().size());
    gf2_dynamic_internal::PackedMatrix table(std::size_t{1} << block_size, empty_row);
    gf2_dynamic_internal::PackedMatrix product(lhs.size(), empty_row);
    for(std::size_t start = 0; start < inner_size; start += block_size){
        const std::size_t length = std::min<std::size_t>(block_size, inner_size - start);
        const unsigned patterns = 1U << length;
        for(unsigned pattern = 1; pattern < patterns; ++pattern){
            const auto& base = table[pattern & (pattern - 1)];
            const auto& append = rhs[start + std::countr_zero(pattern)];
            std::transform(base.begin(), base.end(), append.begin(),
                           table[pattern].begin(), std::bit_xor<>{});
        }
        for(std::size_t row = 0; row < lhs.size(); ++row){
            const unsigned pattern = subset_index(lhs[row], start, length);
            if(pattern == 0) continue;
            auto& target = product[row];
            std::transform(target.begin(), target.end(), table[pattern].begin(),
                           target.begin(), std::bit_xor<>{});
        }
    }
    for(std::size_t i = 0; i < lhs.size(); ++i){
        for(std::size_t j = 0; j < result_columns; ++j){
            result[i][j] = gf2_dynamic_internal::bit(product[i], j);
        }
    }
}

}  // namespace matrix_product_mod_2_detail

template<std::size_t MAX_INNER, std::size_t MAX_COLUMNS>
std::vector<std::bitset<MAX_COLUMNS>> matrix_product_mod_2(
    const std::vector<std::bitset<MAX_INNER>>& lhs,
    const std::vector<std::bitset<MAX_COLUMNS>>& rhs,
    std::size_t inner_size,
    std::size_t result_columns
){
    if(inner_size > MAX_INNER || result_columns > MAX_COLUMNS ||
       rhs.size() != inner_size)[[unlikely]]{
        throw std::invalid_argument(
            "library assertion fault: shape violation (matrix_product_mod_2)."
        );
    }

    std::vector<std::bitset<MAX_COLUMNS>> result(lhs.size());
    if(inner_size == 0 || result_columns == 0) return result;

    if(MAX_COLUMNS > 128 && matrix_product_mod_2_detail::use_subset_table(lhs, inner_size)){
        matrix_product_mod_2_detail::multiply_with_subset_table(lhs, rhs, inner_size, result);
    }else{
        for(std::size_t row = 0; row < lhs.size(); ++row){
            for(std::size_t column = 0; column < inner_size; ++column){
                if(lhs[row][column]) result[row] ^= rhs[column];
            }
        }
    }
    if(result_columns < MAX_COLUMNS){
        std::bitset<MAX_COLUMNS> active_columns;
        active_columns.set();
        active_columns >>= MAX_COLUMNS - result_columns;
        for(auto& row: result) row &= active_columns;
    }
    return result;
}

inline std::vector<std::vector<bool>> matrix_product_mod_2(
    const std::vector<std::vector<bool>>& lhs, const std::vector<std::vector<bool>>& rhs,
    std::size_t inner_size, std::size_t result_columns
){
    if(rhs.size() != inner_size) throw std::invalid_argument("GF(2) product shape");
    const auto right = gf2_dynamic_internal::pack(rhs, result_columns);
    for(const auto& row: lhs){
        if(row.size() < inner_size) throw std::invalid_argument("GF(2) product shape");
    }
    std::vector<std::vector<bool>> result(lhs.size(), std::vector<bool>(result_columns));
    if(result_columns >= 128 && matrix_product_mod_2_detail::use_subset_table(lhs, inner_size)){
        matrix_product_mod_2_detail::multiply_with_subset_table(
            lhs, right, inner_size, result_columns, result
        );
        return result;
    }
    if(inner_size == 0 || result_columns == 0) return result;
    std::vector<std::uint64_t> row(right.front().size());
    for(std::size_t i = 0; i < lhs.size(); ++i){
        std::fill(row.begin(), row.end(), 0);
        for(std::size_t j = 0; j < inner_size; ++j) if(lhs[i][j])
            for(std::size_t word = 0; word < row.size(); ++word) row[word] ^= right[j][word];
        for(std::size_t j = 0; j < result_columns; ++j) result[i][j] = gf2_dynamic_internal::bit(row, j);
    }
    return result;
}
inline std::vector<std::vector<bool>> matrix_product_mod_2(
    const std::vector<std::vector<bool>>& lhs, const std::vector<std::vector<bool>>& rhs
){
    return matrix_product_mod_2(lhs, rhs, rhs.size(), rhs.empty() ? 0 : rhs.front().size());
}

#endif  // CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_GF2_MATRIX_PRODUCT_MOD_2_HPP_INCLUDED
