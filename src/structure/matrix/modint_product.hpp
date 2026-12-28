#ifndef CPPLIB_SRC_STRUCTURE_MATRIX_MODINT_PRODUCT_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_MATRIX_MODINT_PRODUCT_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <vector>

template<int MOD>
struct Modint;

namespace matrix_detail{

template<class T>
struct modint_modulus : std::integral_constant<int, 0>{};

template<int MOD>
struct modint_modulus<Modint<MOD>> : std::integral_constant<int, MOD>{};

inline bool use_modint_product(int rows, int inner, int columns){
    return inner >= 8 && (columns == 1 || static_cast<std::uint64_t>(rows) * columns >= 64);
}

template<int MOD>
constexpr int modint_block_size(){
    static_assert(MOD > 1);
    constexpr std::uint64_t max_residue = MOD - 1;
    constexpr std::uint64_t max_product = max_residue * max_residue;
    // 前のブロックの剰余と今回の積を足しても 64 ビットに収まる。
    return std::min<std::uint64_t>(
        64, (std::numeric_limits<std::uint64_t>::max() - max_residue) / max_product
    );
}

template<int MOD>
Modint<MOD> dot_modint(
    const Modint<MOD>* row, const Modint<MOD>* column,
    int column_stride, int inner
){
    constexpr int block = modint_block_size<MOD>();
    std::uint64_t sum = 0;
    int start = 0;
    while(inner - start > block){
        for(int j = start; j < start + block; ++j){
            sum += static_cast<std::uint64_t>(row[j].val()) *
                column[static_cast<std::size_t>(j) * column_stride].val();
        }
        sum %= MOD;
        start += block;
    }
    for(int j = start; j < inner; ++j){
        sum += static_cast<std::uint64_t>(row[j].val()) *
            column[static_cast<std::size_t>(j) * column_stride].val();
    }
    return Modint<MOD>::raw(static_cast<int>(sum % MOD));
}

template<int MOD>
void multiply_modint(
    const Modint<MOD>* left, int left_stride,
    const Modint<MOD>* right, int right_stride,
    Modint<MOD>* result, int result_stride,
    int rows, int inner, int columns
){
    if constexpr(MOD > 1){
        // 大きな行列では左辺のゼロを飛ばせる従来の処理を残す。
        if(columns == 1 && (rows < 256 || inner < 32)){
            for(int i = 0; i < rows; ++i){
                const auto* row = left + static_cast<std::size_t>(i) * left_stride;
                result[static_cast<std::size_t>(i) * result_stride] =
                    dot_modint(row, right, right_stride, inner);
            }
            return;
        }
        constexpr int block_size = modint_block_size<MOD>();
        std::vector<std::uint64_t> row(columns);
        for(int i = 0; i < rows; ++i){
            const auto* left_row = left + static_cast<std::size_t>(i) * left_stride;
            auto* result_row = result + static_cast<std::size_t>(i) * result_stride;
            std::fill(row.begin(), row.end(), 0);
            int start = 0;
            while(start < inner){
                const int end = start + std::min(block_size, inner - start);
                for(int k = start; k < end; ++k){
                    const std::uint64_t scale = left_row[k].val();
                    if(scale == 0) continue;
                    const auto* right_row = right + static_cast<std::size_t>(k) * right_stride;
                    for(int j = 0; j < columns; ++j){
                        row[j] += scale * static_cast<std::uint64_t>(right_row[j].val());
                    }
                }
                start = end;
                if(start < inner){
                    for(auto& value: row) value %= MOD;
                }
            }
            for(int j = 0; j < columns; ++j){
                result_row[j] = Modint<MOD>::raw(static_cast<int>(row[j] % MOD));
            }
        }
    }
}

}  // namespace matrix_detail

#endif  // CPPLIB_SRC_STRUCTURE_MATRIX_MODINT_PRODUCT_HPP_INCLUDED
