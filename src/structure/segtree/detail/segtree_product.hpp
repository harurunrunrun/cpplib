#ifndef CPPLIB_SRC_STRUCTURE_SEGTREE_DETAIL_SEGTREE_PRODUCT_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_SEGTREE_DETAIL_SEGTREE_PRODUCT_HPP_INCLUDED

#include <bit>
#include <cstddef>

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
} // namespace cpplib_detail

#endif  // CPPLIB_SRC_STRUCTURE_SEGTREE_DETAIL_SEGTREE_PRODUCT_HPP_INCLUDED
