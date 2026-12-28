#ifndef CPPLIB_SRC_STRUCTURE_SEGTREE_DETAIL_SEGTREE_PRODUCT_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_SEGTREE_DETAIL_SEGTREE_PRODUCT_HPP_INCLUDED

#include <array>
#include <bit>
#include <cstddef>
#include <functional>
#include <limits>

namespace cpplib_detail{
    template<auto Monoid, class Tree>
    typename Tree::value_type segtree_product(
        const Tree& tree, std::size_t base, std::size_t left, std::size_t right
    ){
        if(left == right) return Monoid.e();
        std::size_t l = base + left;
        std::size_t r = base + right;
        // The highest differing bit of the two outside positions gives
        // the most aligned boundary in [l, r]. Neither walk crosses it.
        const std::size_t split = r & ~(std::bit_floor((l - 1) ^ r) - 1);
        typename Tree::value_type suffix = Monoid.e();
        // The lowest set bit gives the length of the next complete block.
        while(r > split){
            const std::size_t node = (r >> std::countr_zero(r)) - 1;
            suffix = Monoid.op(tree[node], suffix);
            r &= r - 1;
        }
        if(l == split) return suffix;
        typename Tree::value_type prefix = Monoid.e();
        while(l < split){
            const std::size_t node = l >> std::countr_zero(l);
            prefix = Monoid.op(prefix, tree[node]);
            l += l & -l;
        }
        return Monoid.op(prefix, suffix);
    }

    // 空の探索範囲と述語の検査は呼び出し側で行う。
    template<auto Monoid, class Tree, class F, class... Args>
    int segtree_max_right(
        const Tree& tree, int base, int size, int left,
        typename Tree::value_type& sum, F& predicate, Args&... args
    ){
        auto accept = [&](int node){
            typename Tree::value_type next = Monoid.op(sum, tree[node]);
            if(!std::invoke(predicate, next, args...)) return false;
            sum = next;
            return true;
        };
        int node = left + base;
        do{
            node >>= std::countr_zero(static_cast<unsigned>(node));
            if(!accept(node)){
                while(node < base){
                    node *= 2;
                    if(accept(node)) ++node;
                }
                return node - base;
            }
            ++node;
        }while(!std::has_single_bit(static_cast<unsigned>(node)));
        return size;
    }

    template<auto Monoid, class Tree, class F, class... Args>
    int segtree_min_left(
        const Tree& tree, int base, int right,
        typename Tree::value_type& sum, F& predicate, Args&... args
    ){
        auto accept = [&](int node){
            typename Tree::value_type next = Monoid.op(tree[node], sum);
            if(!std::invoke(predicate, next, args...)) return false;
            sum = next;
            return true;
        };
        unsigned node = static_cast<unsigned>(right) + base;
        do{
            // 右端が木の末尾なら根で止める。
            node = (node >> std::countr_zero(node)) - 1;
            if(node == 0) node = 1;
            if(!accept(node)){
                while(node < static_cast<unsigned>(base)){
                    node = 2 * node + 1;
                    if(accept(node)) --node;
                }
                return static_cast<int>(node + 1 - base);
            }
        }while(!std::has_single_bit(node));
        return 0;
    }

    // 可換モノイドの矩形積では、各行ノードで同じ列の分解を再利用する。
    template<auto Monoid, class Read>
    auto segtree_product_2d(int top, int bottom, int left, int right, Read read){
        if(top == bottom || left == right) return Monoid.e();
        constexpr int capacity = 2 * std::numeric_limits<int>::digits;
        std::array<int, capacity> columns;
        int front = 0, back = capacity;
        while(left < right){
            if(left & 1) columns[front++] = left++;
            if(right & 1) columns[--back] = --right;
            left >>= 1;
            right >>= 1;
        }
        auto result = Monoid.e();
        auto append = [&](int row){
            auto prefix = Monoid.e();
            auto suffix = Monoid.e();
            for(int i = 0; i < front; ++i){
                prefix = Monoid.op(prefix, read(row, columns[i]));
            }
            for(int i = capacity - 1; i >= back; --i){
                suffix = Monoid.op(read(row, columns[i]), suffix);
            }
            result = Monoid.op(result, Monoid.op(prefix, suffix));
        };
        while(top < bottom){
            if(top & 1) append(top++);
            if(bottom & 1) append(--bottom);
            top >>= 1;
            bottom >>= 1;
        }
        return result;
    }
} // namespace cpplib_detail

#endif  // CPPLIB_SRC_STRUCTURE_SEGTREE_DETAIL_SEGTREE_PRODUCT_HPP_INCLUDED
