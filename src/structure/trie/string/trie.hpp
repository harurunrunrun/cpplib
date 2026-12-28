#ifndef CPPLIB_SRC_STRUCTURE_TRIE_STRING_TRIE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_TRIE_STRING_TRIE_HPP_INCLUDED

#include <array>
#include "../../array/static_or_vector.hpp"
#include <stdexcept>
#include <string_view>

template<int ALPHABET = 26, int MAX_NODES = -1, char OFFSET = 'a'>
struct Trie{
    static_assert(ALPHABET > 0);
    static_assert(MAX_NODES == -1 || MAX_NODES > 0);

private:
    struct Node{
        std::array<int, ALPHABET> next{};
        int pass_count = 0;
        int terminal_count = 0;
    };

    int used = 1;
    int word_count = 0;
    cpplib_detail::StaticOrVector<Node, MAX_NODES> nodes{};

    int char_id(char c) const{
        int id = static_cast<int>(c - OFFSET);
        if(id < 0 || ALPHABET <= id)[[unlikely]]{
            throw std::runtime_error("library assertion fault: character is out of alphabet.");
        }
        return id;
    }
    int new_node(){
        if constexpr(MAX_NODES < 0) nodes.ensure(cpplib_detail::checked_int_size(static_cast<std::size_t>(used) + 1));
        if(used == MAX_NODES)[[unlikely]]{
            throw std::runtime_error("library assertion fault: capacity exceeded (insert).");
        }
        int v = used++;
        nodes[v] = Node();
        return v;
    }

public:
    Trie(){
        nodes.ensure(1);
        nodes[0] = Node();
    }

    int size() const{ return word_count; }
    int node_count() const{ return used; }
    bool empty() const{ return word_count == 0; }

    bool is_prefix_free() const{
        for(int state = 0; state < used; state++){
            if(nodes[state].terminal_count > 0
                && nodes[state].pass_count != 1){
                return false;
            }
        }
        return true;
    }

    void clear(){
        // new_node() resets each slot before reuse.
        nodes[0] = Node();
        used = 1;
        word_count = 0;
    }

    int next_node(int state, char c) const{
        if(state < 0 || used <= state)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (next_node)."
            );
        }
        const int next = nodes[state].next[char_id(c)];
        return next == 0 ? -1 : next;
    }

    int terminal_count(int state) const{
        if(state < 0 || used <= state)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (terminal_count)."
            );
        }
        return nodes[state].terminal_count;
    }

    int node(std::string_view s) const{
        int v = 0;
        for(char c: s){
            int id = char_id(c);
            v = nodes[v].next[id];
            if(v == 0) return -1;
        }
        return v;
    }
    int count(std::string_view s) const{
        int v = node(s);
        return v == -1 ? 0 : nodes[v].terminal_count;
    }
    bool contains(std::string_view s) const{
        return count(s) > 0;
    }
    int prefix_count(std::string_view s) const{
        int v = node(s);
        return v == -1 ? 0 : nodes[v].pass_count;
    }

    void insert(std::string_view s){
        int v = 0;
        nodes[v].pass_count++;
        for(char c: s){
            int id = char_id(c);
            if(nodes[v].next[id] == 0) nodes[v].next[id] = new_node();
            v = nodes[v].next[id];
            nodes[v].pass_count++;
        }
        nodes[v].terminal_count++;
        word_count++;
    }
    bool erase(std::string_view s){
        if(count(s) == 0) return false;
        int v = 0;
        nodes[v].pass_count--;
        for(char c: s){
            v = nodes[v].next[char_id(c)];
            nodes[v].pass_count--;
        }
        nodes[v].terminal_count--;
        word_count--;
        return true;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_TRIE_STRING_TRIE_HPP_INCLUDED
