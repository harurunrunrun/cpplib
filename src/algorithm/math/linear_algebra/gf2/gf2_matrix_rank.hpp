#ifndef CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_GF2_GF2_MATRIX_RANK_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_GF2_GF2_MATRIX_RANK_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace gf2_matrix_internal{

using Word = std::uint64_t;
using Rows = std::vector<std::vector<Word>>;

inline Rows pack(
    const std::vector<std::string>& matrix, std::size_t columns,
    const char* width_error, const char* value_error
){
    const std::size_t words = columns / 64 + (columns % 64 != 0);
    Rows rows;
    rows.reserve(matrix.size());
    for(const auto& line: matrix){
        if(line.size() != columns)[[unlikely]] throw std::invalid_argument(width_error);
        auto& row = rows.emplace_back(words);
        for(std::size_t word = 0; word < words; ++word){
            const std::size_t start = word * 64;
            const std::size_t bits = std::min<std::size_t>(64, columns - start);
            Word packed = 0;
            std::size_t bit = 0;
            if constexpr(CHAR_BIT == 8 && ('0' & 1) == 0 &&
                         std::endian::native == std::endian::little){
                constexpr Word low_bits = 0x0101010101010101ULL;
                constexpr Word zero_bytes = low_bits * static_cast<unsigned char>('0');
                for(; bit + 8 <= bits; bit += 8){
                    Word bytes;
                    std::memcpy(&bytes, line.data() + start + bit, sizeof(bytes));
                    const Word digits = bytes ^ zero_bytes;
                    if((digits & ~low_bits) != 0)[[unlikely]] throw std::invalid_argument(value_error);
                    packed |= ((digits * Word{0x0102040810204080ULL}) >> 56) << bit;
                }
            }
            for(; bit < bits; ++bit){
                const unsigned digit = static_cast<unsigned char>(line[start + bit]) -
                    static_cast<unsigned char>('0');
                if(digit > 1)[[unlikely]] throw std::invalid_argument(value_error);
                packed |= static_cast<Word>(digit) << bit;
            }
            row[word] = packed;
        }
    }
    return rows;
}

inline void xor_tail(std::vector<Word>& row, const Word* suffix, std::size_t first){
    for(std::size_t word = first; word < row.size(); ++word) row[word] ^= suffix[word - first];
}

template<bool FullRank>
std::size_t finish_elimination(
    Rows& rows, std::size_t columns, std::size_t rank, std::size_t column
){
    for(; column < columns && rank < rows.size(); ++column){
        const std::size_t word = column / 64;
        const Word bit = Word{1} << (column % 64);
        std::size_t pivot = rank;
        while(pivot < rows.size() && (rows[pivot][word] & bit) == 0) ++pivot;
        if(pivot == rows.size()){
            if constexpr(FullRank) return rank;
            continue;
        }
        if(pivot != rank) std::swap(rows[rank], rows[pivot]);
        for(std::size_t row = rank + 1; row < rows.size(); ++row){
            if(rows[row][word] & bit) xor_tail(rows[row], rows[rank].data() + word, word);
        }
        ++rank;
    }
    return rank;
}

template<bool FullRank = false>
std::size_t eliminate(Rows& rows, std::size_t columns){
    constexpr std::size_t block = 6;
    std::size_t rank = 0;
    std::vector<Word> combinations;
    for(std::size_t column = 0; column < columns && rank < rows.size();){
        if(rows.size() - rank < 96 || columns - column < block){
            return finish_elimination<FullRank>(rows, columns, rank, column);
        }

        const std::size_t word = column / 64;
        const std::size_t offset = column % 64;
        const std::size_t width = std::min(block, 64 - offset);
        std::array<Word, block> pivot_bits{}, pivot_words{};
        std::size_t pivots = 0;
        const auto reduce_word = [&](Word& bits){
            unsigned selected = 0;
            for(std::size_t i = 0; i < pivots; ++i){
                if(bits & pivot_bits[i]){
                    bits ^= pivot_words[i];
                    selected |= 1U << i;
                }
            }
            return selected;
        };
        for(std::size_t bit = offset; bit < offset + width && rank + pivots < rows.size(); ++bit){
            const Word mask = Word{1} << bit;
            const std::size_t slot = rank + pivots;
            std::size_t pivot = slot;
            for(; pivot < rows.size(); ++pivot){
                Word bits = rows[pivot][word];
                reduce_word(bits);
                if(bits & mask) break;
            }
            if(pivot == rows.size()){
                if constexpr(FullRank) return rank + pivots;
                continue;
            }
            if(pivot != slot) std::swap(rows[slot], rows[pivot]);
            for(std::size_t i = 0; i < pivots; ++i){
                if(rows[slot][word] & pivot_bits[i]){
                    xor_tail(rows[slot], rows[rank + i].data() + word, word);
                }
            }
            pivot_bits[pivots] = mask;
            pivot_words[pivots++] = rows[slot][word];
        }
        column += width;
        if(pivots == 0) continue;

        // Map the current block of bits to the combination of pivot rows to clear them.
        std::array<unsigned, 1U << block> choice{};
        for(unsigned mask = 1; mask < (1U << width); ++mask){
            Word bits = static_cast<Word>(mask) << offset;
            choice[mask] = reduce_word(bits);
        }
        const std::size_t tail = rows[rank].size() - word;
        combinations.resize(tail * (1U << pivots));
        std::fill_n(combinations.begin(), tail, Word{0});
        for(unsigned mask = 1; mask < (1U << pivots); ++mask){
            const std::size_t pivot = rank + std::countr_zero(mask);
            const Word* prior = combinations.data() + (mask & (mask - 1)) * tail;
            Word* current = combinations.data() + mask * tail;
            for(std::size_t i = 0; i < tail; ++i) current[i] = prior[i] ^ rows[pivot][word + i];
        }
        rank += pivots;
        const Word low = (Word{1} << width) - 1;
        for(std::size_t row = rank; row < rows.size(); ++row){
            const auto mask = choice[(rows[row][word] >> offset) & low];
            if(mask != 0) xor_tail(rows[row], combinations.data() + mask * tail, word);
        }
    }
    return rank;
}

} // namespace gf2_matrix_internal

inline std::size_t gf2_matrix_rank(
    const std::vector<std::string>& matrix,
    std::size_t column_count
){
    auto rows = gf2_matrix_internal::pack(matrix, column_count,
        "gf2_matrix_rank requires rows of the declared width",
        "gf2_matrix_rank accepts only binary characters");
    return gf2_matrix_internal::eliminate(rows, column_count);
}

inline std::size_t gf2_matrix_rank(const std::vector<std::string>& matrix){
    return gf2_matrix_rank(matrix, matrix.empty() ? 0 : matrix.front().size());
}

#endif  // CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_GF2_GF2_MATRIX_RANK_HPP_INCLUDED
