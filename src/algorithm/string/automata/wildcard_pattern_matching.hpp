#ifndef CPPLIB_SRC_ALGORITHM_STRING_AUTOMATA_WILDCARD_PATTERN_MATCHING_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_AUTOMATA_WILDCARD_PATTERN_MATCHING_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "../../fft/transform/montgomery_ntt.hpp"
#include "kmp_stream_matcher.hpp"

namespace wildcard_pattern_matching_detail{

constexpr int first_mod = 998244353;
constexpr int second_mod = 469762049;
constexpr std::size_t maximum_transform_size = std::size_t{1} << 23;
using Codes = std::array<std::uint16_t, 256>;

inline void verify_candidates(
    std::string_view text, std::string_view pattern, char wildcard, std::vector<bool>& matches
){
    for(std::size_t i = 0; i < matches.size(); ++i){
        if(!matches[i]) continue;
        for(std::size_t j = 0; j < pattern.size(); ++j){
            const char a = text[i + j], b = pattern[j];
            if(a != b && a != wildcard && b != wildcard){
                matches[i] = false;
                break;
            }
        }
    }
}

inline bool check_sparse_pattern(std::string_view text, std::string_view pattern,
    char wildcard, std::vector<bool>& matches){
    struct Literal{ std::size_t index; char value; };
    std::array<Literal, 32> literals;
    std::size_t count = 0;
    for(std::size_t index = pattern.find_first_not_of(wildcard); index != pattern.npos;
        index = pattern.find_first_not_of(wildcard, index + 1)){
        if(count == literals.size()) return false;
        literals[count++] = {index, pattern[index]};
    }
    for(std::size_t shift = 0; shift < matches.size(); ++shift){
        for(std::size_t j = 0; j < count; ++j){
            const auto [index, literal] = literals[j];
            const char value = text[shift + index];
            if(value != wildcard && value != literal){
                matches[shift] = false;
                break;
            }
        }
    }
    return true;
}

inline std::vector<bool> exact_matches(std::string_view text, std::string_view pattern){
    std::vector<bool> result(text.size() - pattern.size() + 1);
    KmpStreamMatcher matcher(pattern);
    for(char value: text){
        const auto position = matcher.feed(value);
        if(position >= 0) result[static_cast<std::size_t>(position)] = true;
    }
    return result;
}

template<int Power>
std::uint32_t byte_power(std::uint32_t code){
    if constexpr(Power == 1) return code;
    else if constexpr(Power == 2) return code * code;
    else return code * code * code;
}

template<int MOD, bool Binary = false>
std::size_t filter_matches(
    std::string_view text,
    std::string_view pattern,
    const Codes& codes,
    std::size_t transform_size,
    std::vector<bool>& matches
){
    using Residue = montgomery_ntt_internal::Residue<MOD>;
    std::vector<Residue> source(transform_size), target(transform_size), score(transform_size);
    const auto encode = [&]<int Power>(char value){
        const auto code = codes[static_cast<unsigned char>(value)];
        if constexpr(Binary){
            if constexpr(Power == 1) return Residue(static_cast<std::uint32_t>(code != 0));
            else return Residue(code == 2 ? MOD - 1 : code);
        }else return Residue(byte_power<Power>(code));
    };
    const auto add_term = [&]<int TextPower, int PatternPower>(){
        for(std::size_t i = 0; i < text.size(); ++i){
            source[i] = encode.template operator()<TextPower>(text[i]);
        }
        std::fill(source.begin() + text.size(), source.end(), Residue{});
        for(std::size_t i = 0; i < pattern.size(); ++i){
            target[pattern.size() - 1 - i] = encode.template operator()<PatternPower>(pattern[i]);
        }
        std::fill(target.begin() + pattern.size(), target.end(), Residue{});
        montgomery_ntt_internal::forward_bit_reversed<MOD>(source);
        montgomery_ntt_internal::forward_bit_reversed<MOD>(target);
        for(std::size_t i = 0; i < transform_size; ++i){
            const Residue product = source[i] * target[i];
            if constexpr(TextPower == 1) score[i] = product;
            else if constexpr(Binary) score[i] -= product;
            else if constexpr(TextPower == 2) score[i] -= product + product;
            else score[i] += product;
        }
    };
    if constexpr(Binary){
        // The product of presence flags minus the product of signs is twice the mismatch.
        add_term.template operator()<1, 1>();
        add_term.template operator()<2, 2>();
    }else{
        add_term.template operator()<1, 3>();
        add_term.template operator()<2, 2>();
        add_term.template operator()<3, 1>();
    }
    montgomery_ntt_internal::inverse_bit_reversed<MOD>(score);

    std::size_t candidates = 0;
    const std::size_t offset = pattern.size() - 1;
    for(std::size_t i = 0; i < matches.size(); ++i){
        if(matches[i]){
            if(score[offset + i].value() != 0) matches[i] = false;
            else ++candidates;
        }
    }
    return candidates;
}

}  // namespace wildcard_pattern_matching_detail

inline std::vector<bool> wildcard_pattern_matching(
    std::string_view text,
    std::string_view pattern,
    char wildcard = '*'
){
    using namespace wildcard_pattern_matching_detail;
    if(pattern.size() > text.size()) return {};
    if(pattern.empty()) return std::vector<bool>(text.size() + 1, true);

    const std::size_t count = text.size() - pattern.size() + 1;
    const auto is_wildcard = [wildcard](char value){ return value == wildcard; };
    if(std::all_of(pattern.begin(), pattern.end(), is_wildcard) ||
       std::all_of(text.begin(), text.end(), is_wildcard)) return std::vector<bool>(count, true);

    if(text.size() > maximum_transform_size){
        throw std::length_error(
            "library assertion fault: transform size is too large (wildcard_pattern_matching)."
        );
    }
    if(std::min(pattern.size(), count) <= 32){
        std::vector<bool> matches(count, true);
        verify_candidates(text, pattern, wildcard, matches);
        return matches;
    }
    if(text.find(wildcard) == std::string_view::npos && pattern.find(wildcard) == std::string_view::npos){
        return exact_matches(text, pattern);
    }

    std::vector<bool> matches(count, true);
    Codes codes{};
    for(unsigned char value: text) codes[value] = 1;
    for(unsigned char value: pattern) codes[value] = 1;
    codes[static_cast<unsigned char>(wildcard)] = 0;
    std::uint64_t alphabet_size = 0;
    for(auto& code: codes){
        if(code != 0) code = static_cast<std::uint16_t>(++alphabet_size);
    }
    if(alphabet_size <= 1) return matches;
    if(check_sparse_pattern(text, pattern, wildcard, matches)) return matches;
    // Wrapped coefficients have indices below pattern.size() - 1.
    const std::size_t transform_size = std::bit_ceil(text.size());
    if(alphabet_size == 2){
        static_assert(2 * maximum_transform_size < first_mod);
        filter_matches<first_mod, true>(text, pattern, codes, transform_size, matches);
        return matches;
    }
    const std::uint64_t difference = alphabet_size - 1;
    const std::uint64_t score_bound =
        alphabet_size * alphabet_size * difference * difference * pattern.size();
    constexpr std::uint64_t modulus_product = std::uint64_t{first_mod} * second_mod;
    if(score_bound >= modulus_product){
        throw std::length_error(
            "library assertion fault: exactness bound is exceeded (wildcard_pattern_matching)."
        );
    }

    const auto candidates = filter_matches<first_mod>(text, pattern, codes, transform_size, matches);
    if(candidates == 0 || score_bound < first_mod) return matches;

    if(candidates <= 8 * transform_size / pattern.size()){
        verify_candidates(text, pattern, wildcard, matches);
    }else{
        filter_matches<second_mod>(text, pattern, codes, transform_size, matches);
    }
    return matches;
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_AUTOMATA_WILDCARD_PATTERN_MATCHING_HPP_INCLUDED
