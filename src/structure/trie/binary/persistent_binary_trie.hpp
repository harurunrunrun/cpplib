#ifndef CPPLIB_SRC_STRUCTURE_TRIE_BINARY_PERSISTENT_BINARY_TRIE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_TRIE_BINARY_PERSISTENT_BINARY_TRIE_HPP_INCLUDED

#include <array>
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>
#include <type_traits>

#include "../../array/static_or_vector.hpp"

template<class T, int BIT = std::numeric_limits<std::make_unsigned_t<T>>::digits, int MAX_NODES = -1, int MAX_VERSIONS = -1>
struct PersistentBinaryTrie{
    static_assert(std::is_integral_v<T>);
    static_assert(BIT > 0);
    static_assert(BIT <= std::numeric_limits<std::make_unsigned_t<T>>::digits);
    static_assert(MAX_NODES == -1 || MAX_NODES > 0);
    static_assert(MAX_VERSIONS == -1 || MAX_VERSIONS > 0);
    using U = std::make_unsigned_t<T>;

private:
    struct Node{
        std::array<int, 2> next{};
        int count = 0;
    };

    int used = 1;
    int version_count = 1;
    cpplib_detail::StaticOrVector<Node, MAX_NODES> nodes{};
    cpplib_detail::StaticOrVector<int, MAX_VERSIONS> roots{};

    void check_version(int version) const{
        if(version < 0 || version_count <= version)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (version).");
        }
    }
    void ensure_version_capacity(){
        if(version_count == MAX_VERSIONS)[[unlikely]]{
            throw std::runtime_error("library assertion fault: capacity exceeded (version).");
        }
        if constexpr(MAX_VERSIONS < 0){
            roots.ensure(cpplib_detail::checked_int_size(static_cast<std::size_t>(version_count) + 1));
        }
    }
    int append_version(int root) noexcept{
        roots[version_count] = root;
        return version_count++;
    }
    template<int Delta>
    int update(int version, T value){
        check_version(version);
        ensure_version_capacity();
        const U x = static_cast<U>(value);
        const int old_root = roots[version];
        std::array<int, BIT + 1> path;
        if constexpr(Delta < 0){
            int vertex = old_root;
            path[0] = vertex;
            for(int depth = 0; depth < BIT; ++depth){
                if(vertex == 0) return append_version(old_root);
                const int bit = static_cast<int>((x >> (BIT - 1 - depth)) & 1U);
                vertex = nodes[vertex].next[bit];
                path[depth + 1] = vertex;
            }
            if(nodes[vertex].count == 0) return append_version(old_root);
        }
        const std::size_t needed = static_cast<std::size_t>(used) + BIT + 1;
        if constexpr(MAX_NODES >= 0){
            if(needed > static_cast<std::size_t>(MAX_NODES))[[unlikely]]{
                throw std::runtime_error("library assertion fault: capacity exceeded (node).");
            }
        }
        const int next_used = cpplib_detail::checked_int_size(needed);
        if constexpr(MAX_NODES < 0) nodes.ensure(needed);

        // 容量を確保してから経路を連続領域へコピーする。ノード 0 は空の番兵。
        const int new_root = used;
        int old_vertex = old_root;
        int vertex = new_root;
        for(int depth = 0; depth < BIT; ++depth, ++vertex){
            const int bit = static_cast<int>((x >> (BIT - 1 - depth)) & 1U);
            Node copy = nodes[old_vertex];
            if constexpr(Delta < 0) old_vertex = path[depth + 1];
            else old_vertex = copy.next[bit];
            copy.next[bit] = vertex + 1;
            copy.count += Delta;
            nodes[vertex] = copy;
        }
        nodes[vertex] = nodes[old_vertex];
        nodes[vertex].count += Delta;
        used = next_used;
        return append_version(new_root);
    }
    int count_or_zero(int v) const{
        return v == 0 ? 0 : nodes[v].count;
    }

public:
    PersistentBinaryTrie(){nodes.ensure(1); roots.ensure(1);}

    int versions() const{ return version_count; }
    int node_count() const{ return used; }
    int root(int version) const{
        check_version(version);
        return roots[version];
    }
    int fork(int version){
        check_version(version);
        ensure_version_capacity();
        return append_version(roots[version]);
    }
    int size(int version) const{
        check_version(version);
        return count_or_zero(roots[version]);
    }

    int count(int version, T value) const{
        check_version(version);
        U x = static_cast<U>(value);
        int v = roots[version];
        if(v == 0) return 0;
        for(int b = BIT - 1; b >= 0; b--){
            int bit = static_cast<int>((x >> b) & 1U);
            v = nodes[v].next[bit];
            if(v == 0) return 0;
        }
        return nodes[v].count;
    }
    bool contains(int version, T value) const{
        return count(version, value) > 0;
    }
    int insert(int version, T value){
        return update<1>(version, value);
    }
    int erase(int version, T value){
        return update<-1>(version, value);
    }

    std::optional<T> kth(int version, int k, T xor_value = 0) const{
        check_version(version);
        if(k < 0 || size(version) <= k) return std::nullopt;
        U x = static_cast<U>(xor_value);
        U result = 0;
        int v = roots[version];
        for(int b = BIT - 1; b >= 0; b--){
            int xb = static_cast<int>((x >> b) & 1U);
            int left = nodes[v].next[xb];
            int left_count = count_or_zero(left);
            int bit;
            if(k < left_count){
                bit = xb;
                v = left;
            }else{
                k -= left_count;
                bit = xb ^ 1;
                v = nodes[v].next[bit];
            }
            if(bit) result |= U(1) << b;
        }
        return static_cast<T>(result);
    }
    std::optional<T> min_element(int version, T xor_value = 0) const{
        return kth(version, 0, xor_value);
    }
    std::optional<T> max_element(int version, T xor_value = 0) const{
        return kth(version, size(version) - 1, xor_value);
    }
    int count_less(int version, T value, T xor_value = 0) const{
        check_version(version);
        const U x = static_cast<U>(value);
        const U path = x ^ static_cast<U>(xor_value);
        int v = roots[version];
        if(v == 0 || x == 0) return 0;
        int count = nodes[v].count;
        int result = 0;
        for(int b = BIT - 1; b >= 0; --b){
            v = nodes[v].next[(path >> b) & 1U];
            const int next_count = nodes[v].count;
            // At a set bit of the threshold, all values in the other branch are smaller.
            if((x >> b) & 1U) result += count - next_count;
            if(next_count == 0) break;
            count = next_count;
        }
        return result;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_TRIE_BINARY_PERSISTENT_BINARY_TRIE_HPP_INCLUDED
