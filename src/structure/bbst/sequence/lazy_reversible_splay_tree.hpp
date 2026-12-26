#ifndef CPPLIB_SRC_STRUCTURE_BBST_SEQUENCE_LAZY_REVERSIBLE_SPLAY_TREE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_BBST_SEQUENCE_LAZY_REVERSIBLE_SPLAY_TREE_HPP_INCLUDED

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "../../array/static_or_vector.hpp"
#include "../../types/monoid/common_monoids.hpp"

template<auto MonoidActLen, int MAX_SIZE = -1>
struct LazyReversibleSplayTree{
    static_assert(MAX_SIZE == -1 || MAX_SIZE > 0);
    using S = typename std::remove_cvref_t<decltype(MonoidActLen)>::S;
    using T = typename std::remove_cvref_t<decltype(MonoidActLen)>::T;

private:
    static constexpr unsigned char REVERSED = 1;
    static constexpr unsigned char PENDING_ACTION = 2;
    static constexpr bool stores_reverse = []{
        if constexpr(std::is_integral_v<S> || common_monoid_internal::is_static_modint<S>){
            using Action = std::remove_cvref_t<decltype(MonoidActLen)>;
            return !std::is_same_v<Action, AddSumMonoidAct<S>>
                && !std::is_same_v<Action, AffineSumMonoidAct<S>>;
        }
        return true;
    }();
    static constexpr bool direct_point_action = !stores_reverse
        && common_monoid_internal::is_static_modint<S>;
    using ValueStorage = cpplib_detail::StaticOrVector<S,
        (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))>;
    struct EmptyStorage{};

    struct NodeLinks{
        int left = -1;
        int right = -1;
        int parent = -1;
        int size = 1;
    };

    struct State{
        cpplib_detail::StaticOrVector<NodeLinks, MAX_SIZE> nodes;
        cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> free_stack{};
        cpplib_detail::StaticOrVector<unsigned char, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> flags{};
        ValueStorage value;
        ValueStorage aggregate;
        [[no_unique_address]] std::conditional_t<stores_reverse, ValueStorage, EmptyStorage> rev_aggregate;
        cpplib_detail::StaticOrVector<T, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> lazy;
        void ensure(std::size_t n){
            nodes.ensure(n);
            free_stack.ensure(n);
            flags.ensure(n);
            value.ensure(n);
            aggregate.ensure(n);
            if constexpr(stores_reverse) rev_aggregate.ensure(n);
            lazy.ensure(n);
        }
    };

    int root_node = -1;
    int used = 0;
    int free_count = 0;
    std::unique_ptr<State> state;

    int size_or_zero(int v) const{
        return v == -1 ? 0 : state->nodes[v].size;
    }
    S aggregate_or_e(int v) const{
        return v == -1 ? MonoidActLen.e() : state->aggregate[v];
    }
    S rev_aggregate_or_e(int v) const{
        return v == -1 ? MonoidActLen.e() : state->rev_aggregate[v];
    }
    void check_insert_position(int p, const char* message) const{
        if(p < 0 || size() < p)[[unlikely]] throw std::runtime_error(message);
    }
    void check_position(int p, const char* message) const{
        if(p < 0 || size() <= p)[[unlikely]] throw std::runtime_error(message);
    }
    void check_range(int l, int r, const char* message) const{
        if(l < 0 || r < l || size() < r)[[unlikely]] throw std::runtime_error(message);
    }
    int new_node(const S& x){
        const bool reuse = free_count > 0;
        if(!reuse){
            if(used == MAX_SIZE)[[unlikely]]{
                throw std::runtime_error("library assertion fault: capacity exceeded (insert).");
            }
            if constexpr(MAX_SIZE < 0){
                state->ensure(cpplib_detail::checked_int_size(static_cast<std::size_t>(used) + 1));
            }
        }
        const int v = reuse ? state->free_stack[free_count - 1] : used;
        state->nodes[v] = NodeLinks{};
        state->flags[v] = 0;
        state->value[v] = x;
        state->aggregate[v] = x;
        if constexpr(stores_reverse) state->rev_aggregate[v] = x;
        state->lazy[v] = MonoidActLen.id();
        if(reuse) --free_count;
        else ++used;
        return v;
    }
    void pull(int v){
        int l = state->nodes[v].left, r = state->nodes[v].right;
        int ls = size_or_zero(l), rs = size_or_zero(r);
        state->nodes[v].size = ls + 1 + rs;

        S prefix = MonoidActLen.op(aggregate_or_e(l), ls, state->value[v], 1);
        state->aggregate[v] = MonoidActLen.op(prefix, ls + 1, aggregate_or_e(r), rs);

        if constexpr(stores_reverse){
            S rev_prefix = MonoidActLen.op(rev_aggregate_or_e(r), rs, state->value[v], 1);
            state->rev_aggregate[v] = MonoidActLen.op(rev_prefix, rs + 1, rev_aggregate_or_e(l), ls);
        }
    }
    void all_apply(int v, const T& f){
        if(v == -1) return;
        state->value[v] = MonoidActLen.mapping(f, state->value[v], 1);
        state->aggregate[v] = MonoidActLen.mapping(f, state->aggregate[v], state->nodes[v].size);
        if constexpr(stores_reverse){
            state->rev_aggregate[v] = MonoidActLen.mapping(f, state->rev_aggregate[v], state->nodes[v].size);
        }
        state->lazy[v] = MonoidActLen.composition(f, state->lazy[v]);
        state->flags[v] |= PENDING_ACTION;
    }
    void toggle(int v){
        if(v == -1) return;
        std::swap(state->nodes[v].left, state->nodes[v].right);
        if constexpr(stores_reverse){
            using std::swap;
            swap(state->aggregate[v], state->rev_aggregate[v]);
        }
        state->flags[v] ^= REVERSED;
    }
    void push(int v){
        const unsigned char flags = state->flags[v];
        if(flags == 0) return;
        if(flags & REVERSED){
            toggle(state->nodes[v].left);
            toggle(state->nodes[v].right);
        }
        if(flags & PENDING_ACTION){
            all_apply(state->nodes[v].left, state->lazy[v]);
            all_apply(state->nodes[v].right, state->lazy[v]);
            state->lazy[v] = MonoidActLen.id();
        }
        state->flags[v] = 0;
    }
    template<bool PullPivot = true>
    void rotate(int v){
        int p = state->nodes[v].parent;
        int g = state->nodes[p].parent;
        bool dir = state->nodes[p].right == v;
        int b = dir ? state->nodes[v].left : state->nodes[v].right;
        if(g != -1){
            if(state->nodes[g].left == p) state->nodes[g].left = v;
            else state->nodes[g].right = v;
        }
        state->nodes[v].parent = g;
        if(dir){
            state->nodes[v].left = p;
            state->nodes[p].right = b;
        }else{
            state->nodes[v].right = p;
            state->nodes[p].left = b;
        }
        if(b != -1) state->nodes[b].parent = p;
        state->nodes[p].parent = v;
        pull(p);
        if constexpr(PullPivot) pull(v);
    }
    // kth_node が根から v までの遅延情報を伝播済み。
    void splay(int v, int ancestor){
        while(state->nodes[v].parent != ancestor){
            int p = state->nodes[v].parent;
            int g = state->nodes[p].parent;
            if(g == ancestor){
                rotate(v);
            }else{
                // The second rotation rebuilds the first pivot's aggregate.
                bool zigzig = (state->nodes[g].left == p) == (state->nodes[p].left == v);
                if(zigzig){
                    rotate<false>(p);
                    rotate(v);
                }else{
                    rotate<false>(v);
                    rotate(v);
                }
            }
        }
        if(ancestor == -1) root_node = v;
    }
    int kth_node(int root, int k, int ancestor = -1){
        int v = root;
        while(true){
            push(v);
            int ls = size_or_zero(state->nodes[v].left);
            if(k < ls){
                v = state->nodes[v].left;
            }else if(k == ls){
                splay(v, ancestor);
                return v;
            }else{
                k -= ls + 1;
                v = state->nodes[v].right;
            }
        }
    }
    int expose_range(int l, int r){
        if(l == 0){
            if(r == size()) return root_node;
            const int right_boundary = kth_node(root_node, r);
            return state->nodes[right_boundary].left;
        }
        const int left_boundary = kth_node(root_node, l - 1);
        if(r == size()) return state->nodes[left_boundary].right;
        // 右境界を左境界の子にすると、その左部分木が [l,r) に対応する。
        const int right_boundary = kth_node(state->nodes[left_boundary].right, r - l, left_boundary);
        return state->nodes[right_boundary].left;
    }
    void pull_range_ancestors(int v){
        for(int p = state->nodes[v].parent; p != -1; p = state->nodes[p].parent) pull(p);
    }
    std::pair<int, int> split_root(int root, int k){
        if(root == -1) return {-1, -1};
        if(k == 0) return {-1, root};
        if(k == size_or_zero(root)) return {root, -1};
        root_node = root;
        int v = kth_node(root, k);
        int a = state->nodes[v].left;
        state->nodes[v].left = -1;
        state->nodes[a].parent = -1;
        pull(v);
        return {a, v};
    }
    int merge_root(int a, int b){
        if(a == -1) return b;
        if(b == -1) return a;
        root_node = a;
        int v = kth_node(a, size_or_zero(a) - 1);
        state->nodes[v].right = b;
        state->nodes[b].parent = v;
        pull(v);
        return v;
    }
    int build(const std::vector<S>& values, int l, int r){
        if(l == r) return -1;
        int m = (l + r) >> 1;
        int v = new_node(values[static_cast<std::size_t>(m)]);
        int left = build(values, l, m);
        int right = build(values, m + 1, r);
        state->nodes[v].left = left;
        state->nodes[v].right = right;
        if(left != -1) state->nodes[left].parent = v;
        if(right != -1) state->nodes[right].parent = v;
        pull(v);
        return v;
    }

public:
    LazyReversibleSplayTree(): state(std::make_unique<State>()){}
    explicit LazyReversibleSplayTree(const std::vector<S>& values):
        LazyReversibleSplayTree(){
        if(values.size() > static_cast<std::size_t>(MAX_SIZE))[[unlikely]]{
            throw std::runtime_error("library assertion fault: capacity exceeded (constructor).");
        }
        const int n = cpplib_detail::checked_int_size(values.size());
        if constexpr(MAX_SIZE < 0) state->ensure(n);
        root_node = build(values, 0, n);
    }

    LazyReversibleSplayTree(const LazyReversibleSplayTree&) = delete;
    LazyReversibleSplayTree& operator=(const LazyReversibleSplayTree&) = delete;
    LazyReversibleSplayTree(LazyReversibleSplayTree&&) = default;
    LazyReversibleSplayTree& operator=(LazyReversibleSplayTree&&) = default;

    int size() const{ return size_or_zero(root_node); }
    bool empty() const{ return root_node == -1; }
    void clear(){
        root_node = -1;
        used = 0;
        free_count = 0;
    }

    void insert(int p, const S& x){
        check_insert_position(p, "library assertion fault: range violation (insert).");
        const int v = new_node(x);
        auto [a, b] = split_root(root_node, p);
        state->nodes[v].left = a;
        state->nodes[v].right = b;
        if(a != -1) state->nodes[a].parent = v;
        if(b != -1) state->nodes[b].parent = v;
        pull(v);
        root_node = v;
    }
    void push_front(const S& x){ insert(0, x); }
    void push_back(const S& x){ insert(size(), x); }

    void erase(int p){
        check_position(p, "library assertion fault: range violation (erase).");
        const int v = kth_node(root_node, p);
        const int a = state->nodes[v].left, b = state->nodes[v].right;
        if(a != -1) state->nodes[a].parent = -1;
        if(b != -1) state->nodes[b].parent = -1;
        state->free_stack[free_count++] = v;
        root_node = merge_root(a, b);
    }
    void set(int p, const S& x){
        check_position(p, "library assertion fault: range violation (set).");
        const int v = kth_node(root_node, p);
        state->value[v] = x;
        pull(v);
    }
    S get(int p){
        check_position(p, "library assertion fault: range violation (get).");
        return state->value[kth_node(root_node, p)];
    }
    void apply(int l, int r, const T& f){
        check_range(l, r, "library assertion fault: range violation (apply).");
        if(l == r) return;
        if constexpr(direct_point_action){
            if(r - l == 1){
                const int v = kth_node(root_node, l);
                state->value[v] = MonoidActLen.mapping(f, state->value[v], 1);
                pull(v);
                return;
            }
        }
        const int v = expose_range(l, r);
        all_apply(v, f);
        pull_range_ancestors(v);
    }
    void reverse(int l, int r){
        check_range(l, r, "library assertion fault: range violation (reverse).");
        if(r - l <= 1) return;
        const int v = expose_range(l, r);
        toggle(v);
        pull_range_ancestors(v);
    }
    S prod(int l, int r){
        check_range(l, r, "library assertion fault: range violation (prod).");
        if(l == r) return MonoidActLen.e();
        return state->aggregate[expose_range(l, r)];
    }
    S all_prod() const{
        return aggregate_or_e(root_node);
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_BBST_SEQUENCE_LAZY_REVERSIBLE_SPLAY_TREE_HPP_INCLUDED
