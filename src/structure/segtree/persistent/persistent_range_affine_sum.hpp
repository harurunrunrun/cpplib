#ifndef CPPLIB_SRC_STRUCTURE_SEGTREE_PERSISTENT_PERSISTENT_RANGE_AFFINE_SUM_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_SEGTREE_PERSISTENT_PERSISTENT_RANGE_AFFINE_SUM_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <vector>

template<class T>
class PersistentRangeAffineSum{
    struct Affine{
        T multiplier{1}, addend{};

        bool operator==(const Affine&) const = default;
        bool identity() const{ return multiplier == T{1} && addend == T{}; }
        T apply(const T& sum, int length) const{
            return multiplier * sum + addend * T(length);
        }
        // this を inner の結果に適用する。
        Affine after(const Affine& inner) const{
            if(identity()) return inner;
            if(inner.identity()) return *this;
            return {multiplier * inner.multiplier, multiplier * inner.addend + addend};
        }
    };
    struct Node{ int left = -1, right = -1; T sum{}; Affine lazy{}; };
    int n;
    std::vector<Node> nodes;
    std::vector<int> roots;
    int join(int left, int right){
        nodes.push_back({left, right, nodes[left].sum + nodes[right].sum, {}});
        return static_cast<int>(nodes.size()) - 1;
    }
    int build(const std::vector<T>& a, int l, int r){
        if(r - l == 1){
            nodes.push_back({-1, -1, a[l], {}});
            return static_cast<int>(nodes.size()) - 1;
        }
        const int m = l + (r - l) / 2;
        const int left = build(a, l, m), right = build(a, m, r);
        return join(left, right);
    }
    int apply(int v, int length, const Affine& action){
        if(action.identity()) return v;
        const auto& node = nodes[v];
        nodes.push_back({node.left, node.right, action.apply(node.sum, length), action.after(node.lazy)});
        return static_cast<int>(nodes.size()) - 1;
    }
    int update(int v, int l, int r, int ql, int qr, const Affine& action, const Affine& inherited){
        if(ql <= l && r <= qr) return apply(v, r - l, action.after(inherited));
        const auto child_action = inherited.after(nodes[v].lazy);
        const int m = l + (r - l) / 2;
        const int left = ql < m ? update(nodes[v].left, l, m, ql, qr, action, child_action)
            : apply(nodes[v].left, m - l, child_action);
        const int right = m < qr ? update(nodes[v].right, m, r, ql, qr, action, child_action)
            : apply(nodes[v].right, r - m, child_action);
        return join(left, right);
    }
    int copy(int dst, int src, int l, int r, int ql, int qr, const Affine& dst_action, const Affine& src_action){
        if(dst == src && dst_action == src_action) return apply(dst, r - l, dst_action);
        if(ql <= l && r <= qr) return apply(src, r - l, src_action);
        const auto dst_child_action = dst_action.after(nodes[dst].lazy);
        const auto src_child_action = src_action.after(nodes[src].lazy);
        const int m = l + (r - l) / 2;
        const int left = ql < m
            ? copy(nodes[dst].left, nodes[src].left, l, m, ql, qr, dst_child_action, src_child_action)
            : apply(nodes[dst].left, m - l, dst_child_action);
        const int right = m < qr
            ? copy(nodes[dst].right, nodes[src].right, m, r, ql, qr, dst_child_action, src_child_action)
            : apply(nodes[dst].right, r - m, dst_child_action);
        if(left == nodes[dst].left && right == nodes[dst].right &&
           dst_child_action.identity() && dst_action.identity()) return dst;
        return join(left, right);
    }
    T sum(int v, int l, int r, int ql, int qr) const{
        const auto& node = nodes[v];
        if(ql <= l && r <= qr) return node.sum;
        const int m = l + (r - l) / 2;
        const T result = qr <= m ? sum(node.left, l, m, ql, qr)
            : m <= ql ? sum(node.right, m, r, ql, qr)
            : sum(node.left, l, m, ql, qr) + sum(node.right, m, r, ql, qr);
        return node.lazy.identity() ? result : node.lazy.apply(result, std::min(r, qr) - std::max(l, ql));
    }
    template<class CreateRoot>
    int append_version(CreateRoot create_root){
        const std::size_t checkpoint = nodes.size();
        try{
            roots.push_back(create_root());
        }catch(...){
            nodes.resize(checkpoint);
            throw;
        }
        return versions() - 1;
    }
    void check(int version, int l, int r) const{
        if(version < 0 || version >= versions() || l < 0 || l > r || r > n)
            throw std::out_of_range("persistent affine version or interval");
    }
public:
    explicit PersistentRangeAffineSum(const std::vector<T>& a): n(static_cast<int>(a.size())){
        nodes.reserve(2 * a.size()); roots.push_back(n ? build(a, 0, n) : -1);
    }
    int size() const{ return n; }
    int versions() const{ return static_cast<int>(roots.size()); }
    int affine(int version, int l, int r, const T& a, const T& b){
        check(version, l, r);
        return append_version([&]{
            if(l == r) return roots[version];
            const Affine action{a, b};
            return action.identity() ? roots[version] : update(roots[version], 0, n, l, r, action, {});
        });
    }
    int copy_range(int destination, int source, int l, int r){
        check(destination, l, r); check(source, l, r);
        return append_version([&]{
            const int dst = roots[destination], src = roots[source];
            return l == r || dst == src ? dst : copy(dst, src, 0, n, l, r, {}, {});
        });
    }
    T range_sum(int version, int l, int r) const{
        check(version, l, r);
        return l == r ? T{} : sum(roots[version], 0, n, l, r);
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_SEGTREE_PERSISTENT_PERSISTENT_RANGE_AFFINE_SUM_HPP_INCLUDED
