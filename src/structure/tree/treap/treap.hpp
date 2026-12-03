#ifndef CPPLIB_SRC_STRUCTURE_TREE_TREAP_TREAP_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_TREE_TREAP_TREAP_HPP_INCLUDED

#include <array>
#include "../../array/static_or_vector.hpp"
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>

template<class Key, int MAX_SIZE = -1, class Compare = std::less<Key>>
struct TreapSet{
    static_assert(MAX_SIZE == -1 || MAX_SIZE > 0);

private:
    struct State{
        cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> left{};
        cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> right{};
        cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> size{};
        cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> free_stack{};
        cpplib_detail::StaticOrVector<std::uint64_t, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> priority{};
        cpplib_detail::StaticOrVector<Key, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> key;
        void ensure(std::size_t n){
            left.ensure(n);
            right.ensure(n);
            size.ensure(n);
            free_stack.ensure(n);
            priority.ensure(n);
            key.ensure(n);
        }
        explicit State(int n){
            left.resize(static_cast<std::size_t>(n));
            right.resize(static_cast<std::size_t>(n));
            size.resize(static_cast<std::size_t>(n));
            free_stack.resize(static_cast<std::size_t>(n));
            priority.resize(static_cast<std::size_t>(n));
            key.resize(static_cast<std::size_t>(n));
        }
    };

    int root_node = -1;
    int used = 0;
    int free_count = 0;
    std::uint64_t rng_state;
    Compare comp;
    std::unique_ptr<State> state;

    int size_or_zero(int v) const{
        return v == -1 ? 0 : state->size[v];
    }
    void pull(int v){
        state->size[v] = 1 + size_or_zero(state->left[v]) + size_or_zero(state->right[v]);
    }
    std::uint64_t next_priority(){
        rng_state += 0x9e3779b97f4a7c15ULL;
        std::uint64_t z = rng_state;
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        return z ^ (z >> 31);
    }
    int new_node(const Key& x){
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
        state->key[v] = x;
        state->left[v] = state->right[v] = -1;
        state->size[v] = 1;
        state->priority[v] = next_priority();
        if(recycled) --free_count;
        else ++used;
        return v;
    }

    int insert_node(int v, const Key& x, bool& inserted){
        if(v == -1){
            const int leaf = new_node(x);
            inserted = true;
            return leaf;
        }
        const bool go_left = comp(x, state->key[v]);
        if(!go_left && !comp(state->key[v], x)) return v;
        const int child = insert_node(go_left ? state->left[v] : state->right[v], x, inserted);
        if(!inserted) return v;
        if(state->priority[v] < state->priority[child]){
            if(go_left){
                state->left[v] = state->right[child];
                state->right[child] = v;
            }else{
                state->right[v] = state->left[child];
                state->left[child] = v;
            }
            pull(v);
            pull(child);
            return child;
        }
        if(go_left) state->left[v] = child;
        else state->right[v] = child;
        pull(v);
        return v;
    }

    int merge(int a, int b){
        if(a == -1) return b;
        if(b == -1) return a;
        if(state->priority[a] < state->priority[b]){
            state->right[a] = merge(state->right[a], b);
            pull(a);
            return a;
        }else{
            state->left[b] = merge(a, state->left[b]);
            pull(b);
            return b;
        }
    }
    bool erase_node(int& v, const Key& x){
        if(v == -1) return false;
        const bool go_left = comp(x, state->key[v]);
        if(!go_left && !comp(state->key[v], x)){
            int old = v;
            v = merge(state->left[v], state->right[v]);
            state->free_stack[free_count++] = old;
            return true;
        }
        bool erased;
        if(go_left) erased = erase_node(state->left[v], x);
        else erased = erase_node(state->right[v], x);
        if(erased) pull(v);
        return erased;
    }

public:
    explicit TreapSet(
        std::uint64_t seed = 0x123456789abcdef0ULL,
        const Compare& compare = Compare()
    ): rng_state(seed), comp(compare), state(std::make_unique<State>(0)){}

    TreapSet(const TreapSet&) = delete;
    TreapSet& operator=(const TreapSet&) = delete;
    TreapSet(TreapSet&&) = default;
    TreapSet& operator=(TreapSet&&) = default;

    int size() const{ return size_or_zero(root_node); }
    bool empty() const{ return root_node == -1; }
    void clear(){
        root_node = -1;
        used = 0;
        free_count = 0;
    }

    bool contains(const Key& x) const{
        int v = root_node;
        while(v != -1){
            if(comp(x, state->key[v])) v = state->left[v];
            else if(comp(state->key[v], x)) v = state->right[v];
            else return true;
        }
        return false;
    }
    bool insert(const Key& x){
        bool inserted = false;
        root_node = insert_node(root_node, x, inserted);
        return inserted;
    }
    bool erase(const Key& x){
        return erase_node(root_node, x);
    }

    int order_of_key(const Key& x) const{
        int v = root_node;
        int result = 0;
        while(v != -1){
            if(comp(state->key[v], x)){
                result += size_or_zero(state->left[v]) + 1;
                v = state->right[v];
            }else{
                v = state->left[v];
            }
        }
        return result;
    }
    int order_of_key_upper(const Key& x) const{
        int v = root_node;
        int result = 0;
        while(v != -1){
            if(!comp(x, state->key[v])){
                result += size_or_zero(state->left[v]) + 1;
                v = state->right[v];
            }else{
                v = state->left[v];
            }
        }
        return result;
    }
    std::optional<Key> kth(int k) const{
        if(k < 0 || size() <= k) return std::nullopt;
        int v = root_node;
        while(v != -1){
            int ls = size_or_zero(state->left[v]);
            if(k < ls){
                v = state->left[v];
            }else if(k == ls){
                return state->key[v];
            }else{
                k -= ls + 1;
                v = state->right[v];
            }
        }
        return std::nullopt;
    }
    std::optional<Key> lower_bound(const Key& x) const{
        int v = root_node, best = -1;
        while(v != -1){
            if(!comp(state->key[v], x)){
                best = v;
                v = state->left[v];
            }else{
                v = state->right[v];
            }
        }
        if(best == -1) return std::nullopt;
        return state->key[best];
    }
    std::optional<Key> upper_bound(const Key& x) const{
        int v = root_node, best = -1;
        while(v != -1){
            if(comp(x, state->key[v])){
                best = v;
                v = state->left[v];
            }else{
                v = state->right[v];
            }
        }
        if(best == -1) return std::nullopt;
        return state->key[best];
    }
    std::optional<Key> max_leq(const Key& x) const{
        int v = root_node, best = -1;
        while(v != -1){
            if(!comp(x, state->key[v])){
                best = v;
                v = state->right[v];
            }else{
                v = state->left[v];
            }
        }
        if(best == -1) return std::nullopt;
        return state->key[best];
    }
    std::optional<Key> max_less(const Key& x) const{
        int v = root_node, best = -1;
        while(v != -1){
            if(comp(state->key[v], x)){
                best = v;
                v = state->right[v];
            }else{
                v = state->left[v];
            }
        }
        if(best == -1) return std::nullopt;
        return state->key[best];
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_TREE_TREAP_TREAP_HPP_INCLUDED
