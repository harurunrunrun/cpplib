#ifndef CPPLIB_SRC_STRUCTURE_WAVELET_MATRIX_STATIC_WAVELET_MATRIX_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_WAVELET_MATRIX_STATIC_WAVELET_MATRIX_HPP_INCLUDED

#include <array>
#include <bit>
#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "../../array/static_or_vector.hpp"
#include "fully_indexable_dictionary.hpp"

template<
    class T,
    int MAX_SIZE = -1,
    int BIT_WIDTH = std::numeric_limits<std::make_unsigned_t<T>>::digits
>
struct WaveletMatrix{
    static_assert(std::is_integral_v<T>);
    static_assert(MAX_SIZE == -1 || MAX_SIZE >= 0);
    using U = std::make_unsigned_t<T>;
    static constexpr int digits = std::numeric_limits<U>::digits;
    static_assert(0 < BIT_WIDTH && BIT_WIDTH <= digits);
    static_assert(!std::is_signed_v<T> || BIT_WIDTH == digits);

private:
    struct State{
        std::array<int, BIT_WIDTH> middle{};
        std::array<std::optional<FullyIndexableDictionary<MAX_SIZE>>, BIT_WIDTH> matrix;

        State(int n, int bit_count){
            for(int bit = 0; bit < bit_count; ++bit) matrix[bit].emplace(n);
        }
    };

    int _n = 0;
    int bit_count = 0;
    U prefix_mask = 0;
    U prefix = 0;
    std::unique_ptr<State> state;

    static constexpr U sign_mask = std::is_signed_v<T>
        ? U{1} << (digits - 1) : U{0};
    static U encode(T value){ return static_cast<U>(value) ^ sign_mask; }
    static T decode(U value){ return static_cast<T>(value ^ sign_mask); }

    void check_range(int l, int r, const char* message) const{
        if(l < 0 || r < l || _n < r)[[unlikely]] throw std::runtime_error(message);
    }

    int count_less_encoded(int l, int r, U upper) const{
        const U upper_prefix = upper & prefix_mask;
        if(upper_prefix != prefix) return upper_prefix > prefix ? r - l : 0;

        int result = 0;
        for(int bit = bit_count - 1; bit >= 0 && l != r; --bit){
            const auto& dictionary = *state->matrix[bit];
            const int left_l = dictionary.rank_unchecked(false, l);
            const int left_r = dictionary.rank_unchecked(false, r);
            if((upper >> bit) & 1){
                result += left_r - left_l;
                l = state->middle[bit] + (l - left_l);
                r = state->middle[bit] + (r - left_r);
            }else{
                l = left_l;
                r = left_r;
            }
        }
        return result;
    }

    std::pair<int, int> rank_range(U key, int l, int r) const{
        if((key & prefix_mask) != prefix) return {0, 0};
        for(int bit = bit_count - 1; bit >= 0 && l != r; --bit){
            const bool value = (key >> bit) & 1;
            const int offset = value ? state->middle[bit] : 0;
            const auto& dictionary = *state->matrix[bit];
            l = offset + dictionary.rank_unchecked(value, l);
            r = offset + dictionary.rank_unchecked(value, r);
        }
        return {l, r};
    }

public:
    explicit WaveletMatrix(const std::vector<T>& values):
        _n(cpplib_detail::checked_int_size(values.size())){
        if(values.size() > static_cast<std::size_t>(MAX_SIZE))[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (constructor).");
        }
        const U first = values.empty() ? U{0} : encode(values.front());
        U differing_bits = 0;
        std::vector<U> current;
        current.reserve(values.size());
        for(T input: values){
            const U value = encode(input);
            if constexpr(BIT_WIDTH < digits){
                if((value >> BIT_WIDTH) != 0)[[unlikely]]{
                    throw std::runtime_error("library assertion fault: bit width violation (constructor).");
                }
            }
            differing_bits |= value ^ first;
            current.push_back(value);
        }

        bit_count = std::bit_width(differing_bits);
        if(bit_count < digits){
            prefix_mask = static_cast<U>(std::numeric_limits<U>::max() << bit_count);
        }
        prefix = first & prefix_mask;
        if(bit_count == 0) return;

        state = std::make_unique<State>(_n, bit_count);
        std::vector<U> next(values.size());
        for(int bit = bit_count - 1; bit >= 0; --bit){
            auto& dictionary = *state->matrix[bit];
            dictionary.build_from_bits([&](int k){ return (current[k] >> bit) & U{1}; });
            state->middle[bit] = dictionary.rank(false, _n);
            if(bit == 0) break;

            int left = 0, right = state->middle[bit];
            for(int k = 0; k < _n; k++){
                const U value = current[k];
                const int one = static_cast<int>((value >> bit) & U{1});
                next[one ? right : left] = value;
                left += 1 - one;
                right += one;
            }
            current.swap(next);
        }
    }

    template<std::size_t N>
    explicit WaveletMatrix(const std::array<T, N>& values):
        WaveletMatrix(std::vector<T>(values.begin(), values.end())){
        static_assert(N <= static_cast<std::size_t>(MAX_SIZE));
    }

    WaveletMatrix(const WaveletMatrix&) = delete;
    WaveletMatrix& operator=(const WaveletMatrix&) = delete;
    WaveletMatrix(WaveletMatrix&&) = default;
    WaveletMatrix& operator=(WaveletMatrix&&) = default;

    int size() const{ return _n; }

    T access(int k) const{
        if(k < 0 || _n <= k)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (access).");
        }
        U value = prefix;
        for(int bit = bit_count - 1; bit >= 0; --bit){
            const auto& dictionary = *state->matrix[bit];
            const auto [one, ones] = dictionary.bit_and_ones_before(k);
            value |= static_cast<U>(one) << bit;
            k = one ? state->middle[bit] + ones : k - ones;
        }
        return decode(value);
    }
    T operator[](int k) const{ return access(k); }

    int rank(T value, int r) const{ return rank(value, 0, r); }
    int rank(T value, int l, int r) const{
        check_range(l, r, "library assertion fault: range violation (rank).");
        const auto [first, last] = rank_range(encode(value), l, r);
        return last - first;
    }

    int select(T value, int k) const{
        if(k < 0)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (select).");
        }
        const U key = encode(value);
        const auto [first, last] = rank_range(key, 0, _n);
        if(last - first <= k) return _n;

        int position = first + k;
        // Invert each stable partition, from the lowest bit back to the highest.
        for(int bit = 0; bit < bit_count; ++bit){
            const bool one = (key >> bit) & 1;
            if(one) position -= state->middle[bit];
            position = state->matrix[bit]->select(one, position);
        }
        return position;
    }

    T kth_smallest(int l, int r, int k) const{
        check_range(l, r, "library assertion fault: range violation (kth_smallest).");
        if(k < 0 || r - l <= k)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (kth_smallest).");
        }
        U value = prefix;
        for(int bit = bit_count - 1; bit >= 0; --bit){
            const auto& dictionary = *state->matrix[bit];
            const int left_l = dictionary.rank(false, l);
            const int left_r = dictionary.rank(false, r);
            const int zero = left_r - left_l;
            if(k < zero){
                l = left_l;
                r = left_r;
            }else{
                value |= U{1} << bit;
                k -= zero;
                l = state->middle[bit] + (l - left_l);
                r = state->middle[bit] + (r - left_r);
            }
        }
        return decode(value);
    }
    T kth_largest(int l, int r, int k) const{
        check_range(l, r, "library assertion fault: range violation (kth_largest).");
        if(k < 0 || r - l <= k)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (kth_largest).");
        }
        return kth_smallest(l, r, r - l - 1 - k);
    }

    int range_freq(int l, int r, T upper) const{
        check_range(l, r, "library assertion fault: range violation (range_freq).");
        return count_less_encoded(l, r, encode(upper));
    }
    int range_freq(int l, int r, T lower, T upper) const{
        check_range(l, r, "library assertion fault: range violation (range_freq).");
        if(upper < lower)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (range_freq).");
        }
        return count_less_encoded(l, r, encode(upper)) -
            count_less_encoded(l, r, encode(lower));
    }

    std::optional<T> prev_value(int l, int r, T upper) const{
        int count = range_freq(l, r, upper);
        if(count == 0) return std::nullopt;
        return kth_smallest(l, r, count - 1);
    }
    std::optional<T> next_value(int l, int r, T lower) const{
        int count = range_freq(l, r, lower);
        if(count == r - l) return std::nullopt;
        return kth_smallest(l, r, count);
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_WAVELET_MATRIX_STATIC_WAVELET_MATRIX_HPP_INCLUDED
