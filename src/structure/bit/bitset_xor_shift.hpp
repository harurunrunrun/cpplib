#ifndef CPPLIB_SRC_STRUCTURE_BIT_BITSET_XOR_SHIFT_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_BIT_BITSET_XOR_SHIFT_HPP_INCLUDED

#include <array>
#include <limits>
#include "../array/static_or_vector.hpp"
#include <bit>
#include <cstddef>
#include <cstdint>
#include <stdexcept>

template<std::size_t MAX_BITS = std::numeric_limits<std::size_t>::max()>
class BitsetXorShift{
    static constexpr std::size_t WORD_BITS = 64;
    static constexpr std::size_t MAX_WORDS =
        MAX_BITS / WORD_BITS + static_cast<std::size_t>(MAX_BITS % WORD_BITS != 0);

    std::size_t bit_size = 0;
    cpplib_detail::StaticOrVector<std::uint64_t, (MAX_BITS == std::numeric_limits<std::size_t>::max() ? -1 : static_cast<std::ptrdiff_t>(MAX_WORDS))> words{};

    std::size_t word_count() const noexcept{
        return bit_size / WORD_BITS +
            static_cast<std::size_t>(bit_size % WORD_BITS != 0);
    }

    void check_position(std::size_t position, const char* message) const{
        if(position >= bit_size)[[unlikely]] throw std::runtime_error(message);
    }

    void trim() noexcept{
        const std::size_t count = word_count();
        if(count == 0) return;
        const std::size_t remainder = bit_size % WORD_BITS;
        if(remainder != 0){
            words[count - 1] &= (std::uint64_t{1} << remainder) - 1;
        }
    }

public:
    explicit BitsetXorShift(std::size_t size = (MAX_BITS == std::numeric_limits<std::size_t>::max() ? 0 : MAX_BITS)): bit_size(size){
        if(size > MAX_BITS)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: capacity violation (BitsetXorShift constructor)."
            );
        }
        words.resize(word_count());
    }

    static constexpr std::size_t capacity() noexcept requires(MAX_BITS != std::numeric_limits<std::size_t>::max()){ return MAX_BITS; }
    std::size_t capacity() const noexcept requires(MAX_BITS == std::numeric_limits<std::size_t>::max()){ return bit_size; }
    std::size_t size() const noexcept{ return bit_size; }
    bool empty() const noexcept{ return bit_size == 0; }

    bool test(std::size_t position) const{
        check_position(
            position,
            "library assertion fault: range violation (BitsetXorShift::test)."
        );
        return ((words[position / WORD_BITS] >> (position % WORD_BITS)) & 1U) != 0;
    }

    bool operator[](std::size_t position) const{ return test(position); }

    BitsetXorShift& set(std::size_t position, bool value = true){
        check_position(
            position,
            "library assertion fault: range violation (BitsetXorShift::set)."
        );
        const std::uint64_t mask = std::uint64_t{1} << (position % WORD_BITS);
        if(value) words[position / WORD_BITS] |= mask;
        else words[position / WORD_BITS] &= ~mask;
        return *this;
    }

    BitsetXorShift& reset(std::size_t position){ return set(position, false); }

    BitsetXorShift& flip(std::size_t position){
        check_position(
            position,
            "library assertion fault: range violation (BitsetXorShift::flip)."
        );
        words[position / WORD_BITS] ^= std::uint64_t{1} << (position % WORD_BITS);
        return *this;
    }

    BitsetXorShift& set(){
        for(std::size_t index = 0; index < word_count(); ++index){
            words[index] = ~std::uint64_t{0};
        }
        trim();
        return *this;
    }

    BitsetXorShift& reset() noexcept{
        for(std::size_t index = 0; index < word_count(); ++index) words[index] = 0;
        return *this;
    }

    BitsetXorShift& flip(){
        for(std::size_t index = 0; index < word_count(); ++index){
            words[index] = ~words[index];
        }
        trim();
        return *this;
    }

    std::size_t count() const noexcept{
        std::size_t result = 0;
        for(std::size_t index = 0; index < word_count(); ++index){
            result += static_cast<std::size_t>(std::popcount(words[index]));
        }
        return result;
    }

    bool any() const noexcept{
        for(std::size_t index = 0; index < word_count(); ++index){
            if(words[index] != 0) return true;
        }
        return false;
    }

    bool none() const noexcept{ return !any(); }

    bool all() const noexcept{
        const auto full = bit_size / WORD_BITS;
        for(std::size_t i = 0; i < full; ++i){
            if(words[i] != ~std::uint64_t{0}) return false;
        }
        const auto tail = bit_size % WORD_BITS;
        return tail == 0 || words[full] == (std::uint64_t{1} << tail) - 1;
    }

    BitsetXorShift& xor_left_shift(std::size_t shift) noexcept{
        if(shift >= bit_size) return *this;
        if constexpr(MAX_WORDS == 1){
            const auto mask = ~std::uint64_t{0} >> (WORD_BITS - bit_size);
            words[0] ^= (words[0] << shift) & mask;
            return *this;
        }
        const std::size_t count = word_count();
        const std::size_t word_shift = shift / WORD_BITS;
        const unsigned bit_shift = static_cast<unsigned>(shift % WORD_BITS);

        if(bit_shift == 0){
            if(word_shift == 0) return reset();
            for(std::size_t i = count; i-- > word_shift;){
                words[i] ^= words[i - word_shift];
            }
        }else{
            // Read high to low so both source words still have their old values.
            for(std::size_t i = count - 1; i > word_shift; --i){
                const auto src = i - word_shift;
                words[i] ^= (words[src] << bit_shift) |
                    (words[src - 1] >> (WORD_BITS - bit_shift));
            }
            words[word_shift] ^= words[0] << bit_shift;
        }
        trim();
        return *this;
    }

    BitsetXorShift& xor_right_shift(std::size_t shift) noexcept{
        if(shift >= bit_size) return *this;
        if constexpr(MAX_WORDS == 1){
            words[0] ^= words[0] >> shift;
            return *this;
        }
        const std::size_t count = word_count();
        const std::size_t word_shift = shift / WORD_BITS;
        const unsigned bit_shift = static_cast<unsigned>(shift % WORD_BITS);

        const auto end = count - word_shift;
        if(bit_shift == 0){
            if(word_shift == 0) return reset();
            for(std::size_t i = 0; i < end; ++i){
                words[i] ^= words[i + word_shift];
            }
        }else{
            for(std::size_t i = 0; i + 1 < end; ++i){
                const auto src = i + word_shift;
                words[i] ^= (words[src] >> bit_shift) |
                    (words[src + 1] << (WORD_BITS - bit_shift));
            }
            words[end - 1] ^= words[count - 1] >> bit_shift;
        }
        // Shifting toward lower indices preserves the zero padding.
        return *this;
    }

    BitsetXorShift& operator^=(const BitsetXorShift& other){
        if(bit_size != other.bit_size)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: size violation (BitsetXorShift::operator^=)."
            );
        }
        for(std::size_t index = 0; index < word_count(); ++index){
            words[index] ^= other.words[index];
        }
        return *this;
    }

    friend BitsetXorShift operator^(BitsetXorShift left, const BitsetXorShift& right){
        left ^= right;
        return left;
    }

    friend bool operator==(const BitsetXorShift& left, const BitsetXorShift& right){
        if(left.bit_size != right.bit_size) return false;
        for(std::size_t index = 0; index < left.word_count(); ++index){
            if(left.words[index] != right.words[index]) return false;
        }
        return true;
    }

    friend bool operator!=(const BitsetXorShift& left, const BitsetXorShift& right){
        return !(left == right);
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_BIT_BITSET_XOR_SHIFT_HPP_INCLUDED
