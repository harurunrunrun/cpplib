#ifndef CPPLIB_SRC_STRUCTURE_SEGTREE_PERSISTENT_PERSISTENT_DYNAMIC_SEGTREE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_SEGTREE_PERSISTENT_PERSISTENT_DYNAMIC_SEGTREE_HPP_INCLUDED
#include "../../array/static_or_vector.hpp"
#include "../detail/dynamic_segtree_traversal.hpp"

#include <array>
#include <cstddef>
#include <functional>
#include <limits>
#include <optional>
#include <stdexcept>
#include <type_traits>

#include "../../types/monoid/monoid.hpp"

template<auto Monoid, long long MAX_SIZE = -1, int MAX_NODES = -1, int MAX_VERSIONS = -1>
struct PersistentDynamicSegtree{
    static_assert(0 < MAX_SIZE && MAX_SIZE < 0x3FFFFFFFFFFFFFFFLL);
    static_assert(MAX_NODES >= 0);
    static_assert(MAX_VERSIONS >= 0);
    static_assert(MAX_VERSIONS < std::numeric_limits<int>::max());
    using S = typename std::remove_cvref_t<decltype(Monoid)>::S;

private:
    struct Node{
        int left = -1;
        int right = -1;
        S value;
        explicit Node(const S& value_): value(value_){}
    };

    std::array<std::optional<Node>, MAX_NODES> nodes;
    std::array<int, MAX_VERSIONS + 1> roots{};
    int node_count = 0;
    int version_count = 1;

    const S& value_ref(int node) const{
        return nodes[static_cast<std::size_t>(node)]->value;
    }
    S value_of(int node) const{
        return node == -1 ? Monoid.e() : value_ref(node);
    }
    int left_of(int node) const{ return node == -1 ? -1 : nodes[static_cast<std::size_t>(node)]->left; }
    int right_of(int node) const{ return node == -1 ? -1 : nodes[static_cast<std::size_t>(node)]->right; }

    int make_node(int left, int right, const S& value){
        auto& node = nodes[static_cast<std::size_t>(node_count)].emplace(value);
        node.left = left;
        node.right = right;
        return node_count++;
    }

    int set_impl(const cpplib_detail::DynamicSegtreePath& path, const S& value){
        int child = make_node(-1, -1, value);
        for(int i = path.size - 2; i >= 0; --i){
            const int source = path.nodes[i];
            const int left = path.right[i] ? left_of(source) : child;
            const int right = path.right[i] ? child : right_of(source);
            child = make_node(left, right, Monoid.op(value_of(left), value_of(right)));
        }
        return child;
    }

    void check_version(int version, const char* message) const{
        if(version < 0 || version_count <= version)[[unlikely]] throw std::runtime_error(message);
    }
    void reset_nodes(int snapshot){
        while(snapshot < node_count) nodes[static_cast<std::size_t>(--node_count)].reset();
    }

public:
    PersistentDynamicSegtree(){ roots.fill(-1); }
    PersistentDynamicSegtree(const PersistentDynamicSegtree&) = delete;
    PersistentDynamicSegtree& operator=(const PersistentDynamicSegtree&) = delete;

    int versions() const{ return version_count; }
    int latest_version() const{ return version_count - 1; }
    int nodes_used() const{ return node_count; }

    int set(int version, long long index, const S& value){
        check_version(version, "library assertion fault: range violation (set).");
        if(index < 0 || MAX_SIZE <= index)[[unlikely]] throw std::runtime_error("library assertion fault: range violation (set).");
        if(version_count > MAX_VERSIONS)[[unlikely]] throw std::runtime_error("library assertion fault: version capacity exceeded (set).");
        const cpplib_detail::DynamicSegtreePath path(nodes, roots[version], MAX_SIZE, index);
        if(static_cast<long long>(node_count) + path.size > MAX_NODES)[[unlikely]] throw std::runtime_error("library assertion fault: node capacity exceeded (set).");
        const int snapshot = node_count;
        try{
            const int root = set_impl(path, value);
            roots[static_cast<std::size_t>(version_count)] = root;
        }catch(...){ reset_nodes(snapshot); throw; }
        return version_count++;
    }

    int set(long long index, const S& value){ return set(latest_version(), index, value); }

    int fork(int version){
        check_version(version, "library assertion fault: range violation (fork).");
        if(version_count > MAX_VERSIONS)[[unlikely]] throw std::runtime_error("library assertion fault: version capacity exceeded (fork).");
        roots[static_cast<std::size_t>(version_count)] = roots[static_cast<std::size_t>(version)];
        return version_count++;
    }

    S get(int version, long long index) const{
        check_version(version, "library assertion fault: range violation (get).");
        if(index < 0 || MAX_SIZE <= index)[[unlikely]] throw std::runtime_error("library assertion fault: range violation (get).");
        int node = roots[static_cast<std::size_t>(version)];
        long long left = 0, right = MAX_SIZE;
        while(node != -1 && right - left > 1){
            const long long middle = left + (right - left) / 2;
            if(index < middle){ node = left_of(node); right = middle; }
            else{ node = right_of(node); left = middle; }
        }
        return value_of(node);
    }
    S get(long long index) const{ return get(latest_version(), index); }

    S prod(int version, long long left, long long right) const{
        check_version(version, "library assertion fault: range violation (prod).");
        if(left < 0 || right < left || MAX_SIZE < right)[[unlikely]] throw std::runtime_error("library assertion fault: range violation (prod).");
        if(left == right) return Monoid.e();
        return cpplib_detail::DynamicSegtreeQuery<Monoid>::prod(
            nodes, roots[version], 0, MAX_SIZE, left, right
        );
    }
    S prod(long long left, long long right) const{ return prod(latest_version(), left, right); }

    S all_prod(int version) const{
        check_version(version, "library assertion fault: range violation (all_prod).");
        return value_of(roots[static_cast<std::size_t>(version)]);
    }
    S all_prod() const{ return all_prod(latest_version()); }

    long long max_right(int version, long long left, auto predicate, auto&&... args) const{
        check_version(version, "library assertion fault: range violation (max_right).");
        if(left < 0 || MAX_SIZE < left)[[unlikely]] throw std::runtime_error("library assertion fault: range violation (max_right).");
        S sum = Monoid.e();
        if(!std::invoke(predicate, sum, args...))[[unlikely]] throw std::runtime_error("library assertion fault: f(e) must be true (max_right).");
        if(left == MAX_SIZE) return MAX_SIZE;
        long long result = cpplib_detail::DynamicSegtreeQuery<Monoid>::max_right(
            nodes, roots[version], 0, MAX_SIZE, left, sum, predicate, args...
        );
        return result == -1 ? MAX_SIZE : result;
    }
    template<class F, class... Args>
    requires std::is_invocable_v<F, S, Args...>
    long long max_right(long long left, F predicate, Args&&... args) const{ return max_right(latest_version(), left, predicate, args...); }

    long long min_left(int version, long long right, auto predicate, auto&&... args) const{
        check_version(version, "library assertion fault: range violation (min_left).");
        if(right < 0 || MAX_SIZE < right)[[unlikely]] throw std::runtime_error("library assertion fault: range violation (min_left).");
        S sum = Monoid.e();
        if(!std::invoke(predicate, sum, args...))[[unlikely]] throw std::runtime_error("library assertion fault: f(e) must be true (min_left).");
        if(right == 0) return 0;
        long long result = cpplib_detail::DynamicSegtreeQuery<Monoid>::min_left(
            nodes, roots[version], 0, MAX_SIZE, right, sum, predicate, args...
        );
        return result == -1 ? 0 : result;
    }
    template<class F, class... Args>
    requires std::is_invocable_v<F, S, Args...>
    long long min_left(long long right, F predicate, Args&&... args) const{ return min_left(latest_version(), right, predicate, args...); }
};

// Capacity omitted: vectors grow with live nodes, versions and history.
template<auto Monoid>
struct PersistentDynamicSegtree<Monoid, -1, -1, -1> {
    long long MAX_SIZE = 0;
    static constexpr int MAX_NODES = (std::numeric_limits<int>::max() - 1);
    static constexpr int MAX_VERSIONS = (std::numeric_limits<int>::max() - 1);

    void initialize_storage(long long n){
        if(n < 0 || n >= 0x3fffffffffffffffLL) throw std::length_error("segment tree shape");
        MAX_SIZE = n;
        roots.resize(1);
    }

    using S = typename std::remove_cvref_t<decltype(Monoid)>::S;

private:
    struct Node{
        int left = -1;
        int right = -1;
        S value;
        explicit Node(const S& value_): value(value_){}
    };

    cpplib_detail::StaticOrVector<std::optional<Node>, -1> nodes;
    cpplib_detail::StaticOrVector<int, -1> roots{};
    int node_count = 0;
    int version_count = 1;

    const S& value_ref(int node) const{
        return nodes[static_cast<std::size_t>(node)]->value;
    }
    S value_of(int node) const{
        return node == -1 ? Monoid.e() : value_ref(node);
    }
    int left_of(int node) const{ return node == -1 ? -1 : nodes[static_cast<std::size_t>(node)]->left; }
    int right_of(int node) const{ return node == -1 ? -1 : nodes[static_cast<std::size_t>(node)]->right; }

    int make_node(int left, int right, const S& value){
        auto& node = nodes[static_cast<std::size_t>(node_count)].emplace(value);
        node.left = left;
        node.right = right;
        return node_count++;
    }

    int set_impl(const cpplib_detail::DynamicSegtreePath& path, const S& value){
        int child = make_node(-1, -1, value);
        for(int i = path.size - 2; i >= 0; --i){
            const int source = path.nodes[i];
            const int left = path.right[i] ? left_of(source) : child;
            const int right = path.right[i] ? child : right_of(source);
            child = make_node(left, right, Monoid.op(value_of(left), value_of(right)));
        }
        return child;
    }

    void check_version(int version, const char* message) const{
        if(version < 0 || version_count <= version)[[unlikely]] throw std::runtime_error(message);
    }
    void reset_nodes(int snapshot){
        while(snapshot < node_count) nodes[static_cast<std::size_t>(--node_count)].reset();
    }

public:
    PersistentDynamicSegtree(long long n = 0){
        initialize_storage(n); roots.fill(-1); }
    PersistentDynamicSegtree(const PersistentDynamicSegtree&) = delete;
    PersistentDynamicSegtree& operator=(const PersistentDynamicSegtree&) = delete;

    int versions() const{ return version_count; }
    int latest_version() const{ return version_count - 1; }
    int nodes_used() const{ return node_count; }

    int set(int version, long long index, const S& value){
        roots.ensure(static_cast<std::size_t>(version_count) + 1);
        check_version(version, "library assertion fault: range violation (set).");
        if(index < 0 || MAX_SIZE <= index)[[unlikely]] throw std::runtime_error("library assertion fault: range violation (set).");
        if(version_count > MAX_VERSIONS)[[unlikely]] throw std::runtime_error("library assertion fault: version capacity exceeded (set).");
        const cpplib_detail::DynamicSegtreePath path(nodes, roots[version], MAX_SIZE, index);
        if(static_cast<long long>(node_count) + path.size > MAX_NODES)[[unlikely]] throw std::runtime_error("library assertion fault: node capacity exceeded (set).");
        nodes.ensure(static_cast<std::size_t>(node_count) + path.size);
        const int snapshot = node_count;
        try{
            const int root = set_impl(path, value);
            roots[static_cast<std::size_t>(version_count)] = root;
        }catch(...){ reset_nodes(snapshot); throw; }
        return version_count++;
    }

    int set(long long index, const S& value){ return set(latest_version(), index, value); }

    int fork(int version){
        roots.ensure(static_cast<std::size_t>(version_count) + 1);
        check_version(version, "library assertion fault: range violation (fork).");
        if(version_count > MAX_VERSIONS)[[unlikely]] throw std::runtime_error("library assertion fault: version capacity exceeded (fork).");
        roots[static_cast<std::size_t>(version_count)] = roots[static_cast<std::size_t>(version)];
        return version_count++;
    }

    S get(int version, long long index) const{
        check_version(version, "library assertion fault: range violation (get).");
        if(index < 0 || MAX_SIZE <= index)[[unlikely]] throw std::runtime_error("library assertion fault: range violation (get).");
        int node = roots[static_cast<std::size_t>(version)];
        long long left = 0, right = MAX_SIZE;
        while(node != -1 && right - left > 1){
            const long long middle = left + (right - left) / 2;
            if(index < middle){ node = left_of(node); right = middle; }
            else{ node = right_of(node); left = middle; }
        }
        return value_of(node);
    }
    S get(long long index) const{ return get(latest_version(), index); }

    S prod(int version, long long left, long long right) const{
        check_version(version, "library assertion fault: range violation (prod).");
        if(left < 0 || right < left || MAX_SIZE < right)[[unlikely]] throw std::runtime_error("library assertion fault: range violation (prod).");
        if(left == right) return Monoid.e();
        return cpplib_detail::DynamicSegtreeQuery<Monoid>::prod(
            nodes, roots[version], 0, MAX_SIZE, left, right
        );
    }
    S prod(long long left, long long right) const{ return prod(latest_version(), left, right); }

    S all_prod(int version) const{
        check_version(version, "library assertion fault: range violation (all_prod).");
        return value_of(roots[static_cast<std::size_t>(version)]);
    }
    S all_prod() const{ return all_prod(latest_version()); }

    long long max_right(int version, long long left, auto predicate, auto&&... args) const{
        check_version(version, "library assertion fault: range violation (max_right).");
        if(left < 0 || MAX_SIZE < left)[[unlikely]] throw std::runtime_error("library assertion fault: range violation (max_right).");
        S sum = Monoid.e();
        if(!std::invoke(predicate, sum, args...))[[unlikely]] throw std::runtime_error("library assertion fault: f(e) must be true (max_right).");
        if(left == MAX_SIZE) return MAX_SIZE;
        long long result = cpplib_detail::DynamicSegtreeQuery<Monoid>::max_right(
            nodes, roots[version], 0, MAX_SIZE, left, sum, predicate, args...
        );
        return result == -1 ? MAX_SIZE : result;
    }
    template<class F, class... Args>
    requires std::is_invocable_v<F, S, Args...>
    long long max_right(long long left, F predicate, Args&&... args) const{ return max_right(latest_version(), left, predicate, args...); }

    long long min_left(int version, long long right, auto predicate, auto&&... args) const{
        check_version(version, "library assertion fault: range violation (min_left).");
        if(right < 0 || MAX_SIZE < right)[[unlikely]] throw std::runtime_error("library assertion fault: range violation (min_left).");
        S sum = Monoid.e();
        if(!std::invoke(predicate, sum, args...))[[unlikely]] throw std::runtime_error("library assertion fault: f(e) must be true (min_left).");
        if(right == 0) return 0;
        long long result = cpplib_detail::DynamicSegtreeQuery<Monoid>::min_left(
            nodes, roots[version], 0, MAX_SIZE, right, sum, predicate, args...
        );
        return result == -1 ? 0 : result;
    }
    template<class F, class... Args>
    requires std::is_invocable_v<F, S, Args...>
    long long min_left(long long right, F predicate, Args&&... args) const{ return min_left(latest_version(), right, predicate, args...); }

};

#endif  // CPPLIB_SRC_STRUCTURE_SEGTREE_PERSISTENT_PERSISTENT_DYNAMIC_SEGTREE_HPP_INCLUDED
