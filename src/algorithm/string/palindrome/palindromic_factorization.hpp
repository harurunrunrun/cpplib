#ifndef CPPLIB_SRC_ALGORITHM_STRING_PALINDROME_PALINDROMIC_FACTORIZATION_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_PALINDROME_PALINDROMIC_FACTORIZATION_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

struct PalindromicFactorizationResult{
    int factor_count = 0;
    std::vector<std::pair<int, int>> factors;
};

inline PalindromicFactorizationResult palindromic_factorization(
    const std::string& text
){
    if(text.empty()) return {};
    if(text.size() > static_cast<std::size_t>(std::numeric_limits<int>::max() - 2)){
        throw std::length_error("palindrome text exceeds int index range");
    }
    struct Node{
        int link = 0;
        int length = 0;
        int difference = 0;
        int series_link = 0;
        int series_previous = 0;
        int first_child = 0;
        int next_sibling = 0;
        unsigned char symbol = 0;
    };
    // 根だけは分岐数が多いため直接引き、他の頂点では実在する辺だけを持つ。
    std::array<std::array<int, 256>, 2> root_next{};
    std::vector<Node> nodes(2);
    nodes[0].length = -1;
    if(text.size() <= 2 || std::equal(text.begin() + 2, text.end(), text.begin())){
        nodes.reserve(text.size() + 2);
    }
    const auto transition = [&](int node, unsigned char symbol){
        if(node < 2) return root_next[node][symbol];
        for(int child = nodes[node].first_child; child != 0; child = nodes[child].next_sibling){
            if(nodes[child].symbol == symbol) return child;
        }
        return 0;
    };
    const auto suffix_candidate = [&](int node, int position, char symbol){
        while(true){
            const int left = position - 1 - nodes[node].length;
            if(left >= 0 && text[left] == symbol) return node;
            node = nodes[node].link;
        }
    };
    int last = 1;
    const int size = static_cast<int>(text.size());
    std::vector<int> minimum(static_cast<std::size_t>(size) + 1);
    std::vector<int> previous(static_cast<std::size_t>(size) + 1);
    for(int position = 0; position < size; ++position){
        const char character = text[position];
        const auto symbol = static_cast<unsigned char>(character);
        const int cursor = suffix_candidate(last, position, character);
        int next = transition(cursor, symbol);
        if(next == 0){
            next = static_cast<int>(nodes.size());
            Node& created = nodes.emplace_back();
            created.length = nodes[cursor].length + 2;
            created.link = created.length == 1 ? 1 : transition(
                suffix_candidate(nodes[cursor].link, position, character), symbol
            );
            const Node& suffix = nodes[created.link];
            created.difference = created.length - suffix.length;
            created.series_link = created.difference == suffix.difference
                ? suffix.series_link : created.link;
            if(cursor < 2){
                root_next[cursor][symbol] = next;
            }else{
                created.symbol = symbol;
                created.next_sibling = nodes[cursor].first_child;
                nodes[cursor].first_child = next;
            }
        }
        last = next;
        const int prefix_length = position + 1;
        int prefix_minimum = prefix_length + 1;
        for(int node = last; node >= 2; node = nodes[node].series_link){
            auto& current = nodes[node];
            const auto& suffix = nodes[current.link];
            int best = prefix_length - nodes[current.series_link].length - current.difference;
            if(current.difference == suffix.difference
                && minimum[suffix.series_previous] < minimum[best]){
                // 同じ系列の値を再利用する際も、区切り位置は元の接頭辞にある。
                best = suffix.series_previous;
            }
            current.series_previous = best;
            const int candidate = minimum[best] + 1;
            if(candidate >= prefix_minimum) continue;
            prefix_minimum = candidate;
            previous[prefix_length] = best;
        }
        minimum[prefix_length] = prefix_minimum;
    }
    PalindromicFactorizationResult result;
    result.factor_count = minimum[size];
    result.factors.reserve(result.factor_count);
    for(int right = size; right > 0;){
        const int left = previous[right];
        result.factors.push_back({left, right});
        right = left;
    }
    std::reverse(result.factors.begin(), result.factors.end());
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_PALINDROME_PALINDROMIC_FACTORIZATION_HPP_INCLUDED
