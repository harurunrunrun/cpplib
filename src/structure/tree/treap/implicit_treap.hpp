#ifndef CPPLIB_SRC_STRUCTURE_TREE_TREAP_IMPLICIT_TREAP_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_TREE_TREAP_IMPLICIT_TREAP_HPP_INCLUDED

#include <array>
#include "../../array/static_or_vector.hpp"
#include "../../types/monoid/common_monoids.hpp"
#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

template<auto Monoid, int MAX_SIZE = -1>
struct ImplicitTreap{
    static_assert(MAX_SIZE == -1 || MAX_SIZE > 0);
    using S = typename std::remove_cvref_t<decltype(Monoid)>::S;

private:
    static constexpr bool stores_reverse = []{
        if constexpr(std::is_integral_v<S> || common_monoid_internal::is_static_modint<S>){
            return !std::is_same_v<std::remove_cvref_t<decltype(Monoid)>, AddMonoid<S>>;
        }
        return true;
    }();
    using ValueStorage = cpplib_detail::StaticOrVector<S,
        (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))>;
    struct EmptyStorage{};

    struct State{
        cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> left{};
        cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> right{};
        cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> size{};
        cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> free_stack{};
        cpplib_detail::StaticOrVector<std::uint64_t, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> priority{};
        cpplib_detail::StaticOrVector<unsigned char, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> reversed{};
        ValueStorage value;
        ValueStorage aggregate;
        [[no_unique_address]] std::conditional_t<stores_reverse, ValueStorage, EmptyStorage> rev_aggregate;
        void ensure(std::size_t n){
            left.ensure(n);
            right.ensure(n);
            size.ensure(n);
            free_stack.ensure(n);
            priority.ensure(n);
            reversed.ensure(n);
            value.ensure(n);
            aggregate.ensure(n);
            if constexpr(stores_reverse) rev_aggregate.ensure(n);
        }
        explicit State(int n){
            left.resize(static_cast<std::size_t>(n));
            right.resize(static_cast<std::size_t>(n));
            size.resize(static_cast<std::size_t>(n));
            free_stack.resize(static_cast<std::size_t>(n));
            priority.resize(static_cast<std::size_t>(n));
            reversed.resize(static_cast<std::size_t>(n));
            value.resize(static_cast<std::size_t>(n));
            aggregate.resize(static_cast<std::size_t>(n));
            if constexpr(stores_reverse) rev_aggregate.resize(static_cast<std::size_t>(n));
        }
    };

    int root_node = -1;
    int used = 0;
    int free_count = 0;
    std::uint64_t rng_state;
    std::unique_ptr<State> state;

    int size_or_zero(int v) const{
        return v == -1 ? 0 : state->size[v];
    }
    S aggregate_or_e(int v) const{
        return v == -1 ? Monoid.e() : state->aggregate[v];
    }
    S rev_aggregate_or_e(int v) const{
        return v == -1 ? Monoid.e() : state->rev_aggregate[v];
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
    std::uint64_t next_priority(){
        rng_state += 0x9e3779b97f4a7c15ULL;
        std::uint64_t z = rng_state;
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        return z ^ (z >> 31);
    }
    int new_node(const S& x){
        const bool recycled = free_count > 0;
        int v;
        if(recycled){
            v = state->free_stack[free_count - 1];
        }else{
            if(used == MAX_SIZE)[[unlikely]]{
                throw std::runtime_error("library assertion fault: capacity exceeded (insert).");
            }
            if constexpr(MAX_SIZE < 0){
                state->ensure(cpplib_detail::checked_int_size(static_cast<std::size_t>(used) + 1));
            }
            v = used;
        }
        state->value[v] = x;
        state->aggregate[v] = x;
        if constexpr(stores_reverse) state->rev_aggregate[v] = x;
        state->left[v] = state->right[v] = -1;
        state->size[v] = 1;
        state->priority[v] = next_priority();
        state->reversed[v] = false;
        if(recycled) --free_count;
        else ++used;
        return v;
    }
    void pull(int v){
        int l = state->left[v], r = state->right[v];
        state->size[v] = 1 + size_or_zero(l) + size_or_zero(r);
        state->aggregate[v] = Monoid.op(
            aggregate_or_e(l),
            Monoid.op(state->value[v], aggregate_or_e(r))
        );
        if constexpr(stores_reverse){
            state->rev_aggregate[v] = Monoid.op(
                rev_aggregate_or_e(r),
                Monoid.op(state->value[v], rev_aggregate_or_e(l))
            );
        }
    }
    void toggle(int v){
        if(v == -1) return;
        std::swap(state->left[v], state->right[v]);
        if constexpr(stores_reverse){
            using std::swap;
            swap(state->aggregate[v], state->rev_aggregate[v]);
        }
        state->reversed[v] = !state->reversed[v];
    }
    void push(int v){
        if(v == -1 || !state->reversed[v]) return;
        toggle(state->left[v]);
        toggle(state->right[v]);
        state->reversed[v] = false;
    }
    int merge(int a, int b){
        if(a == -1) return b;
        if(b == -1) return a;
        if(state->priority[a] < state->priority[b]){
            push(a);
            state->right[a] = merge(state->right[a], b);
            pull(a);
            return a;
        }else{
            push(b);
            state->left[b] = merge(a, state->left[b]);
            pull(b);
            return b;
        }
    }
    std::pair<int, int> split(int v, int k){
        if(v == -1) return {-1, -1};
        push(v);
        int ls = size_or_zero(state->left[v]);
        if(k <= ls){
            auto [a, b] = split(state->left[v], k);
            state->left[v] = b;
            pull(v);
            return {a, v};
        }else{
            auto [a, b] = split(state->right[v], k - ls - 1);
            state->right[v] = a;
            pull(v);
            return {v, b};
        }
    }
    int insert_node(int v, int position, int leaf){
        if(v == -1) return leaf;
        if(state->priority[leaf] < state->priority[v]){
            const auto [left, right] = split(v, position);
            state->left[leaf] = left;
            state->right[leaf] = right;
            pull(leaf);
            return leaf;
        }
        push(v);
        const int left_size = size_or_zero(state->left[v]);
        if(position <= left_size){
            state->left[v] = insert_node(state->left[v], position, leaf);
        }else{
            state->right[v] = insert_node(state->right[v], position - left_size - 1, leaf);
        }
        pull(v);
        return v;
    }
    void set_node(int v, int position, const S& value){
        push(v);
        const int left_size = size_or_zero(state->left[v]);
        if(position < left_size) set_node(state->left[v], position, value);
        else if(position > left_size) set_node(state->right[v], position - left_size - 1, value);
        else state->value[v] = value;
        pull(v);
    }
    std::pair<int, int> logical_children(int v, bool flipped) const{
        if(flipped) return {state->right[v], state->left[v]};
        return {state->left[v], state->right[v]};
    }
    S interval_product(int v, int first, int last, bool flipped) const{
        if(first == 0 && last == state->size[v]){
            if constexpr(stores_reverse){
                if(flipped) return state->rev_aggregate[v];
            }
            return state->aggregate[v];
        }
        const auto [left, right] = logical_children(v, flipped);
        const int left_size = size_or_zero(left);
        const bool child_flipped = flipped != static_cast<bool>(state->reversed[v]);
        if(last <= left_size) return interval_product(left, first, last, child_flipped);
        if(first > left_size){
            return interval_product(right, first - left_size - 1, last - left_size - 1, child_flipped);
        }
        S result = state->value[v];
        if(first < left_size){
            result = Monoid.op(interval_product(left, first, left_size, child_flipped), result);
        }
        if(left_size + 1 < last){
            result = Monoid.op(result, interval_product(right, 0, last - left_size - 1, child_flipped));
        }
        return result;
    }
    void rebuild(int root){
        if(root == -1) return;
        std::vector<int> order;
        order.reserve(static_cast<std::size_t>(used));
        std::vector<int> stack = {root};
        while(!stack.empty()){
            int v = stack.back();
            stack.pop_back();
            order.push_back(v);
            if(state->left[v] != -1) stack.push_back(state->left[v]);
            if(state->right[v] != -1) stack.push_back(state->right[v]);
        }
        for(int i = cpplib_detail::checked_int_size(order.size()) - 1; i >= 0; i--) pull(order[static_cast<std::size_t>(i)]);
    }

public:
    explicit ImplicitTreap(std::uint64_t seed = 0x123456789abcdef0ULL):
        rng_state(seed), state(std::make_unique<State>(0)){}
    explicit ImplicitTreap(const std::vector<S>& values, std::uint64_t seed = 0x123456789abcdef0ULL):
        ImplicitTreap(seed){
        if(values.size() > static_cast<std::size_t>(MAX_SIZE))[[unlikely]]{
            throw std::runtime_error("library assertion fault: capacity exceeded (constructor).");
        }
        std::vector<int> stack;
        if constexpr(MAX_SIZE < 0) state->ensure(cpplib_detail::checked_int_size(values.size()));
        stack.reserve(values.size());
        for(const S& x: values){
            int v = new_node(x);
            int last = -1;
            while(!stack.empty() && state->priority[v] < state->priority[stack.back()]){
                last = stack.back();
                stack.pop_back();
            }
            state->left[v] = last;
            if(!stack.empty()) state->right[stack.back()] = v;
            stack.push_back(v);
        }
        if(!stack.empty()){
            root_node = stack.front();
            rebuild(root_node);
        }
    }

    ImplicitTreap(const ImplicitTreap&) = delete;
    ImplicitTreap& operator=(const ImplicitTreap&) = delete;
    ImplicitTreap(ImplicitTreap&&) = default;
    ImplicitTreap& operator=(ImplicitTreap&&) = default;

    int size() const{ return size_or_zero(root_node); }
    bool empty() const{ return root_node == -1; }
    void clear(){
        root_node = -1;
        used = 0;
        free_count = 0;
    }

    void insert(int p, const S& x){
        check_insert_position(p, "library assertion fault: range violation (insert).");
        const int leaf = new_node(x);
        root_node = insert_node(root_node, p, leaf);
    }
    void push_front(const S& x){ insert(0, x); }
    void push_back(const S& x){ insert(size(), x); }

    void erase(int p){
        check_position(p, "library assertion fault: range violation (erase).");
        auto [a, b] = split(root_node, p);
        auto [c, d] = split(b, 1);
        state->free_stack[free_count++] = c;
        root_node = merge(a, d);
    }
    void set(int p, const S& x){
        check_position(p, "library assertion fault: range violation (set).");
        set_node(root_node, p, x);
    }
    S get(int p){
        check_position(p, "library assertion fault: range violation (get).");
        int v = root_node;
        bool flipped = false;
        while(true){
            const auto [left, right] = logical_children(v, flipped);
            const int left_size = size_or_zero(left);
            if(p == left_size) return state->value[v];
            flipped = flipped != static_cast<bool>(state->reversed[v]);
            if(p < left_size){
                v = left;
            }else{
                p -= left_size + 1;
                v = right;
            }
        }
    }
    void reverse(int l, int r){
        check_range(l, r, "library assertion fault: range violation (reverse).");
        if(r - l <= 1) return;
        if(l == 0 && r == size()){
            toggle(root_node);
            return;
        }
        auto [a, b] = split(root_node, l);
        auto [c, d] = split(b, r - l);
        toggle(c);
        root_node = merge(merge(a, c), d);
    }
    S prod(int l, int r){
        check_range(l, r, "library assertion fault: range violation (prod).");
        return l == r ? Monoid.e() : interval_product(root_node, l, r, false);
    }
    S all_prod() const{
        return aggregate_or_e(root_node);
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_TREE_TREAP_IMPLICIT_TREAP_HPP_INCLUDED
