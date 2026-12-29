#ifndef CPPLIB_SRC_ALGORITHM_STRING_SUFFIX_LONGEST_SHARED_PREFIX_LENGTHS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_SUFFIX_LONGEST_SHARED_PREFIX_LENGTHS_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <climits>
#include <cstddef>
#include <numeric>
#include <string>
#include <vector>

namespace shared_prefix_detail{

inline constexpr std::size_t small_limit = 128;

inline bool use_buckets(std::size_t count){
    return CHAR_BIT == 8 && count > small_limit;
}

inline std::size_t common_length(const std::string& a, const std::string& b, std::size_t depth){
    const auto limit = std::min(a.size(), b.size());
    while(limit - depth >= 16 &&
          std::char_traits<char>::compare(a.data() + depth, b.data() + depth, 16) == 0){
        depth += 16;
    }
    while(depth < limit && a[depth] == b[depth]) ++depth;
    return depth;
}

// For unresolved strings the output slot links to the next member of the
// same group. For a singleton its final answer replaces the link.
template<bool CheckOnly>
bool process(const std::vector<std::string>& strings, std::vector<std::size_t>& links){
    const std::size_t n = strings.size();
    std::iota(links.begin(), links.end(), std::size_t{1});
    struct Group{ std::size_t first, depth; };
    std::vector<Group> pending{{0, 0}};
    constexpr std::size_t alphabet = 256;
    std::array<std::size_t, alphabet> head;
    head.fill(n);
    std::array<unsigned char, alphabet> used;
    while(!pending.empty()){
        auto [first, depth] = pending.back();
        pending.pop_back();
        const auto& base = strings[first];
        // Skip common blocks without building a new group for each byte.
        while(base.size() - depth >= 16){
            std::size_t i = links[first];
            while(i != n && strings[i].size() - depth >= 16 &&
                  std::char_traits<char>::compare(base.data() + depth, strings[i].data() + depth, 16) == 0){
                i = links[i];
            }
            if(i != n) break;
            depth += 16;
        }
        std::size_t count = 0;
        for(std::size_t i = first; i != n; ){
            const auto next = links[i];
            if(strings[i].size() == depth){
                if constexpr(CheckOnly) return false;
                links[i] = depth;
            }else{
                const auto key = static_cast<unsigned char>(strings[i][depth]);
                if(head[key] == n) used[count++] = key;
                links[i] = head[key];
                head[key] = i;
            }
            i = next;
        }
        for(std::size_t j = 0; j < count; ++j){
            const auto key = used[j];
            const auto i = head[key];
            head[key] = n;
            if(links[i] == n){
                if constexpr(!CheckOnly) links[i] = depth;
            }else if(links[links[i]] == n){
                const auto other = links[i];
                const auto length = common_length(strings[i], strings[other], depth + 1);
                if constexpr(CheckOnly){
                    if(length == std::min(strings[i].size(), strings[other].size())) return false;
                }else{
                    links[i] = links[other] = length;
                }
            }else{
                pending.push_back({i, depth + 1});
            }
        }
    }
    return true;
}

}  // namespace shared_prefix_detail

inline std::vector<std::size_t> longest_shared_prefix_lengths(
    const std::vector<std::string>& strings
){
    const std::size_t size = strings.size();
    if(shared_prefix_detail::use_buckets(size)){
        std::vector<std::size_t> result(size);
        shared_prefix_detail::process<false>(strings, result);
        return result;
    }
    std::array<std::size_t, shared_prefix_detail::small_limit> local;
    // Only platforms with wider bytes need a larger comparison sort.
    std::vector<std::size_t> storage;
    if(size > local.size()) storage.resize(size);
    auto* order = size <= local.size() ? local.data() : storage.data();
    std::iota(order, order + size, std::size_t{});
    std::sort(order, order + size, [&](std::size_t left, std::size_t right){
        // Index zero also gives the terminator for an empty string.
        const auto a = static_cast<unsigned char>(strings[left][0]);
        const auto b = static_cast<unsigned char>(strings[right][0]);
        if(a != b) return a < b;
        return strings[left] < strings[right];
    });

    std::vector<std::size_t> result(size);
    for(std::size_t index = 1; index < size; ++index){
        const auto a = order[index - 1], b = order[index];
        const auto length = shared_prefix_detail::common_length(strings[a], strings[b], 0);
        result[a] = std::max(result[a], length);
        result[b] = length;
    }
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_SUFFIX_LONGEST_SHARED_PREFIX_LENGTHS_HPP_INCLUDED
