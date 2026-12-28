#ifndef CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_MYERS_EDIT_DISTANCE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_MYERS_EDIT_DISTANCE_HPP_INCLUDED

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

namespace myers_edit_distance_detail{

inline std::size_t single_word(std::string_view pattern, std::string_view text){
    std::array<std::uint64_t, 256> equality{};
    for(std::size_t i = 0; i < pattern.size(); ++i){
        equality[static_cast<unsigned char>(pattern[i])] |= std::uint64_t{1} << i;
    }

    const std::uint64_t score_bit = std::uint64_t{1} << (pattern.size() - 1);
    std::uint64_t positive = ~std::uint64_t{0};
    std::uint64_t negative = 0;
    std::size_t score = pattern.size();
    for(char character: text){
        const std::uint64_t equal = equality[static_cast<unsigned char>(character)];
        const std::uint64_t horizontal = (((equal & positive) + positive) ^ positive) | equal;
        const std::uint64_t vertical = equal | negative;
        const std::uint64_t positive_horizontal = negative | ~(horizontal | positive);
        const std::uint64_t negative_horizontal = positive & horizontal;
        score += (positive_horizontal & score_bit) != 0;
        score -= (negative_horizontal & score_bit) != 0;

        const std::uint64_t shifted_positive = (positive_horizontal << 1) | 1;
        const std::uint64_t shifted_negative = negative_horizontal << 1;
        positive = shifted_negative | ~(vertical | shifted_positive);
        negative = shifted_positive & vertical;
    }
    return score;
}

}  // namespace myers_edit_distance_detail

inline std::size_t myers_bit_parallel_edit_distance(
    std::string_view first,
    std::string_view second
){
    if(first.size() > second.size()) std::swap(first, second);
    constexpr std::size_t word_bits = 64;
    if(first.empty()) return second.size();
    if(first.size() <= word_bits){
        return myers_edit_distance_detail::single_word(first, second);
    }

    // Unit-cost edit distance is unchanged by removing matching ends.
    while(!first.empty() && first.front() == second.front()){
        first.remove_prefix(1);
        second.remove_prefix(1);
    }
    while(!first.empty() && first.back() == second.back()){
        first.remove_suffix(1);
        second.remove_suffix(1);
    }
    const std::string_view pattern = first;
    const std::string_view text = second;
    if(pattern.empty()) return text.size();

    if(pattern.size() <= word_bits){
        return myers_edit_distance_detail::single_word(pattern, text);
    }
    const std::size_t block_count =
        (pattern.size() - 1) / word_bits + 1;
    // Row zero is shared by all bytes absent from the pattern.
    std::array<std::size_t, 256> row{};
    std::size_t rows = 1;
    for(unsigned char symbol: pattern){
        if(row[symbol] == 0) row[symbol] = rows++;
    }
    std::vector<std::uint64_t> equality;
    if(block_count > equality.max_size() / rows)[[unlikely]]{
        throw std::length_error("myers_bit_parallel_edit_distance input is too long");
    }
    equality.resize(rows * block_count);
    for(std::size_t position = 0; position < pattern.size(); ++position){
        const auto symbol = static_cast<unsigned char>(pattern[position]);
        equality[row[symbol] * block_count + position / word_bits] |=
            std::uint64_t{1} << (position % word_bits);
    }

    std::vector<std::uint64_t> positive_vertical(
        block_count,
        ~std::uint64_t(0)
    );
    std::vector<std::uint64_t> negative_vertical(block_count);

    // Carries and shifts only travel toward higher bits. Padding the last
    // word cannot affect the real pattern, so mask it only at the end.
    for(unsigned char character: text){
        const auto* matches = equality.data() + row[character] * block_count;
        std::uint64_t addition_carry = 0;
        std::uint64_t positive_shift_carry = 1;
        std::uint64_t negative_shift_carry = 0;
        for(std::size_t block = 0; block < block_count; ++block){
            const std::uint64_t equal = matches[block];
            const std::uint64_t positive = positive_vertical[block];
            const std::uint64_t negative = negative_vertical[block];
            const std::uint64_t partial = (equal & positive) + positive;
            const std::uint64_t sum = partial + addition_carry;
            addition_carry = (partial < positive) | (sum < partial);

            const std::uint64_t horizontal = (sum ^ positive) | equal;
            const std::uint64_t vertical = equal | negative;
            const std::uint64_t positive_horizontal = negative | ~(horizontal | positive);
            const std::uint64_t negative_horizontal = positive & horizontal;
            const std::uint64_t shifted_positive =
                (positive_horizontal << 1) | positive_shift_carry;
            const std::uint64_t shifted_negative =
                (negative_horizontal << 1) | negative_shift_carry;
            positive_shift_carry = positive_horizontal >> (word_bits - 1);
            negative_shift_carry = negative_horizontal >> (word_bits - 1);
            positive_vertical[block] = shifted_negative | ~(vertical | shifted_positive);
            negative_vertical[block] = shifted_positive & vertical;
        }
    }

    // The final column starts at text.size(). Each vertical difference
    // contributes +1, -1 or 0 to the distance at the bottom.
    const std::size_t last_bits = (pattern.size() - 1) % word_bits + 1;
    const auto mask = ~std::uint64_t{0} >> (word_bits - last_bits);
    positive_vertical.back() &= mask;
    negative_vertical.back() &= mask;
    std::size_t score = text.size();
    for(std::size_t block = 0; block < block_count; ++block){
        score += std::popcount(positive_vertical[block]);
        score -= std::popcount(negative_vertical[block]);
    }
    return score;
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_MYERS_EDIT_DISTANCE_HPP_INCLUDED
