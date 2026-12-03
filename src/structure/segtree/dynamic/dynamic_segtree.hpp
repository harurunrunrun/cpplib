#ifndef CPPLIB_SRC_STRUCTURE_SEGTREE_DYNAMIC_DYNAMIC_SEGTREE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_SEGTREE_DYNAMIC_DYNAMIC_SEGTREE_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <functional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "../../array/static_or_vector.hpp"
#include "../../types/monoid/monoid.hpp"

namespace dynamic_segtree_detail{

template<long long MAX_SIZE>
struct Extent{
protected:
    static constexpr long long extent(){ return MAX_SIZE; }
};

template<>
struct Extent<-1>{
    long long limit_ = 0;

protected:
    long long extent() const{ return limit_; }
};

} // namespace dynamic_segtree_detail

template<auto Monoid, long long MAX_SIZE = -1>
struct DynamicSegtree: dynamic_segtree_detail::Extent<MAX_SIZE>{
    static_assert(MAX_SIZE == -1 || (0 < MAX_SIZE && MAX_SIZE < 0x3FFFFFFFFFFFFFFFLL));
    using S = typename std::remove_cvref_t<decltype(Monoid)>::S;

private:
    struct Node{
        long long first, last;
        int left, right;
        S value;
    };
    std::vector<Node> nodes;
    int root = -1;

    static int branching_level(long long first, long long last){
        return std::bit_width(static_cast<unsigned long long>(first ^ last));
    }

    int append(Node node){
        const int index = cpplib_detail::checked_int_size(nodes.size() + 1) - 1;
        nodes.push_back(std::move(node));
        return index;
    }

    Node branch(int left, int right) const{
        return {nodes[left].first, nodes[right].last, left, right,
                Monoid.op(nodes[left].value, nodes[right].value)};
    }

    int set_node(int index, long long key, const S& value){
        if(index == -1) return append({key, key, -1, -1, value});
        const auto first = nodes[index].first;
        const auto last = nodes[index].last;
        const int height = branching_level(first, last);
        if((key < first || last < key) && branching_level(first, key) > height){
            // 共通の上位ビットが減る位置にだけ分岐を追加する。
            const bool at_left = key < first;
            const int leaf = append({key, key, -1, -1, value});
            try{
                return append(at_left ? branch(leaf, index) : branch(index, leaf));
            }catch(...){
                nodes.pop_back();
                throw;
            }
        }
        if(height == 0){
            nodes[index].value = value;
            return index;
        }
        const bool to_right = (key >> (height - 1)) & 1LL;
        const int updated = set_node(to_right ? nodes[index].right : nodes[index].left, key, value);
        auto& node = nodes[index];
        const int left = to_right ? node.left : updated;
        const int right = to_right ? updated : node.right;
        node.value = Monoid.op(nodes[left].value, nodes[right].value);
        if(to_right){
            node.right = updated;
            if(last < key) node.last = key;
        }else{
            node.left = updated;
            if(key < first) node.first = key;
        }
        return index;
    }

    S prefix_product(int index, long long right) const{
        const auto& node = nodes[index];
        if(node.last < right) return node.value;
        if(right <= nodes[node.right].first) return prefix_product(node.left, right);
        return Monoid.op(nodes[node.left].value, prefix_product(node.right, right));
    }

    S suffix_product(int index, long long left) const{
        const auto& node = nodes[index];
        if(left <= node.first) return node.value;
        if(nodes[node.left].last < left) return suffix_product(node.right, left);
        return Monoid.op(suffix_product(node.left, left), nodes[node.right].value);
    }

    S range_product(int index, long long left, long long right) const{
        while(true){
            const auto& node = nodes[index];
            if(node.last < left || right <= node.first) return Monoid.e();
            if(left <= node.first && node.last < right) return node.value;
            if(nodes[node.left].last < left) index = node.right;
            else if(right <= nodes[node.right].first) index = node.left;
            else return Monoid.op(suffix_product(node.left, left), prefix_product(node.right, right));
        }
    }

    long long find_right(int index, long long left, S& accumulated, auto& predicate, auto&... args) const{
        const auto& node = nodes[index];
        if(node.last < left) return -1;
        if(left <= node.first){
            S next = Monoid.op(accumulated, node.value);
            if(std::invoke(predicate, next, args...)){
                accumulated = next;
                return -1;
            }
            if(node.left == -1) return node.first;
        }
        const auto result = find_right(node.left, left, accumulated, predicate, args...);
        return result >= 0 ? result : find_right(node.right, left, accumulated, predicate, args...);
    }

    long long find_left(int index, long long right, S& accumulated, auto& predicate, auto&... args) const{
        const auto& node = nodes[index];
        if(right <= node.first) return -1;
        if(node.last < right){
            S next = Monoid.op(node.value, accumulated);
            if(std::invoke(predicate, next, args...)){
                accumulated = next;
                return -1;
            }
            if(node.right == -1) return node.first + 1;
        }
        const auto result = find_left(node.right, right, accumulated, predicate, args...);
        return result >= 0 ? result : find_left(node.left, right, accumulated, predicate, args...);
    }

public:
    explicit DynamicSegtree() = default;

    explicit DynamicSegtree(long long n) requires(MAX_SIZE == -1){
        reset_size(n);
    }

    DynamicSegtree(const DynamicSegtree&) = delete;
    DynamicSegtree& operator=(const DynamicSegtree&) = delete;

    long long size() const requires(MAX_SIZE == -1){ return this->extent(); }

    void reset_size(long long n) requires(MAX_SIZE == -1){
        if(n < 0 || n >= 0x3FFFFFFFFFFFFFFFLL) throw std::length_error("segment tree size");
        nodes.clear();
        root = -1;
        this->limit_ = n;
    }

    void set(long long k, const S& x){
        if(k < 0 || this->extent() <= k)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (set).");
        }
        root = set_node(root, k, x);
    }

    S get(long long k) const{
        if(k < 0 || this->extent() <= k)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (get).");
        }
        int index = root;
        while(index != -1){
            const auto& node = nodes[index];
            if(k < node.first || node.last < k) return Monoid.e();
            if(node.left == -1) return node.value;
            index = k < nodes[node.right].first ? node.left : node.right;
        }
        return Monoid.e();
    }

    S prod(long long l, long long r) const{
        if(l < 0 || l > r || this->extent() < r)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (prod).");
        }
        return root == -1 || l == r ? Monoid.e() : range_product(root, l, r);
    }

    S all_prod() const{
        return root == -1 ? Monoid.e() : nodes[root].value;
    }

    long long max_right(long long l, auto f, auto&&... args) const{
        const auto n = this->extent();
        if(l < 0 || n < l)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (max_right).");
        }
        if(!std::invoke(f, Monoid.e(), args...))[[unlikely]]{
            throw std::runtime_error("library assertion fault: f(e) must be true (max_right).");
        }
        if(root == -1 || l == n) return n;
        S accumulated = Monoid.e();
        const auto result = find_right(root, l, accumulated, f, args...);
        return result >= 0 ? result : n;
    }

    long long min_left(long long r, auto f, auto&&... args) const{
        if(r < 0 || this->extent() < r)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (min_left).");
        }
        if(!std::invoke(f, Monoid.e(), args...))[[unlikely]]{
            throw std::runtime_error("library assertion fault: f(e) must be true (min_left).");
        }
        if(root == -1 || r == 0) return 0;
        S accumulated = Monoid.e();
        return std::max(0LL, find_left(root, r, accumulated, f, args...));
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_SEGTREE_DYNAMIC_DYNAMIC_SEGTREE_HPP_INCLUDED
