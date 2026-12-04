#ifndef CPPLIB_SRC_ALGORITHM_STRING_AUTOMATA_AHO_CORASICK_REPRESENTATION_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_AUTOMATA_AHO_CORASICK_REPRESENTATION_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

#include "aho_corasick.hpp"

struct AhoCorasickRepresentation{
    std::vector<int> parent;
    std::vector<int> failure_link;
    std::vector<int> terminal_state;

    int node_count() const{
        return static_cast<int>(parent.size());
    }
};

template<int ALPHABET, int MAX_NODES = -1, char OFFSET = 'a'>
AhoCorasickRepresentation aho_corasick_representation(
    const std::vector<std::string>& patterns
){
    static_assert(ALPHABET > 0);
    static_assert(MAX_NODES == -1 || MAX_NODES > 0);

    constexpr auto row_size = std::min(static_cast<std::size_t>(ALPHABET),
        static_cast<std::size_t>(std::numeric_limits<unsigned char>::max()) + 1);
    constexpr auto dense_degree = std::max<std::size_t>(8, row_size / 16);
    struct TrieNode{
        int first_child = 0;
        int next_sibling = 0;
        int dense_row = -1;
        unsigned char symbol = 0;
        unsigned char child_count = 0;
    };
    std::vector<TrieNode> trie(1);
    std::vector<std::vector<int>> dense_rows;
    dense_rows.emplace_back(row_size);
    trie[0].dense_row = 0;
    const auto child_with_symbol = [&](int state, int symbol){
        const auto& node = trie[state];
        if(node.dense_row >= 0) return dense_rows[node.dense_row][symbol];
        for(int child = node.first_child; child != 0; child = trie[child].next_sibling){
            if(trie[child].symbol == symbol) return child;
        }
        return 0;
    };

    AhoCorasickRepresentation result;
    result.parent.push_back(0);
    result.terminal_state.reserve(patterns.size());
    for(const std::string& pattern: patterns){
        int state = 0;
        for(char character: pattern){
            const int symbol = character - OFFSET;
            if(symbol < 0 || ALPHABET <= symbol)[[unlikely]]{
                throw std::runtime_error("library assertion fault: character is out of alphabet.");
            }
            int child = child_with_symbol(state, symbol);
            if(child == 0){
                child = static_cast<int>(trie.size());
                if(child == MAX_NODES || child == std::numeric_limits<int>::max())[[unlikely]]{
                    throw std::runtime_error("library assertion fault: capacity exceeded (add).");
                }
                trie.push_back({.next_sibling = trie[state].first_child,
                    .symbol = static_cast<unsigned char>(symbol)});
                auto& parent = trie[state];
                parent.first_child = child;
                if(parent.dense_row >= 0){
                    dense_rows[parent.dense_row][symbol] = child;
                }else if(++parent.child_count == dense_degree){
                    // A dense row uses storage proportional to its number of children.
                    const auto row_index = static_cast<int>(dense_rows.size());
                    auto& row = dense_rows.emplace_back(row_size);
                    for(int edge = child; edge != 0; edge = trie[edge].next_sibling){
                        row[trie[edge].symbol] = edge;
                    }
                    parent.dense_row = row_index;
                }
                result.parent.push_back(state);
            }
            state = child;
        }
        result.terminal_state.push_back(state);
    }

    result.failure_link.resize(trie.size());
    std::vector<int> order;
    order.reserve(trie.size() - 1);
    for(int child = trie[0].first_child; child != 0; child = trie[child].next_sibling){
        order.push_back(child);
    }
    for(std::size_t index = 0; index < order.size(); ++index){
        const int state = order[index];
        for(int child = trie[state].first_child; child != 0; child = trie[child].next_sibling){
            const int symbol = trie[child].symbol;
            int failure = result.failure_link[state];
            int next = child_with_symbol(failure, symbol);
            while(next == 0 && failure != 0){
                failure = result.failure_link[failure];
                next = child_with_symbol(failure, symbol);
            }
            result.failure_link[child] = next;
            order.push_back(child);
        }
    }
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_AUTOMATA_AHO_CORASICK_REPRESENTATION_HPP_INCLUDED
