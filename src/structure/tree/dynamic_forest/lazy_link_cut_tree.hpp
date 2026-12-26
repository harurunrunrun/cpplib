#ifndef CPPLIB_SRC_STRUCTURE_TREE_DYNAMIC_FOREST_LAZY_LINK_CUT_TREE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_TREE_DYNAMIC_FOREST_LAZY_LINK_CUT_TREE_HPP_INCLUDED

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "../../array/static_or_vector.hpp"
#include "../../types/monoid/common_monoids.hpp"

namespace dynamic_forest_vertex_add_path_sum_internal{
template<class Backend, class Value, int Capacity> class Structure;
}

template<auto MonoidActLen, int MAX_SIZE = -1>
struct LazyLinkCutTree{
    static_assert(MAX_SIZE == -1 || MAX_SIZE > 0);
    using S = typename std::remove_cvref_t<decltype(MonoidActLen)>::S;
    using T = typename std::remove_cvref_t<decltype(MonoidActLen)>::T;

private:
    template<class Backend, class Value, int Capacity>
    friend class dynamic_forest_vertex_add_path_sum_internal::Structure;

    static constexpr unsigned char REVERSED = 1;
    static constexpr unsigned char PENDING_ACTION = 2;
    static constexpr bool stores_reverse = []{
        if constexpr(std::is_integral_v<S> || common_monoid_internal::is_static_modint<S>){
            return !std::is_same_v<std::remove_cvref_t<decltype(MonoidActLen)>, AddSumMonoidAct<S>>;
        }
        return true;
    }();
    struct EmptyStorage{};
    using ValueStorage = cpplib_detail::StaticOrVector<S,
        (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))>;

    struct State{
        cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> left{};
        cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> right{};
        cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> parent{};
        cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> size{};
        cpplib_detail::StaticOrVector<unsigned char, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> flags{};
        ValueStorage value;
        ValueStorage aggregate;
        [[no_unique_address]] std::conditional_t<stores_reverse, ValueStorage, EmptyStorage> rev_aggregate;
        cpplib_detail::StaticOrVector<T, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> lazy;
        explicit State(int n){
            left.resize(static_cast<std::size_t>(n));
            right.resize(static_cast<std::size_t>(n));
            parent.resize(static_cast<std::size_t>(n));
            size.resize(static_cast<std::size_t>(n));
            flags.resize(static_cast<std::size_t>(n));
            value.resize(static_cast<std::size_t>(n));
            aggregate.resize(static_cast<std::size_t>(n));
            if constexpr(stores_reverse) rev_aggregate.resize(static_cast<std::size_t>(n));
            lazy.resize(static_cast<std::size_t>(n));
        }
    };

    int _n = 0;
    std::unique_ptr<State> state;
    std::vector<int> ancestors;

    void check_vertex(int v, const char* message) const{
        if(v < 0 || _n <= v)[[unlikely]] throw std::runtime_error(message);
    }
    int size_or_zero(int v) const{
        return v == -1 ? 0 : state->size[v];
    }
    S aggregate_or_e(int v) const{
        return v == -1 ? MonoidActLen.e() : state->aggregate[v];
    }
    S rev_aggregate_or_e(int v) const{
        return v == -1 ? MonoidActLen.e() : state->rev_aggregate[v];
    }
    bool is_splay_root(int v) const{
        int p = state->parent[v];
        return p == -1 || (state->left[p] != v && state->right[p] != v);
    }
    void pull(int v){
        int l = state->left[v], r = state->right[v];
        int ls = size_or_zero(l), rs = size_or_zero(r);
        state->size[v] = ls + 1 + rs;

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
        state->aggregate[v] = MonoidActLen.mapping(f, state->aggregate[v], state->size[v]);
        if constexpr(stores_reverse){
            state->rev_aggregate[v] = MonoidActLen.mapping(f, state->rev_aggregate[v], state->size[v]);
        }
        state->lazy[v] = MonoidActLen.composition(f, state->lazy[v]);
        state->flags[v] |= PENDING_ACTION;
    }
    void toggle(int v){
        if(v == -1) return;
        std::swap(state->left[v], state->right[v]);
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
            toggle(state->left[v]);
            toggle(state->right[v]);
        }
        if(flags & PENDING_ACTION){
            all_apply(state->left[v], state->lazy[v]);
            all_apply(state->right[v], state->lazy[v]);
            state->lazy[v] = MonoidActLen.id();
        }
        state->flags[v] = 0;
    }
    void rotate(int v){
        int p = state->parent[v];
        int g = state->parent[p];
        bool dir = state->right[p] == v;
        int b = dir ? state->left[v] : state->right[v];
        if(!is_splay_root(p)){
            if(state->left[g] == p) state->left[g] = v;
            else state->right[g] = v;
        }
        state->parent[v] = g;
        if(dir){
            state->left[v] = p;
            state->right[p] = b;
        }else{
            state->right[v] = p;
            state->left[p] = b;
        }
        if(b != -1) state->parent[b] = p;
        state->parent[p] = v;
        pull(p);
    }
    void rotate_to_auxiliary_root(int v){
        while(!is_splay_root(v)){
            int p = state->parent[v];
            int g = state->parent[p];
            if(!is_splay_root(p)){
                bool zigzig = (state->left[p] == v) == (state->left[g] == p);
                rotate(zigzig ? p : v);
            }
            rotate(v);
        }
        // Only demoted nodes need their aggregates during the rotations.
        pull(v);
    }
    void splay(int v){
        if(is_splay_root(v)){
            push(v);
            return;
        }
        ancestors.clear();
        int x = v;
        ancestors.push_back(x);
        while(!is_splay_root(x)){
            x = state->parent[x];
            ancestors.push_back(x);
        }
        for(auto it = ancestors.rbegin(); it != ancestors.rend(); ++it) push(*it);
        rotate_to_auxiliary_root(v);
    }
    int access(int v){
        int last = -1;
        for(int x = v; x != -1; x = state->parent[x]){
            splay(x);
            if(state->right[x] != last){
                state->right[x] = last;
                pull(x);
            }
            last = x;
        }
        if(last != v) splay(v);
        return last;
    }
    void make_root_unchecked(int v){
        access(v);
        toggle(v);
    }
    int find_root_unchecked(int v){
        access(v);
        while(true){
            push(v);
            if(state->left[v] == -1) break;
            v = state->left[v];
        }
        // 左端を探す途中で遅延情報を伝播済み。
        rotate_to_auxiliary_root(v);
        return v;
    }
    bool expose_path_unchecked(int u, int v){
        make_root_unchecked(u);
        access(v);
        // u は根にした直後は親を持たない。連結なら v の補助木に移る。
        return u == v || state->parent[u] != -1;
    }
    S path_prod_checked(int u, int v, const char* range_error, const char* disconnected_error){
        check_vertex(u, range_error);
        check_vertex(v, range_error);
        if(!expose_path_unchecked(u, v))[[unlikely]] throw std::runtime_error(disconnected_error);
        return state->aggregate[v];
    }
    void add_path_sum_vertex(int v, const T& delta){
        check_vertex(v, "library assertion fault: range violation (path_apply).");
        access(v);
        state->value[v] = MonoidActLen.mapping(delta, state->value[v], 1);
        pull(v);
    }
    int kth_in_auxiliary_tree(int v, int k){
        while(true){
            push(v);
            const int left_size = size_or_zero(state->left[v]);
            if(k < left_size){
                v = state->left[v];
            }else if(k == left_size){
                rotate_to_auxiliary_root(v);
                return v;
            }else{
                k -= left_size + 1;
                v = state->right[v];
            }
        }
    }

public:
    explicit LazyLinkCutTree(int n = (MAX_SIZE < 0 ? 0 : MAX_SIZE)): _n(n), state(nullptr){
        if(n < 0 || (MAX_SIZE >= 0 && MAX_SIZE < n))[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (constructor).");
        }
        state = std::make_unique<State>(_n);
        for(int k = 0; k < (MAX_SIZE < 0 ? _n : MAX_SIZE); k++){
            state->left[k] = state->right[k] = state->parent[k] = -1;
            state->size[k] = 1;
            state->flags[k] = 0;
            state->value[k] = MonoidActLen.e();
            state->aggregate[k] = MonoidActLen.e();
            if constexpr(stores_reverse) state->rev_aggregate[k] = MonoidActLen.e();
            state->lazy[k] = MonoidActLen.id();
        }
    }
    explicit LazyLinkCutTree(const std::vector<S>& values):
        LazyLinkCutTree(cpplib_detail::checked_int_size(values.size())){
        if(values.size() > static_cast<std::size_t>(MAX_SIZE))[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (constructor).");
        }
        for(int k = 0; k < _n; k++){
            state->value[k] = values[static_cast<std::size_t>(k)];
            state->aggregate[k] = state->value[k];
            if constexpr(stores_reverse) state->rev_aggregate[k] = state->value[k];
        }
    }

    LazyLinkCutTree(const LazyLinkCutTree&) = delete;
    LazyLinkCutTree& operator=(const LazyLinkCutTree&) = delete;
    LazyLinkCutTree(LazyLinkCutTree&&) = default;
    LazyLinkCutTree& operator=(LazyLinkCutTree&&) = default;

    int add_vertex(const S& input = MonoidActLen.e()) requires(MAX_SIZE < 0){
        const S initial = input;
        const int next_size = cpplib_detail::checked_int_size(static_cast<std::size_t>(_n) + 1);
        state->left.ensure(static_cast<std::size_t>(next_size));
        state->right.ensure(static_cast<std::size_t>(next_size));
        state->parent.ensure(static_cast<std::size_t>(next_size));
        state->size.ensure(static_cast<std::size_t>(next_size));
        state->flags.ensure(static_cast<std::size_t>(next_size));
        state->value.ensure(static_cast<std::size_t>(next_size));
        state->aggregate.ensure(static_cast<std::size_t>(next_size));
        if constexpr(stores_reverse) state->rev_aggregate.ensure(static_cast<std::size_t>(next_size));
        state->lazy.ensure(static_cast<std::size_t>(next_size));
        const int vertex = _n;
        state->left[vertex] = state->right[vertex] = state->parent[vertex] = -1;
        state->size[vertex] = 1;
        state->flags[vertex] = 0;
        state->value[vertex] = state->aggregate[vertex] = initial;
        if constexpr(stores_reverse) state->rev_aggregate[vertex] = initial;
        state->lazy[vertex] = MonoidActLen.id();
        _n = next_size;
        return vertex;
    }

    int size() const{ return _n; }

    void evert(int v){
        check_vertex(v, "library assertion fault: range violation (evert).");
        make_root_unchecked(v);
    }
    int root(int v){
        check_vertex(v, "library assertion fault: range violation (root).");
        return find_root_unchecked(v);
    }
    bool connected(int u, int v){
        check_vertex(u, "library assertion fault: range violation (connected).");
        check_vertex(v, "library assertion fault: range violation (connected).");
        if(u == v) return true;
        // access(u) leaves u parentless. Only an access in the same
        // represented tree can move u below the new auxiliary root v.
        access(u);
        access(v);
        return state->parent[u] != -1;
    }

    bool link(int u, int v){
        check_vertex(u, "library assertion fault: range violation (link).");
        check_vertex(v, "library assertion fault: range violation (link).");
        if(expose_path_unchecked(u, v)) return false;
        state->parent[u] = v;
        return true;
    }
    bool cut(int u, int v){
        check_vertex(u, "library assertion fault: range violation (cut).");
        check_vertex(v, "library assertion fault: range violation (cut).");
        make_root_unchecked(u);
        access(v);
        if(state->left[v] != u || state->right[u] != -1) return false;
        state->left[v] = -1;
        state->parent[u] = -1;
        pull(v);
        return true;
    }

    void set(int v, const S& x){
        check_vertex(v, "library assertion fault: range violation (set).");
        access(v);
        state->value[v] = x;
        pull(v);
    }
    S get(int v){
        check_vertex(v, "library assertion fault: range violation (get).");
        access(v);
        return state->value[v];
    }
    void path_apply(int u, int v, const T& f){
        check_vertex(u, "library assertion fault: range violation (path_apply).");
        check_vertex(v, "library assertion fault: range violation (path_apply).");
        make_root_unchecked(u);
        access(v);
        all_apply(v, f);
    }
    S path_prod(int u, int v){
        check_vertex(u, "library assertion fault: range violation (path_prod).");
        check_vertex(v, "library assertion fault: range violation (path_prod).");
        make_root_unchecked(u);
        access(v);
        return state->aggregate[v];
    }
    int path_size(int u, int v){
        check_vertex(u, "library assertion fault: range violation (path_size).");
        check_vertex(v, "library assertion fault: range violation (path_size).");
        if(!expose_path_unchecked(u, v)) return -1;
        return state->size[v];
    }
    int kth_on_path(int u, int v, int k){
        check_vertex(u, "library assertion fault: range violation (kth_on_path).");
        check_vertex(v, "library assertion fault: range violation (kth_on_path).");
        if(k < 0 || !expose_path_unchecked(u, v) || state->size[v] <= k) return -1;
        return kth_in_auxiliary_tree(v, k);
    }
    int jump(int u, int v, int k){
        return kth_on_path(u, v, k);
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_TREE_DYNAMIC_FOREST_LAZY_LINK_CUT_TREE_HPP_INCLUDED
