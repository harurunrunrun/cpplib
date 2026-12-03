#ifndef CPPLIB_SRC_ALGORITHM_STRING_COMPRESSION_LZ77_FACTORIZATION_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_COMPRESSION_LZ77_FACTORIZATION_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

#include "../suffix/suffix_array.hpp"

struct LZ77Factor{
    int source = -1;
    int length = 0;
    unsigned char next_symbol = 0;
    bool has_next_symbol = false;
};

inline std::vector<LZ77Factor> lz77_factorization(const std::string& text){
    const int size = static_cast<int>(text.size());
    if(size == 0) return {};
    struct Match{
        int source = -1;
        int length = 0;
    };
    std::vector<Match> matches(static_cast<std::size_t>(size));
    // Eligible suffixes start before the current position. The adjacent
    // eligible ranks are the previous and next smaller entries in the SA.
    {
        const auto suffixes = suffix_array(text);
        const auto lcp = lcp_array(text, suffixes);
        // Each entry stores the LCP with the preceding stack entry.
        std::vector<Match> stack;
        stack.reserve(static_cast<std::size_t>(size));
        for(int rank = 0; rank < size; ++rank){
            const int position = suffixes[rank];
            int common = rank == 0 ? 0 : lcp[rank - 1];
            while(!stack.empty() && stack.back().source > position){
                const auto last = stack.back();
                auto& best = matches[last.source];
                if(common > best.length
                   || (common == best.length && (best.source == -1 || position < best.source))){
                    best = {position, common};
                }
                common = std::min(common, last.length);
                stack.pop_back();
            }
            if(!stack.empty()) matches[position] = {stack.back().source, common};
            stack.push_back({position, common});
        }
    }
    std::vector<LZ77Factor> result;
    for(int position = 0; position < size;){
        const auto [best_source, best_length] = matches[position];
        LZ77Factor factor;
        factor.source = best_source;
        factor.length = best_length;
        const int after_match = position + best_length;
        if(after_match < size){
            factor.has_next_symbol = true;
            factor.next_symbol = static_cast<unsigned char>(
                text[static_cast<std::size_t>(after_match)]
            );
        }
        result.push_back(factor);
        position += best_length + (factor.has_next_symbol ? 1 : 0);
    }
    return result;
}

inline std::string decode_lz77(const std::vector<LZ77Factor>& factors){
    std::string result;
    for(const LZ77Factor& factor: factors){
        if(factor.length != 0){
            const std::size_t source = static_cast<std::size_t>(factor.source);
            for(int offset = 0; offset < factor.length; ++offset){
                result.push_back(result[source + static_cast<std::size_t>(
                    offset
                )]);
            }
        }
        if(factor.has_next_symbol){
            result.push_back(static_cast<char>(factor.next_symbol));
        }
    }
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_COMPRESSION_LZ77_FACTORIZATION_HPP_INCLUDED
