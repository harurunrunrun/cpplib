#ifndef CPPLIB_SRC_ALGORITHM_STRING_PALINDROME_DEQUE_PALINDROMIC_TREE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_PALINDROME_DEQUE_PALINDROMIC_TREE_HPP_INCLUDED

#include "../../../structure/array/static_or_vector.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <vector>

struct DequePalindromeStatistics{
    int distinct_palindromes;
    int longest_prefix;
    int longest_suffix;
};

template<int ALPHABET, int MAX_NODES = -1, int MAX_LENGTH = -1, char OFFSET = 'a'>
struct DequePalindromicTree{
    static_assert(ALPHABET > 0);
    static_assert(MAX_NODES == -1 || MAX_NODES >= 2);
    static_assert(MAX_LENGTH == -1 || MAX_LENGTH > 0);

private:
    static constexpr int ODD_ROOT = 0;
    static constexpr int EVEN_ROOT = 1;
    // Transitions lead to palindrome nodes, whose indices start at 2.
    static constexpr int NO_TRANSITION = 0;
    static constexpr bool fixed_nodes = MAX_NODES >= 0 && MAX_LENGTH >= 0;
    static constexpr int node_batch = 64;

    struct Node{
        std::array<int, ALPHABET> next;
        int parent;
        int link;
        int quick;
        int length;
        int surface_count;
        int link_count;
    };

    struct DequeNode{
        int character = 0;
        int prefix_surface = EVEN_ROOT;
        int suffix_surface = EVEN_ROOT;
    };

    struct CircularDeque{
        std::unique_ptr<cpplib_detail::StaticOrVector<DequeNode, ((MAX_NODES < 0 || MAX_LENGTH < 0) ? -1 : static_cast<std::ptrdiff_t>(MAX_LENGTH))>> data =
            std::make_unique<cpplib_detail::StaticOrVector<DequeNode, ((MAX_NODES < 0 || MAX_LENGTH < 0) ? -1 : static_cast<std::ptrdiff_t>(MAX_LENGTH))>>();
        int begin = 0;
        int count = 0;

        CircularDeque(){ data->resize(MAX_LENGTH < 0 ? 1 : MAX_LENGTH); }
        void ensure_space(){
            if constexpr(MAX_LENGTH < 0){
                if(static_cast<std::size_t>(count) < data->size()) return;
                std::vector<DequeNode> saved(static_cast<std::size_t>(count));
                for(int i = 0; i < count; ++i) saved[static_cast<std::size_t>(i)] = (*this)[i];
                data->resize(data->size() * 2);
                begin = 0;
                for(int i = 0; i < count; ++i) (*data)[static_cast<std::size_t>(i)] = saved[static_cast<std::size_t>(i)];
            }
        }

        int physical_index(int index) const{
            int result = begin + index;
            if(result >= static_cast<int>(data->size())) result -= static_cast<int>(data->size());
            return result;
        }

        DequeNode& operator[](int index){
            return (*data)[static_cast<std::size_t>(physical_index(index))];
        }
        const DequeNode& operator[](int index) const{
            return (*data)[static_cast<std::size_t>(physical_index(index))];
        }
        DequeNode& front(){ return (*this)[0]; }
        const DequeNode& front() const{ return (*this)[0]; }
        DequeNode& back(){ return (*this)[count - 1]; }
        const DequeNode& back() const{ return (*this)[count - 1]; }
        bool empty() const{ return count == 0; }
        int size() const{ return count; }

        void push_back(const DequeNode& value){
            ensure_space();
            (*this)[count] = value;
            ++count;
        }
        void push_front(const DequeNode& value){
            ensure_space();
            begin = begin == 0 ? static_cast<int>(data->size()) - 1 : begin - 1;
            (*data)[static_cast<std::size_t>(begin)] = value;
            ++count;
        }
        void pop_back(){ --count; }
        void pop_front(){
            ++begin;
            if(begin == static_cast<int>(data->size())) begin = 0;
            --count;
        }
    };

    std::conditional_t<fixed_nodes, std::unique_ptr<Node[]>, std::vector<Node>> nodes;
    CircularDeque text;
    int used_nodes = 2;
    int active_nodes = 0;

    Node& node(int index){
        return nodes[static_cast<std::size_t>(index)];
    }
    const Node& node(int index) const{
        return nodes[static_cast<std::size_t>(index)];
    }

    int char_id(char c) const{
        int id = static_cast<int>(static_cast<unsigned char>(c)) -
                 static_cast<int>(static_cast<unsigned char>(OFFSET));
        if(id < 0 || ALPHABET <= id)[[unlikely]]{
            throw std::runtime_error("library assertion fault: character is out of alphabet.");
        }
        return id;
    }

    void check_push_capacity() const{
        if(text.size() == MAX_LENGTH)[[unlikely]]{
            throw std::runtime_error("library assertion fault: capacity exceeded (push).");
        }
    }

    void initialize_node_batch(int first){
        const int count = std::min(node_batch, MAX_NODES - first);
        std::fill_n(nodes.get() + first, count, Node{});
    }

    int new_node(){
        if(used_nodes == MAX_NODES)[[unlikely]]{
            throw std::runtime_error("library assertion fault: capacity exceeded (node).");
        }
        if constexpr(fixed_nodes){
            if(used_nodes % node_batch == 0) initialize_node_batch(used_nodes);
        }else{
            nodes.emplace_back();
        }
        return used_nodes++;
    }

    int back_appendable(int character, int palindrome) const{
        const int n = text.size();
        while(true){
            const Node& current = node(palindrome);
            if(current.length == -1 ||
               (current.length < n &&
                text[n - current.length - 1].character == character)){
                return palindrome;
            }
            const int suffix = current.link;
            const Node& suffix_node = node(suffix);
            if(suffix_node.length == -1 ||
               text[n - suffix_node.length - 1].character == character){
                return suffix;
            }
            palindrome = current.quick;
        }
    }

    int front_appendable(int character, int palindrome) const{
        const int n = text.size();
        while(true){
            const Node& current = node(palindrome);
            if(current.length == -1 ||
               (current.length < n && text[current.length].character == character)){
                return palindrome;
            }
            const int suffix = current.link;
            const Node& suffix_node = node(suffix);
            if(suffix_node.length == -1 ||
               text[suffix_node.length].character == character){
                return suffix;
            }
            palindrome = current.quick;
        }
    }

public:
    DequePalindromicTree(){
        if constexpr(fixed_nodes){
            // Initialize each contiguous batch before a node in it is first used.
            nodes = std::make_unique_for_overwrite<Node[]>(MAX_NODES);
            initialize_node_batch(0);
        }else{
            nodes.resize(2);
        }
        node(ODD_ROOT).length = -1;
    }

    DequePalindromicTree(const DequePalindromicTree&) = delete;
    DequePalindromicTree& operator=(const DequePalindromicTree&) = delete;
    DequePalindromicTree(DequePalindromicTree&&) = default;
    DequePalindromicTree& operator=(DequePalindromicTree&&) = default;

    int size() const{ return text.size(); }
    bool empty() const{ return text.empty(); }

    void push_back(char c){
        const int character = char_id(c);
        check_push_capacity();
        const int parent = text.empty()
            ? ODD_ROOT
            : back_appendable(character, text.back().suffix_surface);
        int palindrome = node(parent).next[static_cast<std::size_t>(character)];
        int suffix = EVEN_ROOT;

        if(palindrome == NO_TRANSITION){
            palindrome = new_node();
            node(palindrome).parent = parent;
            node(palindrome).length = node(parent).length + 2;
            if(parent != ODD_ROOT){
                const int candidate = back_appendable(character, node(parent).link);
                suffix = node(candidate).next[static_cast<std::size_t>(character)];
            }
            node(palindrome).link = suffix;
            ++node(suffix).link_count;

            text.push_back(DequeNode{character, EVEN_ROOT, EVEN_ROOT});
            const int n = text.size();
            if(node(suffix).link != ODD_ROOT &&
               text[n - node(suffix).length - 1].character ==
                   text[n - node(node(suffix).link).length - 1].character){
                node(palindrome).quick = node(suffix).quick;
            }else{
                node(palindrome).quick = node(suffix).link;
            }
            node(parent).next[static_cast<std::size_t>(character)] = palindrome;
            ++active_nodes;
        }else{
            text.push_back(DequeNode{character, EVEN_ROOT, EVEN_ROOT});
            suffix = node(palindrome).link;
        }

        const int n = text.size();
        text[n - 1].suffix_surface = palindrome;
        text[n - node(palindrome).length].prefix_surface = palindrome;
        if(node(suffix).length >= 1 &&
           text[n - node(palindrome).length + node(suffix).length - 1].suffix_surface == suffix){
            text[n - node(palindrome).length + node(suffix).length - 1].suffix_surface = EVEN_ROOT;
        }
        ++node(palindrome).surface_count;
    }

    void push_front(char c){
        const int character = char_id(c);
        check_push_capacity();
        const int parent = text.empty()
            ? ODD_ROOT
            : front_appendable(character, text.front().prefix_surface);
        int palindrome = node(parent).next[static_cast<std::size_t>(character)];
        int suffix = EVEN_ROOT;

        if(palindrome == NO_TRANSITION){
            palindrome = new_node();
            node(palindrome).parent = parent;
            node(palindrome).length = node(parent).length + 2;
            if(parent != ODD_ROOT){
                const int candidate = front_appendable(character, node(parent).link);
                suffix = node(candidate).next[static_cast<std::size_t>(character)];
            }
            node(palindrome).link = suffix;
            ++node(suffix).link_count;

            text.push_front(DequeNode{character, EVEN_ROOT, EVEN_ROOT});
            if(node(suffix).link != ODD_ROOT &&
               text[node(suffix).length].character ==
                   text[node(node(suffix).link).length].character){
                node(palindrome).quick = node(suffix).quick;
            }else{
                node(palindrome).quick = node(suffix).link;
            }
            node(parent).next[static_cast<std::size_t>(character)] = palindrome;
            ++active_nodes;
        }else{
            text.push_front(DequeNode{character, EVEN_ROOT, EVEN_ROOT});
            suffix = node(palindrome).link;
        }

        text[0].prefix_surface = palindrome;
        text[node(palindrome).length - 1].suffix_surface = palindrome;
        if(node(suffix).length >= 1 &&
           text[node(palindrome).length - node(suffix).length].prefix_surface == suffix){
            text[node(palindrome).length - node(suffix).length].prefix_surface = EVEN_ROOT;
        }
        ++node(palindrome).surface_count;
    }

    void pop_back(){
        if(text.empty())[[unlikely]]{
            throw std::runtime_error("library assertion fault: pop from empty deque.");
        }
        const int palindrome = text.back().suffix_surface;
        const int character = text.back().character;
        const int suffix = node(palindrome).link;
        const int n = text.size();
        if(node(palindrome).length >= 2 &&
           node(text[n - node(palindrome).length + node(suffix).length - 1].suffix_surface).length <
               node(suffix).length){
            text[n - node(palindrome).length + node(suffix).length - 1].suffix_surface = suffix;
            text[n - node(palindrome).length].prefix_surface = suffix;
        }else{
            text[n - node(palindrome).length].prefix_surface = EVEN_ROOT;
        }
        --node(palindrome).surface_count;
        if(node(palindrome).link_count == 0 && node(palindrome).surface_count == 0){
            node(node(palindrome).parent).next[static_cast<std::size_t>(character)] = NO_TRANSITION;
            --node(suffix).link_count;
            --active_nodes;
        }
        text.pop_back();
    }

    void pop_front(){
        if(text.empty())[[unlikely]]{
            throw std::runtime_error("library assertion fault: pop from empty deque.");
        }
        const int palindrome = text.front().prefix_surface;
        const int character = text.front().character;
        const int suffix = node(palindrome).link;
        if(node(palindrome).length >= 2 &&
           node(text[node(palindrome).length - node(suffix).length].prefix_surface).length <
               node(suffix).length){
            text[node(palindrome).length - node(suffix).length].prefix_surface = suffix;
            text[node(palindrome).length - 1].suffix_surface = suffix;
        }else{
            text[node(palindrome).length - 1].suffix_surface = EVEN_ROOT;
        }
        --node(palindrome).surface_count;
        if(node(palindrome).link_count == 0 && node(palindrome).surface_count == 0){
            node(node(palindrome).parent).next[static_cast<std::size_t>(character)] = NO_TRANSITION;
            --node(suffix).link_count;
            --active_nodes;
        }
        text.pop_front();
    }

    int distinct_palindromes() const{ return active_nodes; }
    int longest_prefix_palindrome_length() const{
        return text.empty() ? 0 : node(text.front().prefix_surface).length;
    }
    int longest_suffix_palindrome_length() const{
        return text.empty() ? 0 : node(text.back().suffix_surface).length;
    }
    DequePalindromeStatistics statistics() const{
        return {
            distinct_palindromes(),
            longest_prefix_palindrome_length(),
            longest_suffix_palindrome_length(),
        };
    }
    DequePalindromeStatistics query() const{ return statistics(); }
};

#endif  // CPPLIB_SRC_ALGORITHM_STRING_PALINDROME_DEQUE_PALINDROMIC_TREE_HPP_INCLUDED
