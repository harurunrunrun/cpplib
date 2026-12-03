#ifndef CPPLIB_SRC_STRUCTURE_SEGTREE_DYNAMIC_DYNAMIC_LAZYSEGTREE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_SEGTREE_DYNAMIC_DYNAMIC_LAZYSEGTREE_HPP_INCLUDED
#include <algorithm>
#include <deque>
#include <functional>
#include <new>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>
#include "../../types/monoid/monoid_act_len.hpp"

template<auto Monoid, long long MAX_SIZE = -1>
struct DynamicLazySegtree{
    static_assert(MAX_SIZE == -1 || (0 < MAX_SIZE && MAX_SIZE < 0x3FFFFFFFFFFFFFFF));
    using S = typename std::remove_cvref_t<decltype(Monoid)>::S;
    using T = typename std::remove_cvref_t<decltype(Monoid)>::T;

    private:
        using Action = std::optional<T>;

        struct Node{
            S val = Monoid.e();
            Action lazy;
            Node* left = nullptr;
            Node* right = nullptr;
        };

        static constexpr bool store_in_blocks = sizeof(Node) <= 4096 &&
            (std::is_move_constructible_v<Node> || std::is_copy_constructible_v<Node>);
        static constexpr std::size_t block_size = 16384 / sizeof(Node);
        std::conditional_t<store_in_blocks, std::vector<std::vector<Node>>, std::deque<Node>> nodes;
        Node* root;
        long long _n;

        Node* make_node(){
            if constexpr(store_in_blocks){
                if(nodes.empty() || nodes.back().size() == nodes.back().capacity()){
                    const std::size_t capacity = nodes.empty()
                        ? std::max(std::size_t{1}, std::size_t{512} / sizeof(Node))
                        : std::min(block_size, 2 * nodes.back().capacity());
                    std::vector<Node> block;
                    block.reserve(capacity);
                    nodes.push_back(std::move(block));
                }
                return &nodes.back().emplace_back();
            }else{
                return &nodes.emplace_back();
            }
        }

        static S eval_node(const Node* node, const Action& lazy_acc, long long len){
            const S value = node == nullptr ? Monoid.e() : node->val;
            return lazy_acc ? Monoid.mapping(*lazy_acc, value, len) : value;
        }

        static Action next_lazy_acc(const Node* node, const Action& lazy_acc){
            if(node == nullptr || !node->lazy) return lazy_acc;
            if(!lazy_acc) return node->lazy;
            return Monoid.composition(*lazy_acc, *node->lazy);
        }

        void update(Node* node, long long l, long long r){
            const long long mid = (l + r) >> 1;
            const S left = node->left == nullptr ? Monoid.e() : node->left->val;
            const S right = node->right == nullptr ? Monoid.e() : node->right->val;
            node->val = Monoid.op(left, mid - l, right, r - mid);
        }

        static void all_apply(Node* node, const T& f, long long len){
            node->val = Monoid.mapping(f, node->val, len);
            if(len > 1){
                if(node->lazy) node->lazy = Monoid.composition(f, *node->lazy);
                else node->lazy = f;
            }
        }

        void push(Node* node, long long l, long long r){
            if(!node->lazy) return;
            const long long mid = (l + r) >> 1;
            if(node->left == nullptr) node->left = make_node();
            if(node->right == nullptr) node->right = make_node();
            all_apply(node->left, *node->lazy, mid - l);
            all_apply(node->right, *node->lazy, r - mid);
            node->lazy.reset();
        }

        void internal_set(Node* node, long long l, long long r, long long idx, const S& x){
            if(r - l == 1){
                node->val = x;
                return;
            }
            push(node, l, r);
            long long mid = (l + r) >> 1;
            if(idx < mid){
                if(node->left == nullptr) node->left = make_node();
                internal_set(node->left, l, mid, idx, x);
            }else{
                if(node->right == nullptr) node->right = make_node();
                internal_set(node->right, mid, r, idx, x);
            }
            update(node, l, r);
        }

        S internal_get(const Node* node, long long l, long long r, long long idx, const Action& lazy_acc)const{
            if(node == nullptr || r - l == 1) return eval_node(node, lazy_acc, 1);
            const Action nxt_lazy_acc = next_lazy_acc(node, lazy_acc);
            if(node->left == nullptr && node->right == nullptr) return eval_node(nullptr, nxt_lazy_acc, 1);
            long long mid = (l + r) >> 1;
            if(idx < mid){
                return internal_get(node->left, l, mid, idx, nxt_lazy_acc);
            }else{
                return internal_get(node->right, mid, r, idx, nxt_lazy_acc);
            }
        }

        S internal_prod(const Node* node, long long now_l, long long now_r, long long q_l, long long q_r, const Action& lazy_acc)const{
            if(node == nullptr || (q_l == now_l && q_r == now_r)) return eval_node(node, lazy_acc, q_r - q_l);
            const Action nxt_lazy_acc = next_lazy_acc(node, lazy_acc);
            if(node->left == nullptr && node->right == nullptr) return eval_node(nullptr, nxt_lazy_acc, q_r - q_l);
            const long long mid = (now_l + now_r) >> 1;
            if(q_r <= mid) return internal_prod(node->left, now_l, mid, q_l, q_r, nxt_lazy_acc);
            if(mid <= q_l) return internal_prod(node->right, mid, now_r, q_l, q_r, nxt_lazy_acc);
            const S left = internal_prod(node->left, now_l, mid, q_l, mid, nxt_lazy_acc);
            const S right = internal_prod(node->right, mid, now_r, mid, q_r, nxt_lazy_acc);
            return Monoid.op(left, mid - q_l, right, q_r - mid);
        }

        void internal_apply(Node* node, long long now_l, long long now_r, long long idx, const T& f){
            if(now_r - now_l == 1){
                node->val = Monoid.mapping(f, node->val, 1);
                return;
            }
            push(node, now_l, now_r);
            long long mid = (now_l + now_r) >> 1;
            if(idx < mid){
                if(node->left == nullptr) node->left = make_node();
                internal_apply(node->left, now_l, mid, idx, f);
            }else{
                if(node->right == nullptr) node->right = make_node();
                internal_apply(node->right, mid, now_r, idx, f);
            }
            update(node, now_l, now_r);
        }

        void internal_apply(Node* node, long long now_l, long long now_r, long long q_l, long long q_r, const T& f){
            if(q_l <= now_l && now_r <= q_r){
                all_apply(node, f, now_r - now_l);
                return;
            }
            push(node, now_l, now_r);
            long long mid = (now_l + now_r) >> 1;
            try{
                if(q_l < mid){
                    if(node->left == nullptr) node->left = make_node();
                    internal_apply(node->left, now_l, mid, q_l, q_r, f);
                }
                if(mid < q_r){
                    if(node->right == nullptr) node->right = make_node();
                    internal_apply(node->right, mid, now_r, q_l, q_r, f);
                }
            }catch(const std::bad_alloc&){
                // One child may already have been updated.
                update(node, now_l, now_r);
                throw;
            }
            update(node, now_l, now_r);
        }

        long long internal_max_right(const Node* node, long long now_l, long long now_r, S& acc, long long& acc_len, long long l, auto g, const Action& lazy_acc, auto&&... args)const{
            if(now_r <= l){
                return _n;
            }
            if(l <= now_l){
                S cur = eval_node(node, lazy_acc, now_r - now_l);
                S nxt = Monoid.op(acc, acc_len, cur, now_r - now_l);
                if(std::invoke(g, nxt, args...)){
                    acc = nxt;
                    acc_len += now_r - now_l;
                    return _n;
                }
                if(now_r - now_l == 1){
                    return now_l;
                }
            }
            long long mid = (now_l + now_r) >> 1;
            const Action nxt_lazy_acc = next_lazy_acc(node, lazy_acc);
            long long res = internal_max_right(node == nullptr ? nullptr : node->left, now_l, mid, acc, acc_len, l, g, nxt_lazy_acc, args...);
            if(res != _n){
                return res;
            }
            return internal_max_right(node == nullptr ? nullptr : node->right, mid, now_r, acc, acc_len, l, g, nxt_lazy_acc, args...);
        }

        long long internal_min_left(const Node* node, long long now_l, long long now_r, S& acc, long long& acc_len, long long r, auto g, const Action& lazy_acc, auto&&... args)const{
            if(r <= now_l){
                return -1;
            }
            if(now_r <= r){
                S cur = eval_node(node, lazy_acc, now_r - now_l);
                S nxt = Monoid.op(cur, now_r - now_l, acc, acc_len);
                if(std::invoke(g, nxt, args...)){
                    acc = nxt;
                    acc_len += now_r - now_l;
                    return -1;
                }
                if(now_r - now_l == 1){
                    return now_r;
                }
            }
            long long mid = (now_l + now_r) >> 1;
            const Action nxt_lazy_acc = next_lazy_acc(node, lazy_acc);
            long long res = internal_min_left(node == nullptr ? nullptr : node->right, mid, now_r, acc, acc_len, r, g, nxt_lazy_acc, args...);
            if(res != -1){
                return res;
            }
            return internal_min_left(node == nullptr ? nullptr : node->left, now_l, mid, acc, acc_len, r, g, nxt_lazy_acc, args...);
        }

    public:
        explicit DynamicLazySegtree(long long n = (MAX_SIZE < 0 ? 0 : MAX_SIZE)):_n(n){
            if(n < 0 || n >= 0x3FFFFFFFFFFFFFFF ||
               (MAX_SIZE >= 0 && n > MAX_SIZE))[[unlikely]]{
                throw std::runtime_error("library assertion fault: range violation (constructor).");
            }
            root = make_node();
        }

        DynamicLazySegtree(const DynamicLazySegtree&) = delete;
        DynamicLazySegtree& operator=(const DynamicLazySegtree&) = delete;

        long long size() const{return _n;}

        void set(long long k, const S& x){
            if(k < 0 || _n <= k)[[unlikely]]{
                throw std::runtime_error("library assertion fault: range violation (set).");
            }
            internal_set(root, 0, _n, k, x);
        }

        S get(long long k)const{
            if(k < 0 || _n <= k)[[unlikely]]{
                throw std::runtime_error("library assertion fault: range violation (get).");
            }
            return internal_get(root, 0, _n, k, std::nullopt);
        }

        S prod(long long l, long long r)const{
            if(l < 0 || l > r || _n < r)[[unlikely]]{
                throw std::runtime_error("library assertion fault: range violation (prod).");
            }
            if(l == r){
                return Monoid.e();
            }
            return internal_prod(root, 0, _n, l, r, std::nullopt);
        }

        S all_prod()const{
            return root->val;
        }

        void apply(long long k, const T& f){
            if(k < 0 || _n <= k)[[unlikely]]{
                throw std::runtime_error("library assertion fault: range violation (apply).");
            }
            internal_apply(root, 0, _n, k, f);
        }

        void apply(long long l, long long r, const T& f){
            if(l < 0 || l > r || _n < r)[[unlikely]]{
                throw std::runtime_error("library assertion fault: range violation (apply).");
            }
            if(l == r){
                return;
            }
            internal_apply(root, 0, _n, l, r, f);
        }

        long long max_right(long long l, auto g, auto&&... args)const{
            if(l < 0 || _n < l)[[unlikely]]{
                throw std::runtime_error("library assertion fault: range violation (max_right).");
            }
            if(!std::invoke(g, Monoid.e(), args...))[[unlikely]]{
                throw std::runtime_error("library assertion fault: f(e) must be true (max_right).");
            }
            if(l == _n) return _n;
            S acc = Monoid.e();
            long long acc_len = 0;
            return internal_max_right(root, 0, _n, acc, acc_len, l, g, std::nullopt, args...);
        }

        long long min_left(long long r, auto g, auto&&... args)const{
            if(r < 0 || _n < r)[[unlikely]]{
                throw std::runtime_error("library assertion fault: range violation (min_left).");
            }
            if(!std::invoke(g, Monoid.e(), args...))[[unlikely]]{
                throw std::runtime_error("library assertion fault: f(e) must be true (min_left).");
            }
            if(r == 0) return 0;
            S acc = Monoid.e();
            long long acc_len = 0;
            return std::max(0LL, internal_min_left(root, 0, _n, acc, acc_len, r, g, std::nullopt, args...));
        }
};

#endif  // CPPLIB_SRC_STRUCTURE_SEGTREE_DYNAMIC_DYNAMIC_LAZYSEGTREE_HPP_INCLUDED
