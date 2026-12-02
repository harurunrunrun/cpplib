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

inline bool is_subsequence(std::string_view sequence, std::string_view text){
    for(char symbol: sequence){
        const std::size_t at = text.find(symbol);
        if(at == std::string_view::npos) return false;
        text.remove_prefix(at + 1);
    }
    return true;
}

inline bool has_common_byte(std::string_view a, std::string_view b){
    std::array<bool, 256> present{};
    for(char symbol: b) present[static_cast<unsigned char>(symbol)] = true;
    return std::any_of(a.begin(), a.end(), [&](char symbol){
        return present[static_cast<unsigned char>(symbol)];
    });
}

inline std::string reconstruct_bytes(std::string_view a, std::string_view b){
    // Traceback takes the diagonal whenever the last symbols are equal.
    std::size_t suffix_length = 0;
    while(suffix_length < std::min(a.size(), b.size())
        && a[a.size() - 1 - suffix_length] == b[b.size() - 1 - suffix_length]){
        ++suffix_length;
    }
    const auto suffix = a.substr(a.size() - suffix_length);
    a.remove_suffix(suffix_length);
    b.remove_suffix(suffix_length);
    if(a.empty() || b.empty()) return std::string(suffix);

    const auto shorter = a.size() < b.size() ? a : b;
    const auto longer = a.size() < b.size() ? b : a;
    if(is_subsequence(shorter, longer)){
        std::string result(shorter);
        result.append(suffix);
        return result;
    }

    if(!has_common_byte(a, b)) return std::string(suffix);

    const std::size_t word_count = (b.size() - 1) / 64 + 1;
    constexpr std::size_t full_table_words = 32 * 1024 * 1024 / sizeof(std::uint64_t);
    const std::size_t block_size = a.size() < full_table_words / word_count
        ? a.size() : std::size_t{1} << (std::bit_width(a.size()) / 2);
    const std::size_t saved_rows = (a.size() - 1) / block_size;
    std::vector<std::uint64_t> rows;
    if(block_size >= rows.max_size() / word_count || saved_rows > rows.max_size() / word_count){
        throw std::length_error("longest_common_subsequence input is too long");
    }
    // Each bit records whether the LCS length increases at that column.
    rows.resize((block_size + 1) * word_count);
    const auto matches = match_masks(b, word_count);
    const auto advance = [&](std::uint64_t* next, const std::uint64_t* previous, std::size_t row){
        const auto symbol = static_cast<unsigned char>(a[row]);
        advance_row(next, previous, matches.data() + symbol * word_count, word_count);
    };
    const auto fill_block = [&](std::size_t begin, std::size_t end){
        auto* current = rows.data();
        for(std::size_t row = begin; row < end; ++row){
            advance(current + word_count, current, row);
            current += word_count;
        }
        return current;
    };
    std::size_t i = a.size(), j = b.size();
    std::size_t length;
    std::string result;
    const auto trace_block = [&](std::size_t begin){
        while(i > begin && j != 0 && length != 0){
            if(a[i - 1] == b[j - 1]){
                result.push_back(a[i - 1]);
                --length;
                --i;
                --j;
                continue;
            }
            const auto* above_row = rows.data() + (i - begin - 1) * word_count;
            std::size_t above = prefix_length(above_row, j);
            while(above != length && j > 1){
                --j;
                if(a[i - 1] == b[j - 1]){
                    result.push_back(a[i - 1]);
                    --length;
                    --j;
                    break;
                }
                above -= (above_row[j / 64] >> (j % 64)) & 1U;
            }
            --i;
        }
    };
    if(saved_rows == 0){
        length = prefix_length(fill_block(0, i), j);
        result.reserve(length + suffix_length);
        trace_block(0);
    }else{
        // Save only block boundaries. Recompute one block at a time for traceback.
        std::vector<std::uint64_t> checkpoints(saved_rows * word_count);
        for(std::size_t row = 0; row < i;){
            advance(rows.data(), rows.data(), row);
            ++row;
            if(row < i && row % block_size == 0){
                std::copy_n(rows.data(), word_count, checkpoints.data() + (row / block_size - 1) * word_count);
            }
        }
        length = prefix_length(rows.data(), j);
        result.reserve(length + suffix_length);
        while(i != 0 && j != 0 && length != 0){
            const std::size_t block = (i - 1) / block_size;
            const std::size_t begin = block * block_size;
            if(block == 0){
                std::fill_n(rows.data(), word_count, std::uint64_t{0});
            }else{
                std::copy_n(checkpoints.data() + (block - 1) * word_count, word_count, rows.data());
            }
            fill_block(begin, i - 1);
            trace_block(begin);
        }
    }
    std::reverse(result.begin(), result.end());
    result.append(suffix);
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

    if(longest_common_subsequence_detail::is_subsequence(b, a)) return b.size();
    if(!longest_common_subsequence_detail::has_common_byte(a, b)) return 0;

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
