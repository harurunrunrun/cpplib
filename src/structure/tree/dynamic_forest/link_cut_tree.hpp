#ifndef CPPLIB_SRC_STRUCTURE_TREE_DYNAMIC_FOREST_LINK_CUT_TREE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_TREE_DYNAMIC_FOREST_LINK_CUT_TREE_HPP_INCLUDED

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

namespace link_cut_tree_internal{

template<class Monoid>
inline constexpr bool stores_reverse_aggregate = []{
    using S = typename Monoid::S;
    if constexpr(std::is_integral_v<S> || common_monoid_internal::is_static_modint<S>){
        return !std::is_same_v<Monoid, AddMonoid<S>>;
    }
    return true;
}();

template<class Monoid>
struct PathAggregateOnly : Monoid{};

template<class Monoid>
inline constexpr bool stores_reverse_aggregate<PathAggregateOnly<Monoid>> =
    stores_reverse_aggregate<Monoid>;

template<class Monoid>
inline constexpr bool stores_path_size = true;

template<class Monoid>
inline constexpr bool stores_path_size<PathAggregateOnly<Monoid>> = false;

template<class Monoid, class Value = typename Monoid::S>
struct ReverseAggregate{
    using ValueType = Value;
    static constexpr bool shares_multiplier = false;
};

template<class Monoid, class Scalar>
struct ReverseAggregate<Monoid, MonoidAffine<Scalar>>{
    static constexpr bool shares_multiplier = []{
        if constexpr(common_monoid_internal::is_static_modint<Scalar>){
            return std::is_same_v<Monoid, AffineCompositionMonoid<Scalar>>;
        }
        return false;
    }();
    using ValueType = std::conditional_t<shares_multiplier, Scalar, MonoidAffine<Scalar>>;
};

} // namespace link_cut_tree_internal

template<auto Monoid, int MAX_SIZE = -1>
struct LinkCutTree{
    static_assert(MAX_SIZE == -1 || MAX_SIZE > 0);
    using S = typename std::remove_cvref_t<decltype(Monoid)>::S;

private:
    template<class Backend, class Value, int Capacity>
    friend class dynamic_forest_vertex_add_path_sum_internal::Structure;

    template<class Weight, int MAX_VERTICES, int MAX_EDGES>
    friend class IncrementalMinimumSpanningForest;

    using MonoidType = std::remove_cvref_t<decltype(Monoid)>;
    using ReverseAggregate = link_cut_tree_internal::ReverseAggregate<MonoidType>;
    using ReverseValue = typename ReverseAggregate::ValueType;
    static constexpr bool stores_reverse = link_cut_tree_internal::stores_reverse_aggregate<MonoidType>;
    static constexpr bool stores_path_size = link_cut_tree_internal::stores_path_size<MonoidType>;
    static constexpr bool shares_multiplier = ReverseAggregate::shares_multiplier;
    static constexpr bool skip_identity_aggregates = []{
        if constexpr(std::is_integral_v<S> || common_monoid_internal::is_static_modint<S>){
            return std::is_same_v<MonoidType, AddMonoid<S>>;
        }
        return false;
    }();
    struct EmptyStorage{};
    using IndexStorage = cpplib_detail::StaticOrVector<int,
        (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))>;
    using ValueStorage = cpplib_detail::StaticOrVector<S,
        (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))>;
    using ReverseStorage = cpplib_detail::StaticOrVector<ReverseValue,
        (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))>;

    struct State{
        IndexStorage left{};
        IndexStorage right{};
        IndexStorage parent{};
        [[no_unique_address]] std::conditional_t<stores_path_size, IndexStorage, EmptyStorage> size{};
        cpplib_detail::StaticOrVector<unsigned char, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> reversed{};
        ValueStorage value;
        ValueStorage aggregate;
        [[no_unique_address]] std::conditional_t<stores_reverse, ReverseStorage, EmptyStorage> rev_aggregate;
        explicit State(int n){
            left.resize(static_cast<std::size_t>(n));
            right.resize(static_cast<std::size_t>(n));
            parent.resize(static_cast<std::size_t>(n));
            if constexpr(stores_path_size) size.resize(static_cast<std::size_t>(n));
            reversed.resize(static_cast<std::size_t>(n));
            value.resize(static_cast<std::size_t>(n));
            aggregate.resize(static_cast<std::size_t>(n));
            if constexpr(stores_reverse) rev_aggregate.resize(static_cast<std::size_t>(n));
        }
    };

    int _n = 0;
    bool has_nonidentity_value = false;
    std::unique_ptr<State> state;
    std::vector<int> ancestors;

    void check_vertex(int v, const char* message) const{
        if(v < 0 || _n <= v)[[unlikely]] throw std::runtime_error(message);
    }
    int size_or_zero(int v) const requires(stores_path_size){
        return v == -1 ? 0 : state->size[v];
    }
    S aggregate_or_e(int v) const{
        return v == -1 ? Monoid.e() : state->aggregate[v];
    }
    S rev_aggregate_or_e(int v) const requires(stores_reverse && !shares_multiplier){
        return v == -1 ? Monoid.e() : state->rev_aggregate[v];
    }
    template<class Value>
    static decltype(auto) reversed_value(Value&& value){
        if constexpr(shares_multiplier) return std::forward<Value>(value).addend;
        else return std::forward<Value>(value);
    }
    bool is_splay_root(int v) const{
        int p = state->parent[v];
        return p == -1 || (state->left[p] != v && state->right[p] != v);
    }
    void track_value(const S& value){
        if constexpr(skip_identity_aggregates) has_nonidentity_value |= value != Monoid.e();
    }
    void pull_affine(int v) requires(shares_multiplier){
        const int left = state->left[v], right = state->right[v];
        S forward = state->value[v];
        ReverseValue reversed_addend = forward.addend;
        const auto apply = [](const S& function, const ReverseValue& value){
            return common_monoid_internal::affine_sum_mapping(function, value, 1);
        };
        // Both orders use the same product of multipliers.
        if(left != -1){
            const S& prefix = state->aggregate[left];
            reversed_addend = apply({prefix.multiplier, state->rev_aggregate[left]}, reversed_addend);
            forward.addend = apply(forward, prefix.addend);
            forward.multiplier *= prefix.multiplier;
        }
        if(right != -1){
            const S& suffix = state->aggregate[right];
            reversed_addend = apply({forward.multiplier, reversed_addend}, state->rev_aggregate[right]);
            forward.addend = apply(suffix, forward.addend);
            forward.multiplier *= suffix.multiplier;
        }
        state->aggregate[v] = forward;
        state->rev_aggregate[v] = reversed_addend;
    }
    void pull(int v){
        if constexpr(stores_path_size){
            state->size[v] = size_or_zero(state->left[v]) + 1 + size_or_zero(state->right[v]);
        }
        if constexpr(skip_identity_aggregates){
            if(!has_nonidentity_value) return;
        }
        if constexpr(shares_multiplier){
            pull_affine(v);
        }else{
            state->aggregate[v] = Monoid.op(
                aggregate_or_e(state->left[v]),
                Monoid.op(state->value[v], aggregate_or_e(state->right[v]))
            );
            if constexpr(stores_reverse){
                state->rev_aggregate[v] = Monoid.op(
                    rev_aggregate_or_e(state->right[v]),
                    Monoid.op(state->value[v], rev_aggregate_or_e(state->left[v]))
                );
            }
        }
    }
    void toggle(int v){
        if(v == -1) return;
        std::swap(state->left[v], state->right[v]);
        if constexpr(stores_reverse){
            using std::swap;
            if constexpr(shares_multiplier) swap(state->aggregate[v].addend, state->rev_aggregate[v]);
            else swap(state->aggregate[v], state->rev_aggregate[v]);
        }
        state->reversed[v] = !state->reversed[v];
    }
    void push(int v){
        if(!state->reversed[v]) return;
        toggle(state->left[v]);
        toggle(state->right[v]);
        state->reversed[v] = false;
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
    void add_path_sum_vertex(int v, const S& delta){
        check_vertex(v, "library assertion fault: range violation (get).");
        access(v);
        state->value[v] = S(state->value[v]) + delta;
        track_value(state->value[v]);
        pull(v);
    }
    void link_through_isolated_vertex(int first, int middle, int second, const S& value){
        make_root_unchecked(first);
        state->value[middle] = state->aggregate[middle] = value;
        track_value(value);
        if constexpr(stores_reverse) state->rev_aggregate[middle] = reversed_value(value);
        state->parent[first] = middle;
        state->parent[middle] = second;
    }
    bool replace_exposed_middle_vertex(int middle, int second, const S& value){
        splay(middle);
        const int left = state->left[middle], right = state->right[middle];
        if(left == -1 || right == -1) return false;
        // The left path keeps its path-parent through the isolated edge vertex.
        state->left[middle] = state->right[middle] = -1;
        state->parent[right] = -1;
        state->parent[middle] = second;
        if constexpr(stores_path_size) state->size[middle] = 1;
        state->value[middle] = state->aggregate[middle] = value;
        track_value(value);
        if constexpr(stores_reverse) state->rev_aggregate[middle] = reversed_value(value);
        return true;
    }
    int kth_in_auxiliary_tree(int v, int k) requires(stores_path_size){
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
    explicit LinkCutTree(int n = (MAX_SIZE < 0 ? 0 : MAX_SIZE)): _n(n), state(nullptr){
        if(n < 0 || (MAX_SIZE >= 0 && MAX_SIZE < n))[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (constructor).");
        }
        state = std::make_unique<State>(_n);
        for(int k = 0; k < (MAX_SIZE < 0 ? _n : MAX_SIZE); k++){
            state->left[k] = state->right[k] = state->parent[k] = -1;
            if constexpr(stores_path_size) state->size[k] = 1;
            state->reversed[k] = false;
            state->value[k] = Monoid.e();
            state->aggregate[k] = Monoid.e();
            if constexpr(stores_reverse) state->rev_aggregate[k] = reversed_value(Monoid.e());
        }
    }
    explicit LinkCutTree(const std::vector<S>& values):
        LinkCutTree(cpplib_detail::checked_int_size(values.size())){
        if(values.size() > static_cast<std::size_t>(MAX_SIZE))[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (constructor).");
        }
        for(int k = 0; k < _n; k++){
            state->value[k] = values[static_cast<std::size_t>(k)];
            state->aggregate[k] = state->value[k];
            if constexpr(stores_reverse) state->rev_aggregate[k] = reversed_value(state->value[k]);
            track_value(state->value[k]);
        }
    }

    LinkCutTree(const LinkCutTree&) = delete;
    LinkCutTree& operator=(const LinkCutTree&) = delete;
    LinkCutTree(LinkCutTree&&) = default;
    LinkCutTree& operator=(LinkCutTree&&) = default;

    int add_vertex(const S& input = Monoid.e()) requires(MAX_SIZE < 0){
        const S initial = input;
        const int next_size = cpplib_detail::checked_int_size(static_cast<std::size_t>(_n) + 1);
        state->left.ensure(static_cast<std::size_t>(next_size));
        state->right.ensure(static_cast<std::size_t>(next_size));
        state->parent.ensure(static_cast<std::size_t>(next_size));
        if constexpr(stores_path_size) state->size.ensure(static_cast<std::size_t>(next_size));
        state->reversed.ensure(static_cast<std::size_t>(next_size));
        state->value.ensure(static_cast<std::size_t>(next_size));
        state->aggregate.ensure(static_cast<std::size_t>(next_size));
        if constexpr(stores_reverse) state->rev_aggregate.ensure(static_cast<std::size_t>(next_size));
        const int vertex = _n;
        state->left[vertex] = state->right[vertex] = state->parent[vertex] = -1;
        if constexpr(stores_path_size) state->size[vertex] = 1;
        state->reversed[vertex] = false;
        state->value[vertex] = state->aggregate[vertex] = initial;
        track_value(initial);
        if constexpr(stores_reverse) state->rev_aggregate[vertex] = reversed_value(initial);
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
        track_value(x);
        pull(v);
    }
    S get(int v){
        check_vertex(v, "library assertion fault: range violation (get).");
        access(v);
        return state->value[v];
    }
    S path_prod(int u, int v){
        check_vertex(u, "library assertion fault: range violation (path_prod).");
        check_vertex(v, "library assertion fault: range violation (path_prod).");
        make_root_unchecked(u);
        access(v);
        return state->aggregate[v];
    }
    int path_size(int u, int v) requires(stores_path_size){
        check_vertex(u, "library assertion fault: range violation (path_size).");
        check_vertex(v, "library assertion fault: range violation (path_size).");
        if(!expose_path_unchecked(u, v)) return -1;
        return state->size[v];
    }
    int kth_on_path(int u, int v, int k) requires(stores_path_size){
        check_vertex(u, "library assertion fault: range violation (kth_on_path).");
        check_vertex(v, "library assertion fault: range violation (kth_on_path).");
        if(k < 0 || !expose_path_unchecked(u, v) || state->size[v] <= k) return -1;
        return kth_in_auxiliary_tree(v, k);
    }
    int jump(int u, int v, int k) requires(stores_path_size){
        return kth_on_path(u, v, k);
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_TREE_DYNAMIC_FOREST_LINK_CUT_TREE_HPP_INCLUDED
