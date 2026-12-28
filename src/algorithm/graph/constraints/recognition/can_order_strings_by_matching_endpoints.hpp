#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_CONSTRAINTS_RECOGNITION_CAN_ORDER_STRINGS_BY_MATCHING_ENDPOINTS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_CONSTRAINTS_RECOGNITION_CAN_ORDER_STRINGS_BY_MATCHING_ENDPOINTS_HPP_INCLUDED

#include <array>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

inline bool can_order_strings_by_matching_endpoints(
    const std::vector<std::string>& strings
){
    if(strings.empty()) return false;
    constexpr int alphabet_size = 256;
    std::array<std::ptrdiff_t, alphabet_size> balance{};
    std::array<bool, alphabet_size> used{};
    std::array<int, alphabet_size> parent, size;
    std::iota(parent.begin(), parent.end(), 0);
    size.fill(1);
    const auto root = [&](int v){
        while(v != parent[v]){
            parent[v] = parent[parent[v]];
            v = parent[v];
        }
        return v;
    };
    for(const auto& string: strings){
        if(string.empty())[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: empty string "
                "(can_order_strings_by_matching_endpoints)."
            );
        }
        const auto first =
            static_cast<unsigned char>(string.front());
        const auto last =
            static_cast<unsigned char>(string.back());
        ++balance[first];
        --balance[last];
        used[first] = used[last] = true;
        if(parent[first] == parent[last]) continue;
        int a = root(first);
        int b = root(last);
        if(a == b) continue;
        if(size[a] < size[b]) std::swap(a, b);
        size[a] += size[b];
        parent[b] = a;
    }

    int components = 0;
    int starts = 0;
    int ends = 0;
    for(int symbol = 0; symbol < alphabet_size; ++symbol){
        if(used[symbol] && parent[symbol] == symbol && ++components > 1) return false;
        const auto difference = balance[symbol];
        if(difference == 1) ++starts;
        else if(difference == -1) ++ends;
        else if(difference != 0) return false;
    }
    return (starts == 0 && ends == 0) || (starts == 1 && ends == 1);
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_CONSTRAINTS_RECOGNITION_CAN_ORDER_STRINGS_BY_MATCHING_ENDPOINTS_HPP_INCLUDED
