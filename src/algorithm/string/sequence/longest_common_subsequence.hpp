#ifndef CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_LONGEST_COMMON_SUBSEQUENCE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_LONGEST_COMMON_SUBSEQUENCE_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace longest_common_subsequence_detail{

inline std::vector<std::uint64_t> match_masks(std::string_view pattern, std::size_t word_count){
    constexpr std::size_t alphabet_size = 256;
    std::vector<std::uint64_t> matches;
    if(word_count > matches.max_size() / alphabet_size){
        throw std::length_error(
            "longest_common_subsequence_length_bytes input is too long"
        );
    }
    matches.resize(alphabet_size * word_count);
    for(std::size_t index = 0; index < pattern.size(); index++){
        const auto symbol = static_cast<unsigned char>(pattern[index]);
        matches[static_cast<std::size_t>(symbol) * word_count + index / 64]
            |= std::uint64_t{1} << (index % 64);
    }
    return matches;
}

inline void advance_row(std::uint64_t* next, const std::uint64_t* previous,
                        const std::uint64_t* matches, std::size_t word_count){
    std::uint64_t shift_carry = 1;
    bool subtract_borrow = false;
    for(std::size_t word = 0; word < word_count; ++word){
        const std::uint64_t old_state = previous[word];
        const std::uint64_t x = old_state | matches[word];
        const std::uint64_t shifted = (old_state << 1) | shift_carry;
        shift_carry = old_state >> 63;

        const std::uint64_t subtrahend = shifted + static_cast<std::uint64_t>(subtract_borrow);
        const bool addition_overflow = subtrahend < shifted;
        const std::uint64_t difference = x - subtrahend;
        subtract_borrow = addition_overflow || x < subtrahend;
        next[word] = x & ~difference;
    }
}

inline std::size_t prefix_length(const std::uint64_t* row, std::size_t end){
    std::size_t length = 0;
    const std::size_t words = end / 64;
    for(std::size_t word = 0; word < words; ++word) length += std::popcount(row[word]);
    if(end % 64 != 0){
        length += std::popcount(row[words] & ((std::uint64_t{1} << (end % 64)) - 1));
    }
    return length;
}

inline std::string reconstruct_bytes(std::string_view a, std::string_view b){
    const std::size_t word_count = (b.size() - 1) / 64 + 1;
    std::vector<std::uint64_t> rows;
    if(a.size() >= rows.max_size() / word_count){
        throw std::length_error("longest_common_subsequence input is too long");
    }
    // Each bit records whether the LCS length increases at that column.
    rows.resize((a.size() + 1) * word_count);
    const auto matches = match_masks(b, word_count);
    for(std::size_t i = 0; i < a.size(); ++i){
        const auto symbol = static_cast<unsigned char>(a[i]);
        advance_row(rows.data() + (i + 1) * word_count, rows.data() + i * word_count,
                    matches.data() + symbol * word_count, word_count);
    }

    std::size_t i = a.size(), j = b.size();
    std::size_t length = prefix_length(rows.data() + i * word_count, j);
    std::string result;
    result.reserve(length);
    while(i != 0 && j != 0){
        const auto* above_row = rows.data() + (i - 1) * word_count;
        std::size_t above = prefix_length(above_row, j);
        while(j != 0){
            if(a[i - 1] == b[j - 1]){
                result.push_back(a[i - 1]);
                --length;
                --i;
                --j;
                break;
            }
            // The same score above is sufficient to choose up, including ties.
            if(above == length){
                --i;
                break;
            }
            --j;
            above -= (above_row[j / 64] >> (j % 64)) & 1U;
        }
    }
    std::reverse(result.begin(), result.end());
    return result;
}

}  // namespace longest_common_subsequence_detail

inline std::size_t longest_common_subsequence_length_bytes(
    std::string_view a,
    std::string_view b
){
    if(a.size() < b.size()) std::swap(a, b);
    if(b.empty()) return 0;
    if(b.size() <= 64){
        std::array<std::uint64_t, 256> matches{};
        for(std::size_t i = 0; i < b.size(); ++i){
            matches[static_cast<unsigned char>(b[i])] |= std::uint64_t{1} << i;
        }
        std::uint64_t state = 0;
        for(char value: a){
            const std::uint64_t x = state | matches[static_cast<unsigned char>(value)];
            state = x & ~(x - ((state << 1) | 1));
        }
        return std::popcount(state);
    }

    const std::size_t word_count = (b.size() - 1) / 64 + 1;
    const auto matches = longest_common_subsequence_detail::match_masks(b, word_count);
    std::vector<std::uint64_t> state(word_count);
    for(char value: a){
        const auto symbol = static_cast<unsigned char>(value);
        longest_common_subsequence_detail::advance_row(
            state.data(), state.data(), matches.data() + symbol * word_count, word_count
        );
    }
    return longest_common_subsequence_detail::prefix_length(state.data(), b.size());
}

template<class Sequence>
int longest_common_subsequence_length(const Sequence& a, const Sequence& b){
    const int n = static_cast<int>(a.size());
    const int m = static_cast<int>(b.size());
    if constexpr(std::is_same_v<Sequence, std::string> || std::is_same_v<Sequence, std::string_view>){
        if(std::min(n, m) >= 4 && static_cast<long long>(n) * m >= 256){
            return static_cast<int>(longest_common_subsequence_length_bytes(a, b));
        }
    }
    std::vector<int> dp(m + 1), next(m + 1);
    for(int i = 0; i < n; i++){
        next[0] = 0;
        for(int j = 0; j < m; j++){
            if(a[i] == b[j]){
                next[j + 1] = dp[j] + 1;
            }else{
                next[j + 1] = std::max(next[j], dp[j + 1]);
            }
        }
        dp.swap(next);
    }
    return dp[m];
}

template<class Sequence>
Sequence longest_common_subsequence(const Sequence& a, const Sequence& b){
    const int n = static_cast<int>(a.size());
    const int m = static_cast<int>(b.size());
    if constexpr(std::is_same_v<Sequence, std::string>){
        if(std::min(n, m) >= 8 && static_cast<long long>(n) * m >= 4096){
            return longest_common_subsequence_detail::reconstruct_bytes(a, b);
        }
    }
    std::vector<std::vector<int>> dp(n + 1, std::vector<int>(m + 1));
    for(int i = 0; i < n; i++){
        for(int j = 0; j < m; j++){
            if(a[i] == b[j]){
                dp[i + 1][j + 1] = dp[i][j] + 1;
            }else{
                dp[i + 1][j + 1] = std::max(dp[i][j + 1], dp[i + 1][j]);
            }
        }
    }
    Sequence result;
    int i = n, j = m;
    while(i > 0 && j > 0){
        if(a[i - 1] == b[j - 1]){
            result.push_back(a[i - 1]);
            i--;
            j--;
        }else if(dp[i - 1][j] >= dp[i][j - 1]){
            i--;
        }else{
            j--;
        }
    }
    std::reverse(result.begin(), result.end());
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_LONGEST_COMMON_SUBSEQUENCE_HPP_INCLUDED
