#ifndef CPPLIB_SRC_STRUCTURE_FENWICK_TREE_FENWICK_BUILD_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_FENWICK_TREE_FENWICK_BUILD_HPP_INCLUDED

#include <cstddef>
#include <type_traits>
#include <vector>

namespace cpplib_detail{
    // row[0] を除き、1 始まりの Fenwick 木を構築する。
    template<class Iterator, class T>
    void build_fenwick_row(Iterator row, const std::vector<T>& values){
        const std::size_t n = values.size();
        if constexpr(std::is_integral_v<T> && !std::is_same_v<T, bool>){
            // 奇数番目から直後の偶数番目への加算を転記と同時に済ませる。
            // 加算順によって中間値が変わるため、符号なしで計算する。
            using U = std::make_unsigned_t<T>;
            for(std::size_t i = 2; i <= n; i += 2){
                row[i - 1] = values[i - 2];
                row[i] = static_cast<T>(static_cast<U>(values[i - 1]) + static_cast<U>(values[i - 2]));
            }
            if(n & 1) row[n] = values.back();
            for(std::size_t i = 2; i <= n; i += 2){
                const std::size_t parent = i + (i & -i);
                if(parent <= n){
                    row[parent] = static_cast<T>(static_cast<U>(row[parent]) + static_cast<U>(row[i]));
                }
            }
        }else{
            // 浮動小数点型などでは元の加算順を保つ。
            for(std::size_t i = 1; i <= n; ++i) row[i] = values[i - 1];
            for(std::size_t i = 1; i <= n; ++i){
                const std::size_t parent = i + (i & -i);
                if(parent > n) continue;
                if constexpr(std::is_same_v<T, bool>){
                    row[parent] = static_cast<T>(row[parent]) + row[i];
                }else{
                    row[parent] += row[i];
                }
            }
        }
    }
} // namespace cpplib_detail

#endif  // CPPLIB_SRC_STRUCTURE_FENWICK_TREE_FENWICK_BUILD_HPP_INCLUDED
