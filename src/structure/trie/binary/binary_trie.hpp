#ifndef CPPLIB_SRC_STRUCTURE_TRIE_BINARY_BINARY_TRIE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_TRIE_BINARY_BINARY_TRIE_HPP_INCLUDED

#include <array>
#include <limits>
#include "../../array/static_or_vector.hpp"
#include <optional>
#include <stdexcept>
#include <type_traits>

template<class T, int BIT = std::numeric_limits<std::make_unsigned_t<T>>::digits, int MAX_NODES = -1>
struct BinaryTrie{
    static_assert(std::is_integral_v<T>);
    static_assert(BIT > 0);
    static_assert(MAX_NODES == -1 || MAX_NODES > 0);
    using U = std::make_unsigned_t<T>;
    static_assert(BIT <= std::numeric_limits<U>::digits);

private:
    struct Node{
        std::array<int, 2> next{};
        int count = 0;
    };

    int used = 1;
    cpplib_detail::StaticOrVector<Node, MAX_NODES> nodes{};

    int count_or_zero(int v) const{
        return v == 0 ? 0 : nodes[v].count;
    }

    template<bool Maximum>
    std::optional<T> extreme(T xor_value) const{
        if(empty()) return std::nullopt;
        const U x = static_cast<U>(xor_value);
        U value = 0;
        int v = 0;
        for(int bit = BIT - 1; bit >= 0; --bit){
            int branch = static_cast<int>((x >> bit) & 1U) ^ static_cast<int>(Maximum);
            int next = nodes[v].next[branch];
            if(count_or_zero(next) == 0){
                branch ^= 1;
                next = nodes[v].next[branch];
            }
            value |= static_cast<U>(branch) << bit;
            v = next;
        }
        return static_cast<T>(value);
    }

public:
    BinaryTrie(){
        nodes.ensure(1);
        nodes[0] = Node();
    }

    int size() const{ return nodes[0].count; }
    int node_count() const{ return used; }
    bool empty() const{ return size() == 0; }

    void insert(T value){
        const U x = static_cast<U>(value);
        if(size() == std::numeric_limits<int>::max())[[unlikely]]{
            throw std::overflow_error("BinaryTrie size exceeds int range");
        }
        int v = 0;
        ++nodes[v].count;
        int bit = BIT - 1;
        for(; bit >= 0; --bit){
            const int next = nodes[v].next[(x >> bit) & 1U];
            if(next == 0) break;
            v = next;
            ++nodes[v].count;
        }
        if(bit < 0) return;
        const auto required = static_cast<std::size_t>(used) + bit + 1;
        try{
            if constexpr(MAX_NODES < 0){
                nodes.ensure(cpplib_detail::checked_int_size(required));
            }else if(required > nodes.capacity())[[unlikely]]{
                throw std::runtime_error("library assertion fault: capacity exceeded (insert).");
            }
        }catch(...){
            // No new node has been linked. Restore the counts on the existing prefix.
            int current = 0;
            for(int offset = BIT - 1;; --offset){
                --nodes[current].count;
                if(offset == bit) break;
                current = nodes[current].next[(x >> offset) & 1U];
            }
            throw;
        }
        for(; bit >= 0; --bit){
            const int next = used++;
            nodes[v].next[(x >> bit) & 1U] = next;
            nodes[next].count = 1;
            v = next;
        }
    }
    int count(T value) const{
        U x = static_cast<U>(value);
        int v = 0;
        for(int b = BIT - 1; b >= 0; b--){
            int bit = static_cast<int>((x >> b) & 1U);
            v = nodes[v].next[bit];
            if(v == 0) return 0;
        }
        return nodes[v].count;
    }
    bool contains(T value) const{
        return count(value) > 0;
    }
    bool erase(T value){
        const U x = static_cast<U>(value);
        std::array<int, BIT + 1> path;
        path[0] = 0;
        int v = 0;
        for(int bit = BIT - 1; bit >= 0; --bit){
            v = nodes[v].next[(x >> bit) & 1U];
            if(v == 0) return false;
            path[BIT - bit] = v;
        }
        if(nodes[v].count == 0) return false;
        for(int node: path) --nodes[node].count;
        return true;
    }

    std::optional<T> kth(int k, T xor_value = 0) const{
        if(k < 0 || size() <= k) return std::nullopt;
        U x = static_cast<U>(xor_value);
        U result = 0;
        int v = 0;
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
    std::optional<T> min_element(T xor_value = 0) const{
        return extreme<false>(xor_value);
    }
    std::optional<T> max_element(T xor_value = 0) const{
        return extreme<true>(xor_value);
    }
    int count_less(T value, T xor_value = 0) const{
        U x = static_cast<U>(value);
        U y = static_cast<U>(xor_value);
        int v = 0;
        int result = 0;
        for(int b = BIT - 1; b >= 0; b--){
            int xb = static_cast<int>((x >> b) & 1U);
            int yb = static_cast<int>((y >> b) & 1U);
            if(xb == 1){
                result += count_or_zero(nodes[v].next[yb]);
                v = nodes[v].next[yb ^ 1];
            }else{
                v = nodes[v].next[yb];
            }
            if(v == 0) break;
        }
        return result;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_TRIE_BINARY_BINARY_TRIE_HPP_INCLUDED
