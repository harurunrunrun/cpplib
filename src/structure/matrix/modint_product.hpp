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
    return inner >= 32 && static_cast<std::uint64_t>(rows) * columns >= 256;
}

template<int MOD>
void multiply_modint(
    const Modint<MOD>* left, int left_stride,
    const Modint<MOD>* right, int right_stride,
    Modint<MOD>* result, int result_stride,
    int rows, int inner, int columns
){
    if constexpr(MOD > 1){
        constexpr std::uint64_t max_residue = MOD - 1;
        constexpr std::uint64_t max_product = max_residue * max_residue;
        // 前のブロックの剰余と今回の積を足しても 64 ビットに収まる。
        constexpr int block_size = std::min<std::uint64_t>(
            64, (std::numeric_limits<std::uint64_t>::max() - max_residue) / max_product
        );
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
