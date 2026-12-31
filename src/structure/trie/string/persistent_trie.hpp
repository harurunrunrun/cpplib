#ifndef CPPLIB_SRC_STRUCTURE_TRIE_STRING_PERSISTENT_TRIE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_TRIE_STRING_PERSISTENT_TRIE_HPP_INCLUDED

#include <array>
#include <bit>
#include "../../array/static_or_vector.hpp"
#include <limits>
#include <stdexcept>
#include <string_view>

template<int ALPHABET = 26, int MAX_NODES = -1, int MAX_VERSIONS = -1, char OFFSET = 'a'>
struct PersistentTrie{
    static_assert(ALPHABET > 0);
    static_assert(MAX_NODES == -1 || MAX_NODES > 0);
    static_assert(MAX_VERSIONS == -1 || MAX_VERSIONS > 0);

private:
    struct Node{
        std::array<int, ALPHABET> next{};
        int pass_count = 0;
        int terminal_count = 0;
    };

    int used = 1;
    int version_count = 1;
    cpplib_detail::StaticOrVector<Node, MAX_NODES> nodes{};
    cpplib_detail::StaticOrVector<int, MAX_VERSIONS> roots{};

    int char_id(char c) const{
        int id = static_cast<int>(c - OFFSET);
        if(id < 0 || ALPHABET <= id)[[unlikely]]{
            throw std::runtime_error("library assertion fault: character is out of alphabet.");
        }
        return id;
    }
    void check_version(int version) const{
        if(version < 0 || version_count <= version)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (version).");
        }
    }
    void check_version_capacity() const{
        if(version_count == MAX_VERSIONS)[[unlikely]]{
            throw std::runtime_error("library assertion fault: capacity exceeded (version).");
        }
    }
    int new_version(int root){
        if constexpr(MAX_VERSIONS < 0) roots.ensure(cpplib_detail::checked_int_size(static_cast<std::size_t>(version_count) + 1));
        roots[version_count] = root;
        return version_count++;
    }
    template<int Delta>
    int update(int version, std::string_view s){
        check_version_capacity();
        constexpr int limit = MAX_NODES < 0 ? std::numeric_limits<int>::max() : MAX_NODES;
        const auto remaining = static_cast<std::size_t>(limit - used);
        if constexpr(Delta > 0){
            // Check only the characters reached before capacity would run out.
            for(char c: s.substr(0, remaining)) char_id(c);
        }
        if(s.size() >= remaining)[[unlikely]]{
            if constexpr(MAX_NODES < 0) throw std::length_error("array size exceeds the index type");
            throw std::runtime_error("library assertion fault: capacity exceeded (node).");
        }
        if constexpr(MAX_NODES < 0){
            const std::size_t needed = static_cast<std::size_t>(used) + s.size() + 1;
            // Keep geometric growth independent of the lengths of the first few keys.
            if(needed > nodes.capacity()) nodes.reserve(std::bit_ceil(needed));
            nodes.ensure(needed);
        }
        const int result = new_version(used);

        // No operation below can throw. Unused nodes are still value-initialized.
        int old = roots[version];
        for(char c: s){
            const int id = c - OFFSET;
            if(Delta < 0 || old != 0){
                nodes[used] = nodes[old];
                old = nodes[old].next[id];
            }
            nodes[used].pass_count += Delta;
            nodes[used].next[id] = used + 1;
            ++used;
        }
        if(Delta < 0 || old != 0) nodes[used] = nodes[old];
        nodes[used].pass_count += Delta;
        nodes[used].terminal_count += Delta;
        ++used;
        return result;
    }

public:
    PersistentTrie(){
        if constexpr(MAX_NODES == 1){
            throw std::runtime_error("library assertion fault: capacity exceeded (node).");
        }
        nodes.ensure(2); roots.ensure(1);
        roots[0] = used++;
    }

    int versions() const{ return version_count; }
    int node_count() const{ return used; }
    int root(int version) const{
        check_version(version);
        return roots[version];
    }

    int fork(int version){
        check_version(version);
        check_version_capacity();
        return new_version(roots[version]);
    }
    int node(int version, std::string_view s) const{
        check_version(version);
        int v = roots[version];
        for(char c: s){
            int id = char_id(c);
            if(v != 0) v = nodes[v].next[id];
        }
        return v == 0 ? -1 : v;
    }
    int count(int version, std::string_view s) const{
        int v = node(version, s);
        return v == -1 ? 0 : nodes[v].terminal_count;
    }
    bool contains(int version, std::string_view s) const{
        return count(version, s) > 0;
    }
    int prefix_count(int version, std::string_view s) const{
        int v = node(version, s);
        return v == -1 ? 0 : nodes[v].pass_count;
    }
    int size(int version) const{
        check_version(version);
        return nodes[roots[version]].pass_count;
    }

    int insert(int version, std::string_view s){
        check_version(version);
        return update<1>(version, s);
    }
    int erase(int version, std::string_view s){
        if(count(version, s) == 0) return fork(version);
        return update<-1>(version, s);
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_TRIE_STRING_PERSISTENT_TRIE_HPP_INCLUDED
