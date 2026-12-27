#ifndef CPPLIB_SRC_STRUCTURE_SEGTREE_PARTIALLY_PERSISTENT_PARTIALLY_PERSISTENT_SEGTREE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_SEGTREE_PARTIALLY_PERSISTENT_PARTIALLY_PERSISTENT_SEGTREE_HPP_INCLUDED
#include "../../array/static_or_vector.hpp"
#include "../detail/segtree_product.hpp"

#include <array>
#include <cstddef>
#include <functional>
#include <limits>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>
#include "../../persistence/partially_persistent_storage.hpp"
#include "../../types/monoid/monoid.hpp"

template<auto Monoid, int MAX_SIZE = -1, int MAX_UPDATE = -1>
struct PartiallyPersistentSegtree{
    static_assert(MAX_SIZE > 0);
    static_assert(MAX_UPDATE >= 0);

    using S = typename std::remove_cvref_t<decltype(Monoid)>::S;

    static constexpr int sz = []{
        int res = 1;
        while(res < MAX_SIZE) res <<= 1;
        return res;
    }();
    static constexpr int height = []{
        int res = 1, h = 0;
        while(res < MAX_SIZE){ res <<= 1; h++; }
        return h;
    }();

private:
    static_assert(
        static_cast<std::size_t>(MAX_UPDATE) <=
        static_cast<std::size_t>(std::numeric_limits<int>::max()) /
        static_cast<std::size_t>(height + 1)
    );
    static constexpr int change_capacity = MAX_UPDATE * (height + 1);

    int _n = 0;
    int version_count = 1;
    PartiallyPersistentStorage<S, 2 * sz, change_capacity> data;

    void check_version(int version, const char* message) const{
        if(version < 0 || version_count <= version)[[unlikely]]{
            throw std::runtime_error(message);
        }
    }

    void initialize(int n, const S* values){
        if(n < 0 || MAX_SIZE < n)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (constructor)."
            );
        }
        _n = n;
        // 最大の添字から初期化すると、可変長版の領域を一度で確保できる。
        for(int k = sz - 1; k >= 0; --k){
            if(k < n && values != nullptr) data.initialize(k + sz, values[k]);
            else data.initialize(k + sz, Monoid.e());
        }
        for(int k = sz - 1; k > 0; --k){
            data.initialize(k, Monoid.op(data.current(2 * k), data.current(2 * k + 1)));
        }
        data.initialize(0, Monoid.e());
    }

    struct VersionView{
        using value_type = S;
        const PartiallyPersistentSegtree& tree;
        int version;

        const S& operator[](int node) const{
            return version == tree.latest_version() ?
                tree.data.current(node) : tree.data.get(node, version);
        }
    };

    S prod_impl(int version, int node, int l, int r, int ql, int qr) const{
        if(r <= ql || qr <= l) return Monoid.e();
        if(ql <= l && r <= qr) return data.get(node, version);
        int mid = l + (r - l) / 2;
        return Monoid.op(
            prod_impl(version, 2 * node, l, mid, ql, qr),
            prod_impl(version, 2 * node + 1, mid, r, ql, qr)
        );
    }

public:
    PartiallyPersistentSegtree(const PartiallyPersistentSegtree&) = delete;
    PartiallyPersistentSegtree& operator=(const PartiallyPersistentSegtree&) = delete;
    PartiallyPersistentSegtree(PartiallyPersistentSegtree&&) = delete;
    PartiallyPersistentSegtree& operator=(PartiallyPersistentSegtree&&) = delete;

    explicit PartiallyPersistentSegtree(int n = MAX_SIZE){ initialize(n, nullptr); }
    explicit PartiallyPersistentSegtree(const std::vector<S>& v){
        initialize(static_cast<int>(v.size()), v.data());
    }
    template<std::size_t N>
    explicit PartiallyPersistentSegtree(const std::array<S, N>& v){
        static_assert(N <= static_cast<std::size_t>(MAX_SIZE));
        initialize(static_cast<int>(N), v.data());
    }

    int size() const{ return _n; }
    int versions() const{ return version_count; }
    int latest_version() const{ return version_count - 1; }

    int set(int k, const S& x){
        if(k < 0 || _n <= k)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (set).");
        }
        if(version_count > MAX_UPDATE)[[unlikely]]{
            throw std::runtime_error("library assertion fault: version capacity exceeded (set).");
        }
        int snapshot = data.changes();
        try{
            int node = k + sz;
            data.write(node, version_count, x);
            while(node >>= 1){
                data.write(
                    node, version_count,
                    Monoid.op(data.current(2 * node), data.current(2 * node + 1))
                );
            }
        }catch(...){
            data.rollback(snapshot);
            throw;
        }
        return version_count++;
    }

    S get(int version, int k) const{
        check_version(version, "library assertion fault: range violation (get).");
        if(k < 0 || _n <= k)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (get).");
        }
        return data.get(k + sz, version);
    }
    S get(int k) const{ return get(latest_version(), k); }

    S prod(int version, int l, int r) const{
        check_version(version, "library assertion fault: range violation (prod).");
        if(l < 0 || r < l || _n < r)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (prod).");
        }
        if constexpr(std::is_assignable_v<S&, S> && std::is_move_constructible_v<S>){
            return cpplib_detail::segtree_product<Monoid>(VersionView{*this, version}, sz, l, r);
        }else{
            // 代入できない型でも、積の値を直接構築して返せる。
            return prod_impl(version, 1, 0, sz, l, r);
        }
    }
    S prod(int l, int r) const{ return prod(latest_version(), l, r); }

    S all_prod(int version) const{
        check_version(version, "library assertion fault: range violation (all_prod).");
        return data.get(1, version);
    }
    S all_prod() const{ return all_prod(latest_version()); }

    int max_right(int version, int l, auto f, auto&&... args) const{
        check_version(version, "library assertion fault: range violation (max_right).");
        if(l < 0 || _n < l)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (max_right).");
        }
        S sm = Monoid.e();
        if(!std::invoke(f, sm, args...))[[unlikely]]{
            throw std::runtime_error("library assertion fault: identity violation (max_right).");
        }
        if(l == _n) return _n;
        return cpplib_detail::segtree_max_right<Monoid>(
            VersionView{*this, version}, sz, _n, l, sm, f, args...
        );
    }
    int max_right(int l, auto f, auto&&... args) const{
        return max_right(latest_version(), l, f, std::forward<decltype(args)>(args)...);
    }

    int min_left(int version, int r, auto f, auto&&... args) const{
        check_version(version, "library assertion fault: range violation (min_left).");
        if(r < 0 || _n < r)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (min_left).");
        }
        S sm = Monoid.e();
        if(!std::invoke(f, sm, args...))[[unlikely]]{
            throw std::runtime_error("library assertion fault: identity violation (min_left).");
        }
        if(r == 0) return 0;
        return cpplib_detail::segtree_min_left<Monoid>(
            VersionView{*this, version}, sz, r, sm, f, args...
        );
    }
    int min_left(int r, auto f, auto&&... args) const{
        return min_left(latest_version(), r, f, std::forward<decltype(args)>(args)...);
    }
};

// Capacity omitted: vectors grow with live nodes, versions and history.
template<auto Monoid>
struct PartiallyPersistentSegtree<Monoid, -1, -1> {
    long long MAX_SIZE = 0;
    static constexpr int MAX_UPDATE = (std::numeric_limits<int>::max() - 1);

    void initialize_storage(long long n){
        if(n < 0 || n >= 0x3fffffffffffffffLL) throw std::length_error("segment tree shape");
        if(n > (1 << 28)) throw std::length_error("segment tree index range");
        MAX_SIZE = n;
        sz = [&]{
        int res = 1;
        while(res < MAX_SIZE) res <<= 1;
        return res;
    }();
        height = [&]{
        int res = 1, h = 0;
        while(res < MAX_SIZE){ res <<= 1; h++; }
        return h;
    }();
    }

    using S = typename std::remove_cvref_t<decltype(Monoid)>::S;

    int sz = 1;
    int height = 0;

private:

    static constexpr int change_capacity = (std::numeric_limits<int>::max() - 1);

    int _n = 0;
    int version_count = 1;
    PartiallyPersistentStorage<S, -1, -1> data;

    void check_version(int version, const char* message) const{
        if(version < 0 || version_count <= version)[[unlikely]]{
            throw std::runtime_error(message);
        }
    }

    void initialize(int n, const S* values){
        initialize_storage(n);
        if(n < 0 || MAX_SIZE < n)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (constructor)."
            );
        }
        _n = n;
        // 最大の添字から初期化すると、可変長版の領域を一度で確保できる。
        for(int k = sz - 1; k >= 0; --k){
            if(k < n && values != nullptr) data.initialize(k + sz, values[k]);
            else data.initialize(k + sz, Monoid.e());
        }
        for(int k = sz - 1; k > 0; --k){
            data.initialize(k, Monoid.op(data.current(2 * k), data.current(2 * k + 1)));
        }
        data.initialize(0, Monoid.e());
    }

    struct VersionView{
        using value_type = S;
        const PartiallyPersistentSegtree& tree;
        int version;

        const S& operator[](int node) const{
            return version == tree.latest_version() ?
                tree.data.current(node) : tree.data.get(node, version);
        }
    };

    S prod_impl(int version, int node, int l, int r, int ql, int qr) const{
        if(r <= ql || qr <= l) return Monoid.e();
        if(ql <= l && r <= qr) return data.get(node, version);
        int mid = l + (r - l) / 2;
        return Monoid.op(
            prod_impl(version, 2 * node, l, mid, ql, qr),
            prod_impl(version, 2 * node + 1, mid, r, ql, qr)
        );
    }

public:
    PartiallyPersistentSegtree(const PartiallyPersistentSegtree&) = delete;
    PartiallyPersistentSegtree& operator=(const PartiallyPersistentSegtree&) = delete;
    PartiallyPersistentSegtree(PartiallyPersistentSegtree&&) = delete;
    PartiallyPersistentSegtree& operator=(PartiallyPersistentSegtree&&) = delete;

    explicit PartiallyPersistentSegtree(int n = 0){ initialize(n, nullptr); }
    explicit PartiallyPersistentSegtree(const std::vector<S>& v){
        initialize(cpplib_detail::checked_int_size(v.size()), v.data());
    }
    template<std::size_t N>
    explicit PartiallyPersistentSegtree(const std::array<S, N>& v){

        initialize(static_cast<int>(N), v.data());
    }

    int size() const{ return _n; }
    int versions() const{ return version_count; }
    int latest_version() const{ return version_count - 1; }

    int set(int k, const S& x){
        if(k < 0 || _n <= k)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (set).");
        }
        if(version_count > MAX_UPDATE)[[unlikely]]{
            throw std::runtime_error("library assertion fault: version capacity exceeded (set).");
        }
        int snapshot = data.changes();
        try{
            int node = k + sz;
            data.write(node, version_count, x);
            while(node >>= 1){
                data.write(
                    node, version_count,
                    Monoid.op(data.current(2 * node), data.current(2 * node + 1))
                );
            }
        }catch(...){
            data.rollback(snapshot);
            throw;
        }
        return version_count++;
    }

    S get(int version, int k) const{
        check_version(version, "library assertion fault: range violation (get).");
        if(k < 0 || _n <= k)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (get).");
        }
        return data.get(k + sz, version);
    }
    S get(int k) const{ return get(latest_version(), k); }

    S prod(int version, int l, int r) const{
        check_version(version, "library assertion fault: range violation (prod).");
        if(l < 0 || r < l || _n < r)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (prod).");
        }
        if constexpr(std::is_assignable_v<S&, S> && std::is_move_constructible_v<S>){
            return cpplib_detail::segtree_product<Monoid>(VersionView{*this, version}, sz, l, r);
        }else{
            // 代入できない型でも、積の値を直接構築して返せる。
            return prod_impl(version, 1, 0, sz, l, r);
        }
    }
    S prod(int l, int r) const{ return prod(latest_version(), l, r); }

    S all_prod(int version) const{
        check_version(version, "library assertion fault: range violation (all_prod).");
        return data.get(1, version);
    }
    S all_prod() const{ return all_prod(latest_version()); }

    int max_right(int version, int l, auto f, auto&&... args) const{
        check_version(version, "library assertion fault: range violation (max_right).");
        if(l < 0 || _n < l)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (max_right).");
        }
        S sm = Monoid.e();
        if(!std::invoke(f, sm, args...))[[unlikely]]{
            throw std::runtime_error("library assertion fault: identity violation (max_right).");
        }
        if(l == _n) return _n;
        return cpplib_detail::segtree_max_right<Monoid>(
            VersionView{*this, version}, sz, _n, l, sm, f, args...
        );
    }
    int max_right(int l, auto f, auto&&... args) const{
        return max_right(latest_version(), l, f, std::forward<decltype(args)>(args)...);
    }

    int min_left(int version, int r, auto f, auto&&... args) const{
        check_version(version, "library assertion fault: range violation (min_left).");
        if(r < 0 || _n < r)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (min_left).");
        }
        S sm = Monoid.e();
        if(!std::invoke(f, sm, args...))[[unlikely]]{
            throw std::runtime_error("library assertion fault: identity violation (min_left).");
        }
        if(r == 0) return 0;
        return cpplib_detail::segtree_min_left<Monoid>(
            VersionView{*this, version}, sz, r, sm, f, args...
        );
    }
    int min_left(int r, auto f, auto&&... args) const{
        return min_left(latest_version(), r, f, std::forward<decltype(args)>(args)...);
    }

};

#endif  // CPPLIB_SRC_STRUCTURE_SEGTREE_PARTIALLY_PERSISTENT_PARTIALLY_PERSISTENT_SEGTREE_HPP_INCLUDED
