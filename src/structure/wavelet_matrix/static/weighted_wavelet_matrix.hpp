#ifndef CPPLIB_SRC_STRUCTURE_WAVELET_MATRIX_STATIC_WEIGHTED_WAVELET_MATRIX_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_WAVELET_MATRIX_STATIC_WEIGHTED_WAVELET_MATRIX_HPP_INCLUDED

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
    class W,
    int MAX_SIZE = -1,
    int BIT_WIDTH = std::numeric_limits<std::make_unsigned_t<T>>::digits
>
struct WeightedWaveletMatrix{
    static_assert(std::is_integral_v<T>);
    static_assert(MAX_SIZE == -1 || MAX_SIZE >= 0);
    using U = std::make_unsigned_t<T>;
    static constexpr int digits = std::numeric_limits<U>::digits;
    static_assert(0 < BIT_WIDTH && BIT_WIDTH <= digits);
    static_assert(!std::is_signed_v<T> || BIT_WIDTH == digits);

private:
    using Prefix = cpplib_detail::StaticOrVector<
        W, MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE) + 1>;
    struct Level{
        FullyIndexableDictionary<MAX_SIZE> dictionary;
        int middle = 0;
        Prefix prefix;

        explicit Level(int n): dictionary(n), prefix(static_cast<std::size_t>(n) + 1){}
    };

    struct State{
        Prefix original;
        std::array<std::optional<Level>, BIT_WIDTH> levels;

        explicit State(int n): original(static_cast<std::size_t>(n) + 1){}
    };

    struct Workspace{
        std::array<cpplib_detail::StaticOrVector<U, MAX_SIZE>, 2> values;
        std::array<cpplib_detail::StaticOrVector<W, MAX_SIZE>, 2> weights;

        explicit Workspace(std::size_t n){
            for(auto& row: values) row.resize(n);
            for(auto& row: weights) row.resize(n);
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

    template<class Collect>
    void visit_less_blocks(int l, int r, U upper, Collect collect) const{
        for(int bit = bit_count - 1; bit >= 0 && l != r; --bit){
            const auto& level = *state->levels[bit];
            const int left_l = level.dictionary.rank(false, l);
            const int left_r = level.dictionary.rank(false, r);
            if((upper >> bit) & 1){
                collect(level, left_l, left_r);
                l = level.middle + (l - left_l);
                r = level.middle + (r - left_r);
            }else{
                l = left_l;
                r = left_r;
            }
        }
    }

    int count_less_encoded(int l, int r, U upper) const{
        const U upper_prefix = upper & prefix_mask;
        if(upper_prefix != prefix) return upper_prefix > prefix ? r - l : 0;
        int result = 0;
        visit_less_blocks(l, r, upper, [&](const Level&, int first, int last){
            result += last - first;
        });
        return result;
    }

    W sum_less_encoded(int l, int r, U upper) const{
        const U upper_prefix = upper & prefix_mask;
        if(upper_prefix < prefix) return W{};
        if(upper_prefix > prefix) return state->original[r] - state->original[l];
        W result{};
        visit_less_blocks(l, r, upper, [&](const Level& level, int first, int last){
            result += level.prefix[last] - level.prefix[first];
        });
        return result;
    }

public:
    WeightedWaveletMatrix(const std::vector<T>& values, const std::vector<W>& weights):
        _n(cpplib_detail::checked_int_size(values.size())){
        if(values.size() != weights.size())[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (constructor).");
        }
        if(values.size() > static_cast<std::size_t>(MAX_SIZE))[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (constructor).");
        }
        state = std::make_unique<State>(_n);
        state->original[0] = W{};
        const U first = values.empty() ? U{0} : encode(values.front());
        U differing_bits = 0;
        for(int k = 0; k < _n; k++){
            const U value = encode(values[k]);
            if constexpr(BIT_WIDTH < digits){
                if((value >> BIT_WIDTH) != 0)[[unlikely]]{
                    throw std::runtime_error("library assertion fault: bit width violation (constructor).");
                }
            }
            differing_bits |= value ^ first;
            state->original[k + 1] = state->original[k] + weights[k];
        }
        bit_count = std::bit_width(differing_bits);
        if(bit_count < digits){
            prefix_mask = static_cast<U>(std::numeric_limits<U>::max() << bit_count);
        }
        prefix = first & prefix_mask;
        if(bit_count == 0) return;

        auto workspace = std::make_unique<Workspace>(values.size());
        auto* current = &workspace->values[0];
        auto* next = &workspace->values[1];
        auto* current_weight = &workspace->weights[0];
        auto* next_weight = &workspace->weights[1];
        for(int k = 0; k < _n; ++k){
            (*current)[k] = encode(values[k]);
            (*current_weight)[k] = weights[k];
        }

        for(int bit = bit_count - 1; bit >= 0; --bit){
            auto& level = state->levels[bit].emplace(_n);
            level.prefix[0] = W{};
            for(int k = 0; k < _n; k++){
                if(((*current)[k] >> bit) & 1) level.dictionary.set(k);
            }
            level.dictionary.build();
            level.middle = level.dictionary.rank(false, _n);
            int left = 0, right = level.middle;
            for(int k = 0; k < _n; k++){
                const U value = (*current)[k];
                const int destination = ((value >> bit) & 1) ? right++ : left++;
                (*next)[destination] = value;
                (*next_weight)[destination] = (*current_weight)[k];
            }
            for(int k = 0; k < _n; k++){
                level.prefix[k + 1] = level.prefix[k] + (*next_weight)[k];
            }
            std::swap(current, next);
            std::swap(current_weight, next_weight);
        }
    }

    template<std::size_t N>
    WeightedWaveletMatrix(
        const std::array<T, N>& values,
        const std::array<W, N>& weights
    ): WeightedWaveletMatrix(
        std::vector<T>(values.begin(), values.end()),
        std::vector<W>(weights.begin(), weights.end())
    ){
        static_assert(N <= static_cast<std::size_t>(MAX_SIZE));
    }

    WeightedWaveletMatrix(const WeightedWaveletMatrix&) = delete;
    WeightedWaveletMatrix& operator=(const WeightedWaveletMatrix&) = delete;
    WeightedWaveletMatrix(WeightedWaveletMatrix&&) = default;
    WeightedWaveletMatrix& operator=(WeightedWaveletMatrix&&) = default;

    int size() const{ return _n; }

    T access(int k) const{
        if(k < 0 || _n <= k)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (access).");
        }
        U value = prefix;
        for(int bit = bit_count - 1; bit >= 0; --bit){
            const auto& level = *state->levels[bit];
            const bool one = level.dictionary[k];
            if(one) value |= U{1} << bit;
            k = (one ? level.middle : 0) + level.dictionary.rank(one, k);
        }
        return decode(value);
    }
    T operator[](int k) const{ return access(k); }

    int rank(T value, int r) const{ return rank(value, 0, r); }
    int rank(T value, int l, int r) const{
        check_range(l, r, "library assertion fault: range violation (rank).");
        const U key = encode(value);
        if((key & prefix_mask) != prefix) return 0;
        for(int bit = bit_count - 1; bit >= 0 && l != r; --bit){
            const auto& level = *state->levels[bit];
            const bool one = (key >> bit) & 1;
            const int offset = one ? level.middle : 0;
            l = offset + level.dictionary.rank(one, l);
            r = offset + level.dictionary.rank(one, r);
        }
        return r - l;
    }

    T kth_smallest(int l, int r, int k) const{
        check_range(l, r, "library assertion fault: range violation (kth_smallest).");
        if(k < 0 || r - l <= k)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (kth_smallest).");
        }
        U value = prefix;
        for(int bit = bit_count - 1; bit >= 0; --bit){
            const auto& level = *state->levels[bit];
            const int left_l = level.dictionary.rank(false, l);
            const int left_r = level.dictionary.rank(false, r);
            const int zero = left_r - left_l;
            if(k < zero){
                l = left_l;
                r = left_r;
            }else{
                value |= U{1} << bit;
                k -= zero;
                l = level.middle + (l - left_l);
                r = level.middle + (r - left_r);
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

    W sum(int l, int r) const{
        check_range(l, r, "library assertion fault: range violation (sum).");
        return state->original[r] - state->original[l];
    }
    W range_sum(int l, int r, T upper) const{
        check_range(l, r, "library assertion fault: range violation (range_sum).");
        return sum_less_encoded(l, r, encode(upper));
    }

    std::pair<int, W> range_count_sum(int l, int r, T upper) const{
        check_range(l, r, "library assertion fault: range violation (range_count_sum).");
        const U encoded = encode(upper);
        const U upper_prefix = encoded & prefix_mask;
        if(upper_prefix < prefix) return {};
        if(upper_prefix > prefix) return {r - l, state->original[r] - state->original[l]};
        std::pair<int, W> result{};
        visit_less_blocks(l, r, encoded, [&](const Level& level, int first, int last){
            result.first += last - first;
            result.second += level.prefix[last] - level.prefix[first];
        });
        return result;
    }
    W range_sum(int l, int r, T lower, T upper) const{
        check_range(l, r, "library assertion fault: range violation (range_sum).");
        if(upper < lower)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (range_sum).");
        }
        return sum_less_encoded(l, r, encode(upper)) -
            sum_less_encoded(l, r, encode(lower));
    }
    W sum_k_smallest(int l, int r, int k) const{
        check_range(l, r, "library assertion fault: range violation (sum_k_smallest).");
        if(k < 0 || r - l < k)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (sum_k_smallest).");
        }
        W result{};
        for(int bit = bit_count - 1; bit >= 0; --bit){
            const auto& level = *state->levels[bit];
            const int left_l = level.dictionary.rank(false, l);
            const int left_r = level.dictionary.rank(false, r);
            const int zero = left_r - left_l;
            if(k <= zero){
                l = left_l;
                r = left_r;
            }else{
                result += level.prefix[left_r] - level.prefix[left_l];
                k -= zero;
                l = level.middle + (l - left_l);
                r = level.middle + (r - left_r);
            }
        }
        const auto& last = bit_count == 0 ? state->original : state->levels[0]->prefix;
        return result + last[l + k] - last[l];
    }
    W sum_k_largest(int l, int r, int k) const{
        check_range(l, r, "library assertion fault: range violation (sum_k_largest).");
        if(k < 0 || r - l < k)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (sum_k_largest).");
        }
        return sum(l, r) - sum_k_smallest(l, r, r - l - k);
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

#endif  // CPPLIB_SRC_STRUCTURE_WAVELET_MATRIX_STATIC_WEIGHTED_WAVELET_MATRIX_HPP_INCLUDED
