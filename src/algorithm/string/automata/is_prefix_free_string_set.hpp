#ifndef CPPLIB_SRC_ALGORITHM_STRING_AUTOMATA_IS_PREFIX_FREE_STRING_SET_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_AUTOMATA_IS_PREFIX_FREE_STRING_SET_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "../suffix/longest_shared_prefix_lengths.hpp"

inline bool is_prefix_free_string_set(const std::vector<std::string>& strings){
    if(shared_prefix_detail::use_buckets(strings.size())){
        std::vector<std::size_t> links(strings.size());
        return shared_prefix_detail::process<true>(strings, links);
    }
    std::vector<std::string_view> ordered;
    ordered.reserve(strings.size());
    for(const auto& string: strings) ordered.emplace_back(string);
    std::sort(ordered.begin(), ordered.end());

    for(std::size_t index = 1; index < ordered.size(); ++index){
        if(ordered[index].starts_with(ordered[index - 1])) return false;
    }
    return true;
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_AUTOMATA_IS_PREFIX_FREE_STRING_SET_HPP_INCLUDED
