#ifndef CPPLIB_SRC_STRUCTURE_WAVELET_MATRIX_STATIC_FULLY_INDEXABLE_DICTIONARY_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_WAVELET_MATRIX_STATIC_FULLY_INDEXABLE_DICTIONARY_HPP_INCLUDED

#include <algorithm>
#include <array>
#include "../../array/static_or_vector.hpp"
#include "../../bit/select_set_bit.hpp"
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

template<class T, class W, int MAX_SIZE, int BIT_WIDTH>
struct WeightedWaveletMatrix;

template<class T, int MAX_SIZE, int BIT_WIDTH>
struct WaveletMatrix;

template<int MAX_SIZE = -1>
struct FullyIndexableDictionary{
    static_assert(MAX_SIZE == -1 || MAX_SIZE >= 0);

private:
    template<class, class, int, int>
    friend struct WeightedWaveletMatrix;
    template<class, int, int>
    friend struct WaveletMatrix;

    static constexpr int fixed_word_count = MAX_SIZE < 0 ? 0 : MAX_SIZE / 64 + (MAX_SIZE % 64 != 0);
    int word_count = 0;
    int _n = 0;
    cpplib_detail::StaticOrVector<std::uint64_t, (MAX_SIZE < 0 ? -1 : fixed_word_count)> bit{};
    cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : fixed_word_count + 1)> prefix{};

    void check_position(int k, const char* message) const{
        if(k < 0 || _n < k)[[unlikely]] throw std::runtime_error(message);
    }

    static int count_ones(std::uint64_t word){
#if defined(__x86_64__) && !defined(__POPCNT__)
        // Count bits in pairs, then in groups of four and eight.
        word -= (word >> 1) & 0x5555555555555555ULL;
        word = (word & 0x3333333333333333ULL) + ((word >> 2) & 0x3333333333333333ULL);
        word = (word + (word >> 4)) & 0x0f0f0f0f0f0f0f0fULL;
        return static_cast<int>((word * 0x0101010101010101ULL) >> 56);
#else
        return std::popcount(word);
#endif
    }

    template<class IsOne>
    void build_from_bits(IsOne is_one){
        prefix[0] = 0;
        const int words = _n / 64 + (_n % 64 != 0);
        for(int k = 0; k < words; ++k){
            const int start = k * 64;
            const int length = std::min(64, _n - start);
            std::uint64_t word = 0;
            int i = 0;
            for(; i + 4 <= length; i += 4){
                const std::uint64_t bits = static_cast<std::uint64_t>(is_one(start + i))
                    | (static_cast<std::uint64_t>(is_one(start + i + 1)) << 1)
                    | (static_cast<std::uint64_t>(is_one(start + i + 2)) << 2)
                    | (static_cast<std::uint64_t>(is_one(start + i + 3)) << 3);
                word |= bits << i;
            }
            for(; i < length; ++i){
                word |= static_cast<std::uint64_t>(is_one(start + i)) << i;
            }
            bit[k] = word;
            prefix[k + 1] = prefix[k] + count_ones(word);
        }
    }

    // Unlike a rank endpoint, an access position always has a backing word.
    std::pair<bool, int> bit_and_ones_before(int k) const{
        const std::uint64_t word = bit[k >> 6];
        const std::uint64_t mask = std::uint64_t{1} << (k & 63);
        return {(word & mask) != 0, prefix[k >> 6] + count_ones(word & (mask - 1))};
    }

    int rank_unchecked(bool value, int r) const{
        const int word = r >> 6;
        int ones = prefix[word];
        if((r & 63) != 0){
            ones += count_ones(bit[word] & ((std::uint64_t{1} << (r & 63)) - 1));
        }
        return value ? ones : r - ones;
    }

public:
    explicit FullyIndexableDictionary(int n = 0){
        if(n < 0 || (MAX_SIZE >= 0 && MAX_SIZE < n))[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (constructor).");
        }
        _n = n;
        word_count = MAX_SIZE < 0 ? n / 64 + (n % 64 != 0) : fixed_word_count;
        bit.resize(static_cast<std::size_t>(word_count));
        prefix.resize(static_cast<std::size_t>(word_count) + 1);
    }

    explicit FullyIndexableDictionary(const std::vector<bool>& values):
        FullyIndexableDictionary(cpplib_detail::checked_int_size(values.size())){
        build_from_bits([&](int k){ return values[static_cast<std::size_t>(k)]; });
    }

    int size() const{ return _n; }

    void set(int k, bool value = true){
        if(k < 0 || _n <= k)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (set).");
        }
        std::uint64_t mask = std::uint64_t{1} << (k & 63);
        if(value) bit[k >> 6] |= mask;
        else bit[k >> 6] &= ~mask;
    }

    void build(){
        prefix[0] = 0;
        for(int k = 0; k < word_count; k++){
            prefix[k + 1] = prefix[k] + count_ones(bit[k]);
        }
    }

    bool operator[](int k) const{
        if(k < 0 || _n <= k)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (operator[]).");
        }
        return (bit[k >> 6] >> (k & 63)) & 1;
    }

    int rank(bool value, int r) const{
        check_position(r, "library assertion fault: range violation (rank).");
        return rank_unchecked(value, r);
    }

    int rank(bool value, int l, int r) const{
        if(l < 0 || r < l || _n < r)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (rank).");
        }
        return rank(value, r) - rank(value, l);
    }

    int select(bool value, int k) const{
        if(k < 0)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (select).");
        }
        int total = rank(value, _n);
        if(total <= k) return _n;
        if(total == _n) return k;

        const int words = _n / 64 + (_n % 64 != 0);
        auto count_before_word = [&](int word){
            const int ones = prefix[static_cast<std::size_t>(word)];
            return value ? ones : (word < words ? word * 64 : _n) - ones;
        };
        int low = 0, high = words;
        while(low < high){
            const int mid = low + (high - low) / 2;
            if(count_before_word(mid + 1) <= k) low = mid + 1;
            else high = mid;
        }

        const int word = low;
        const int offset = k - count_before_word(word);
        const int length = std::min(64, _n - (word << 6));
        const std::uint64_t valid = length == 64
            ? ~std::uint64_t{0}
            : (std::uint64_t{1} << length) - 1;
        std::uint64_t candidates = value
            ? bit[static_cast<std::size_t>(word)] & valid
            : ~bit[static_cast<std::size_t>(word)] & valid;
        return (word << 6) + cpplib_detail::select_set_bit(candidates, offset);
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_WAVELET_MATRIX_STATIC_FULLY_INDEXABLE_DICTIONARY_HPP_INCLUDED
