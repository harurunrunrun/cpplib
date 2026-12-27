#ifndef CPPLIB_SRC_STRUCTURE_SEGTREE_DETAIL_DYNAMIC_SEGTREE_TRAVERSAL_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_SEGTREE_DETAIL_DYNAMIC_SEGTREE_TRAVERSAL_HPP_INCLUDED

#include <array>
#include <bit>
#include <cstddef>
#include <functional>
#include <type_traits>

namespace cpplib_detail{

// 添字範囲が 2^62 未満なので、根と葉を含めても最大 63 ノード。
struct DynamicSegtreePath{
    std::array<int, 63> nodes;
    std::array<bool, 62> right;
    int size = 0;
    int missing = 0;

    DynamicSegtreePath(const auto& tree, int node, long long length, long long index){
        long long lo = 0, hi = length;
        while(true){
            nodes[size++] = node;
            if(node == -1) ++missing;
            if(hi - lo == 1) break;
            const long long mid = lo + (hi - lo) / 2;
            const bool go_right = mid <= index;
            right[size - 1] = go_right;
            if(node != -1){
                const auto& current = *tree[node];
                node = go_right ? current.right : current.left;
            }
            if(go_right) lo = mid;
            else hi = mid;
        }
    }
};

// 更新単位で拡張しても、1 要素ずつ倍増させる場合と同じ容量に揃える。
inline void ensure_dynamic_segtree_storage(auto& storage, std::size_t needed){
    if(needed > storage.capacity()) storage.reserve(std::bit_ceil(needed));
    storage.ensure(needed);
}

// 二次元の一点更新では、すべての行ノードで同じ列の分岐を使う。
struct DynamicSegtreeColumnPath{
    std::array<bool, 62> right;
    int size = 1;

    DynamicSegtreeColumnPath(long long width, long long column){
        long long lo = 0, hi = width;
        while(hi - lo > 1){
            const long long mid = lo + (hi - lo) / 2;
            right[size - 1] = mid <= column;
            if(column < mid) hi = mid;
            else lo = mid;
            ++size;
        }
    }

    int leaf(const auto& tree, int node) const{
        for(int i = 0; i + 1 < size && node != -1; ++i){
            const auto& current = *tree[node];
            node = right[i] ? current.right : current.left;
        }
        return node;
    }
};

// 呼び出し側で範囲を検査し、空区間を除いてから探索する。
template<auto Monoid>
struct DynamicSegtreeQuery{
    using S = typename std::remove_cvref_t<decltype(Monoid)>::S;

    static S prod(
        const auto& tree, int node, long long left, long long right,
        long long query_left, long long query_right
    ){
        while(node != -1){
            const auto& current = *tree[node];
            if(query_left <= left && right <= query_right) return current.value;
            const long long middle = left + (right - left) / 2;
            if(query_right <= middle){
                node = current.left;
                right = middle;
            }else if(middle <= query_left){
                node = current.right;
                left = middle;
            }else{
                return Monoid.op(
                    prod(tree, current.left, left, middle, query_left, query_right),
                    prod(tree, current.right, middle, right, query_left, query_right)
                );
            }
        }
        return Monoid.e();
    }

    static S prod_2d(
        const auto& rows, const auto& columns, int node,
        long long top, long long bottom, long long width,
        long long rb, long long re, long long cb, long long ce
    ){
        while(node != -1){
            const auto& current = *rows[node];
            if(rb <= top && bottom <= re){
                return prod(columns, current.columns, 0, width, cb, ce);
            }
            const long long middle = top + (bottom - top) / 2;
            if(re <= middle){
                node = current.left;
                bottom = middle;
            }else if(middle <= rb){
                node = current.right;
                top = middle;
            }else{
                return Monoid.op(
                    prod_2d(rows, columns, current.left, top, middle, width, rb, re, cb, ce),
                    prod_2d(rows, columns, current.right, middle, bottom, width, rb, re, cb, ce)
                );
            }
        }
        return Monoid.e();
    }

    // 両方の子を調べる場合だけ再帰し、片側だけならそのまま降りる。
    template<class Tree, class F, class... Args>
    static long long max_right(
        const Tree& tree, int node, long long left, long long right,
        long long query_left, S& sum, F& predicate, Args&... args
    ){
        while(node != -1){
            const auto& current = *tree[node];
            if(query_left <= left){
                S next = Monoid.op(sum, S(current.value));
                if(std::invoke(predicate, next, args...)){ sum = next; return -1; }
                if(right - left == 1) return left;
            }
            const long long middle = left + (right - left) / 2;
            if(query_left < middle && current.left != -1){
                if(current.right == -1){
                    right = middle;
                    node = current.left;
                    continue;
                }
                const long long result = max_right(
                    tree, current.left, left, middle, query_left, sum, predicate, args...
                );
                if(result != -1) return result;
            }
            left = middle;
            node = current.right;
        }
        return -1;
    }

    template<class Tree, class F, class... Args>
    static long long min_left(
        const Tree& tree, int node, long long left, long long right,
        long long query_right, S& sum, F& predicate, Args&... args
    ){
        while(node != -1){
            const auto& current = *tree[node];
            if(right <= query_right){
                S next = Monoid.op(S(current.value), sum);
                if(std::invoke(predicate, next, args...)){ sum = next; return -1; }
                if(right - left == 1) return right;
            }
            const long long middle = left + (right - left) / 2;
            if(middle < query_right && current.right != -1){
                if(current.left == -1){
                    left = middle;
                    node = current.right;
                    continue;
                }
                const long long result = min_left(
                    tree, current.right, middle, right, query_right, sum, predicate, args...
                );
                if(result != -1) return result;
            }
            right = middle;
            node = current.left;
        }
        return -1;
    }
};

// 部分永続版だけは、子の番号と指定した版の値を別々に取得する。
template<auto Monoid>
struct DynamicLazySegtreeQuery{
    using S = typename std::remove_cvref_t<decltype(Monoid)>::S;
    using T = typename std::remove_cvref_t<decltype(Monoid)>::T;
    struct Node{
        int left, right;
        const S& value;
        const T& lazy;
    };

    // 未生成でも区間長が演算に影響する。片側だけなら分割位置の計算だけを進める。
    static S prod_empty(
        long long left, long long right, long long begin, long long end, const T& carry
    ){
        while(end - begin > 1 && (begin != left || end != right)){
            const long long middle = left + (right - left) / 2;
            if(end <= middle) right = middle;
            else if(middle <= begin) left = middle;
            else{
                const S a = prod_empty(left, middle, begin, middle, carry);
                const S b = prod_empty(middle, right, middle, end, carry);
                return Monoid.op(a, middle - begin, b, end - middle);
            }
        }
        return Monoid.mapping(carry, Monoid.e(), end - begin);
    }

    // 空でない検索区間を各ノードの範囲に切り詰めて渡す。
    static S prod(
        const auto& read, int node, long long left, long long right,
        long long begin, long long end, const T& carry
    ){
        if(node == -1) return prod_empty(left, right, begin, end, carry);
        const auto& current = read(node);
        if(begin == left && right == end) return Monoid.mapping(carry, current.value, right - left);
        const T next = Monoid.composition(carry, current.lazy);
        const long long middle = left + (right - left) / 2;
        if(end <= middle) return prod(read, current.left, left, middle, begin, end, next);
        if(middle <= begin) return prod(read, current.right, middle, right, begin, end, next);
        const S a = prod(read, current.left, left, middle, begin, middle, next);
        const S b = prod(read, current.right, middle, right, middle, end, next);
        return Monoid.op(a, middle - begin, b, end - middle);
    }
};

} // namespace cpplib_detail

#endif  // CPPLIB_SRC_STRUCTURE_SEGTREE_DETAIL_DYNAMIC_SEGTREE_TRAVERSAL_HPP_INCLUDED
