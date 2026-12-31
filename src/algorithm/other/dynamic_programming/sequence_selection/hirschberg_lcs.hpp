#ifndef CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_SEQUENCE_SELECTION_HIRSCHBERG_LCS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_SEQUENCE_SELECTION_HIRSCHBERG_LCS_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <span>
#include <type_traits>
#include <vector>

#if CHAR_BIT == 8 && defined(UINT64_MAX)
#include "../../../string/sequence/longest_common_subsequence.hpp"
#endif

namespace hirschberg_lcs_internal{

#if CHAR_BIT == 8 && defined(UINT64_MAX)

template<class Value>
bool use_byte_lengths(std::span<const Value> first, std::span<const Value> second){
    if(first.size() < 32 || second.size() < 16) return false;
    if constexpr(sizeof(Value) == 1) return true;
    const auto fits = [](Value value){
        return value == static_cast<unsigned char>(value);
    };
    return std::all_of(first.begin(), first.end(), fits)
        && std::all_of(second.begin(), second.end(), fits);
}

// The j-th bit of the last row is the increase in LCS length at position j.
// Reversing both spans gives the same information for suffixes.
template<bool Reverse, class Value>
std::vector<int> byte_lengths(
    std::span<const Value> first,
    std::span<const Value> second
){
    const std::size_t n = second.size();
    if(n == 0) return {0};
    const std::size_t words = n / 64 + (n % 64 != 0);
    const auto symbol_at = [](std::span<const Value> values, std::size_t i){
        return static_cast<unsigned char>(values[Reverse ? values.size() - 1 - i : i]);
    };
    std::vector<std::uint64_t> state(words);
    // Bound mask storage even for a large alphabet. Keep the DP row across
    // batches, rebuilding the masks only when a new symbol would exceed the cap.
    constexpr std::size_t max_symbols = 48;
    for(std::size_t begin = 0; begin < first.size(); ){
        std::array<unsigned char, 256> id{};
        std::size_t symbols = 0;
        std::size_t end = begin;
        while(end < first.size()){
            auto& index = id[symbol_at(first, end)];
            if(index == 0){
                if(symbols == max_symbols) break;
                index = static_cast<unsigned char>(++symbols);
            }
            ++end;
        }
        std::vector<std::uint64_t> masks(symbols * words);
        for(std::size_t j = 0; j < n; ++j){
            const auto index = id[symbol_at(second, j)];
            if(index != 0){
                masks[(index - 1) * words + j / 64] |= std::uint64_t{1} << (j % 64);
            }
        }
        for(std::size_t i = begin; i < end; ++i){
            const auto index = id[symbol_at(first, i)];
            longest_common_subsequence_detail::advance_row(
                state.data(), state.data(), masks.data() + (index - 1) * words, words
            );
        }
        begin = end;
    }
    std::vector<int> lengths(n + 1);
    int length = 0;
    for(std::size_t j = 0; j < n; ++j){
        length += static_cast<int>((state[j / 64] >> (j % 64)) & 1U);
        lengths[Reverse ? n - 1 - j : j + 1] = length;
    }
    return lengths;
}
#endif

template<class Value>
std::vector<int> prefix_lengths(
    std::span<const Value> first,
    std::span<const Value> second
){
#if CHAR_BIT == 8 && defined(UINT64_MAX)
    if constexpr(std::is_integral_v<Value>){
        if(use_byte_lengths(first, second)) return byte_lengths<false>(first, second);
    }
#endif
    // current[0] is never written, so it stays 0 across swaps.
    std::vector<int> previous(second.size() + 1, 0);
    std::vector<int> current(second.size() + 1, 0);
    for(const Value& value: first){
        for(std::size_t index = 0; index < second.size(); ++index){
            if(value == second[index]){
                current[index + 1] = previous[index] + 1;
            }else{
                current[index + 1] =
                    std::max(current[index], previous[index + 1]);
            }
        }
        std::swap(previous, current);
    }
    return previous;
}

template<class Value>
std::vector<int> suffix_lengths(
    std::span<const Value> first,
    std::span<const Value> second
){
#if CHAR_BIT == 8 && defined(UINT64_MAX)
    if constexpr(std::is_integral_v<Value>){
        if(use_byte_lengths(first, second)) return byte_lengths<true>(first, second);
    }
#endif
    // current[second.size()] is never written, so it stays 0 across swaps.
    std::vector<int> previous(second.size() + 1, 0);
    std::vector<int> current(second.size() + 1, 0);
    for(auto first_iterator = first.rbegin();
        first_iterator != first.rend();
        ++first_iterator){
        for(std::size_t index = second.size(); index-- > 0;){
            if(*first_iterator == second[index]){
                current[index] = previous[index + 1] + 1;
            }else{
                current[index] =
                    std::max(current[index + 1], previous[index]);
            }
        }
        std::swap(previous, current);
    }
    return previous;
}

template<class Value>
void solve(
    std::span<const Value> first,
    std::span<const Value> second,
    std::vector<Value>& result
){
    if(first.empty() || second.empty()) return;
    if(first.size() == 1){
        if(std::find(second.begin(), second.end(), first.front())
            != second.end()){
            result.push_back(first.front());
        }
        return;
    }
    if(second.size() == 1){
        // The earliest split favors the right half when both contain a match.
        for(std::size_t i = first.size(); i-- > 0; ){
            if(second.front() == first[i]){
                result.push_back(first[i]);
                break;
            }
        }
        return;
    }
    const std::size_t middle = first.size() / 2;
    std::size_t split = 0;
    {
        // Released before recursing so that only O(M) work memory is live.
        const auto left = prefix_lengths(first.first(middle), second);
        const auto right = suffix_lengths(first.subspan(middle), second);
        for(std::size_t index = 1; index <= second.size(); ++index){
            if(left[index] + right[index] > left[split] + right[split]){
                split = index;
            }
        }
        // No reconstruction is needed if the answer is empty or all of first.
        const int length = left[split] + right[split];
        if(length == 0) return;
        if(static_cast<std::size_t>(length) == first.size()){
            for(const Value& value: first) result.push_back(value);
            return;
        }
    }
    solve(first.first(middle), second.first(split), result);
    solve(first.subspan(middle), second.subspan(split), result);
}

} // namespace hirschberg_lcs_internal

template<class Value>
std::vector<Value> hirschberg_lcs(
    const std::vector<Value>& first,
    const std::vector<Value>& second
){
    std::vector<Value> result;
    result.reserve(std::min(first.size(), second.size()));
    hirschberg_lcs_internal::solve<Value>(first, second, result);
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_SEQUENCE_SELECTION_HIRSCHBERG_LCS_HPP_INCLUDED
