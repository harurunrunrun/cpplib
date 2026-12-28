#ifndef CPPLIB_SRC_STRUCTURE_BIT_SELECT_SET_BIT_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_BIT_SELECT_SET_BIT_HPP_INCLUDED

#include <array>
#include <bit>
#include <cstdint>

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#endif

namespace cpplib_detail{

inline int select_set_bit_portable(std::uint64_t word, int rank){
    if(rank < 4){
        while(rank-- > 0) word &= word - 1;
        return std::countr_zero(word);
    }
    // In each byte, store the position of the i-th one at index i.
    static constexpr auto positions = []{
        std::array<std::array<unsigned char, 8>, 256> table{};
        for(unsigned value = 1; value < 256; ++value){
            int i = 0;
            for(auto bits = value; bits; bits &= bits - 1){
                table[value][i++] = static_cast<unsigned char>(std::countr_zero(bits));
            }
        }
        return table;
    }();
    constexpr std::uint64_t ones_per_byte = 0x0101010101010101ULL;
    constexpr std::uint64_t high_bits = 0x8080808080808080ULL;
    auto count = word - ((word >> 1) & 0x5555555555555555ULL);
    count = (count & 0x3333333333333333ULL) + ((count >> 2) & 0x3333333333333333ULL);
    count = (count + (count >> 4)) & 0x0f0f0f0f0f0f0f0fULL;
    const auto prefix = count * ones_per_byte;
    const auto sufficient = ((prefix | high_bits) - (rank + 1) * ones_per_byte) & high_bits;
    const int offset = std::countr_zero(sufficient) & ~7;
    const int before = ((prefix << 8) >> offset) & 0xff;
    return offset + positions[(word >> offset) & 0xff][rank - before];
}

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
__attribute__((target("bmi2")))
inline int select_set_bit_bmi2(std::uint64_t word, int rank){
    return std::countr_zero(_pdep_u64(std::uint64_t(1) << rank, word));
}
#endif

inline int select_set_bit(std::uint64_t word, int rank){
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
    static const bool has_bmi2 = []{
        __builtin_cpu_init();
        return __builtin_cpu_supports("bmi2") != 0;
    }();
    if(has_bmi2) return select_set_bit_bmi2(word, rank);
#endif
    return select_set_bit_portable(word, rank);
}

} // namespace cpplib_detail

#endif  // CPPLIB_SRC_STRUCTURE_BIT_SELECT_SET_BIT_HPP_INCLUDED
