#ifndef CPPLIB_SRC_STRUCTURE_WAVELET_MATRIX_STATIC_COMPRESSED_WAVELET_MATRIX_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_WAVELET_MATRIX_STATIC_COMPRESSED_WAVELET_MATRIX_HPP_INCLUDED
#include "../../array/static_or_vector.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <vector>
#include "wavelet_matrix.hpp"

template<
    class T,
    int MAX_SIZE = -1,
    int ID_BIT_WIDTH = std::numeric_limits<unsigned>::digits
>
struct CompressedWaveletMatrix{
    static_assert(MAX_SIZE == -1 || MAX_SIZE >= 0);
    static_assert(0 < ID_BIT_WIDTH && ID_BIT_WIDTH <= std::numeric_limits<unsigned>::digits);

private:
    using internal_id_type = unsigned;

    int _n = 0;
    std::vector<T> values;
    std::unique_ptr<WaveletMatrix<internal_id_type, MAX_SIZE, ID_BIT_WIDTH>> matrix;
    std::vector<int> occurrence_offset;
    std::vector<int> occurrences;

    void check_range(int l, int r, const char* message) const{
        if(l < 0 || r < l || _n < r)[[unlikely]] throw std::runtime_error(message);
    }
    int lower_id(const T& value) const{
        return static_cast<int>(std::lower_bound(values.begin(), values.end(), value) -
            values.begin());
    }
    int upper_id(const T& value) const{
        return static_cast<int>(std::upper_bound(values.begin(), values.end(), value) -
            values.begin());
    }
    std::optional<int> find_id(const T& value) const{
        int id = lower_id(value);
        if(id == cpplib_detail::checked_int_size(values.size()) || values[static_cast<std::size_t>(id)] != value){
            return std::nullopt;
        }
        return id;
    }
    int count_id_less(int l, int r, int upper) const{
        check_range(l, r, "library assertion fault: range violation (range_freq).");
        if(upper <= 0) return 0;
        if(cpplib_detail::checked_int_size(values.size()) <= upper) return r - l;
        return matrix->range_freq(l, r, static_cast<internal_id_type>(upper));
    }
    void compress_integral(const std::vector<T>& sequence, std::vector<internal_id_type>& ids){
        const auto [min_it, max_it] = std::minmax_element(sequence.begin(), sequence.end());
        const auto minimum = static_cast<std::int64_t>(*min_it);
        const auto range = static_cast<std::uint64_t>(static_cast<std::int64_t>(*max_it) - minimum) + 1;
        if(range <= sequence.size()){
            std::vector<int> code(static_cast<std::size_t>(range), -1);
            for(T value: sequence) code[static_cast<std::int64_t>(value) - minimum] = 0;
            for(std::size_t i = 0; i < code.size(); ++i){
                if(code[i] == -1) continue;
                code[i] = static_cast<int>(values.size());
                values.push_back(static_cast<T>(minimum + static_cast<std::int64_t>(i)));
            }
            for(int i = 0; i < _n; ++i){
                ids[i] = static_cast<internal_id_type>(code[static_cast<std::int64_t>(sequence[i]) - minimum]);
            }
            return;
        }

        std::vector<std::uint64_t> ordered(sequence.size());
        for(int i = 0; i < _n; ++i){
            const auto key = static_cast<std::uint64_t>(static_cast<std::int64_t>(sequence[i]) - minimum);
            ordered[i] = (key << 32) | static_cast<std::uint32_t>(i);
        }
        std::sort(ordered.begin(), ordered.end());
        for(int i = 0; i < _n; ++i){
            const auto index = static_cast<std::uint32_t>(ordered[i]);
            if(values.empty() || values.back() != sequence[index]){
                occurrence_offset.push_back(i);
                values.push_back(sequence[index]);
            }
            ids[index] = static_cast<internal_id_type>(values.size() - 1);
        }
        if(values.size() < 256){
            occurrence_offset.clear();
        }else{
            occurrence_offset.push_back(_n);
            occurrences.resize(sequence.size());
            for(int i = 0; i < _n; ++i) occurrences[i] = static_cast<std::uint32_t>(ordered[i]);
        }
    }
    void compress(const std::vector<T>& sequence, std::vector<internal_id_type>& ids){
        if constexpr(std::is_integral_v<T> && sizeof(T) <= sizeof(std::uint32_t) && !std::is_same_v<T, bool>){
            if(sequence.size() >= 1024){
                compress_integral(sequence, ids);
                return;
            }
        }
        values = std::vector<T>(sequence);
        std::sort(values.begin(), values.end());
        values.erase(std::unique(values.begin(), values.end()), values.end());
        for(int i = 0; i < _n; ++i){
            ids[i] = static_cast<internal_id_type>(lower_id(sequence[i]));
        }
    }
    void build_occurrences(const std::vector<internal_id_type>& ids){
        if(values.size() < 256) return;
        occurrence_offset.resize(values.size() + 1);
        for(const auto id: ids) ++occurrence_offset[id + 1];
        std::partial_sum(occurrence_offset.begin(), occurrence_offset.end(), occurrence_offset.begin());
        occurrences.resize(ids.size());
        for(int i = 0; i < _n; ++i) occurrences[occurrence_offset[ids[i]]++] = i;
        std::move_backward(occurrence_offset.begin(), occurrence_offset.end() - 1, occurrence_offset.end());
        occurrence_offset.front() = 0;
    }

public:
    explicit CompressedWaveletMatrix(const std::vector<T>& sequence):
        _n(cpplib_detail::checked_int_size(sequence.size())), matrix(nullptr){
        if(sequence.size() > static_cast<std::size_t>(MAX_SIZE))[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (constructor).");
        }
        std::vector<internal_id_type> ids(sequence.size());
        compress(sequence, ids);
        matrix = std::make_unique<WaveletMatrix<internal_id_type, MAX_SIZE, ID_BIT_WIDTH>>(ids);
        if(occurrence_offset.empty()) build_occurrences(ids);
    }

    template<std::size_t N>
    explicit CompressedWaveletMatrix(const std::array<T, N>& sequence):
        CompressedWaveletMatrix(std::vector<T>(sequence.begin(), sequence.end())){
        static_assert(N <= static_cast<std::size_t>(MAX_SIZE));
    }

    CompressedWaveletMatrix(const CompressedWaveletMatrix&) = delete;
    CompressedWaveletMatrix& operator=(const CompressedWaveletMatrix&) = delete;
    CompressedWaveletMatrix(CompressedWaveletMatrix&&) = default;
    CompressedWaveletMatrix& operator=(CompressedWaveletMatrix&&) = default;

    int size() const{ return _n; }
    int value_count() const{ return cpplib_detail::checked_int_size(values.size()); }
    const T& value(int id) const{
        if(id < 0 || cpplib_detail::checked_int_size(values.size()) <= id)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (value).");
        }
        return values[static_cast<std::size_t>(id)];
    }

    T access(int k) const{ return values[static_cast<std::size_t>(matrix->access(k))]; }
    T operator[](int k) const{ return access(k); }

    int rank(const T& value, int r) const{ return rank(value, 0, r); }
    int rank(const T& value, int l, int r) const{
        check_range(l, r, "library assertion fault: range violation (rank).");
        auto id = find_id(value);
        if(!id) return 0;
        if(!occurrence_offset.empty()){
            const auto first = occurrences.begin() + occurrence_offset[*id];
            const auto last = occurrences.begin() + occurrence_offset[*id + 1];
            if(last - first <= 256){
                const auto lower = std::lower_bound(first, last, l);
                return static_cast<int>(std::lower_bound(lower, last, r) - lower);
            }
        }
        return matrix->rank(static_cast<internal_id_type>(*id), l, r);
    }
    int select(const T& value, int k) const{
        if(k < 0)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (select).");
        }
        auto id = find_id(value);
        if(!id) return _n;
        if(!occurrence_offset.empty()){
            const int first = occurrence_offset[*id], last = occurrence_offset[*id + 1];
            return k < last - first ? occurrences[first + k] : _n;
        }
        return matrix->select(static_cast<internal_id_type>(*id), k);
    }

    T kth_smallest(int l, int r, int k) const{
        return values[static_cast<std::size_t>(matrix->kth_smallest(l, r, k))];
    }
    T kth_largest(int l, int r, int k) const{
        return values[static_cast<std::size_t>(matrix->kth_largest(l, r, k))];
    }
    T quantile(int l, int r, int k) const{ return kth_smallest(l, r, k); }

    int range_freq(int l, int r, const T& upper) const{
        return count_id_less(l, r, lower_id(upper));
    }
    int range_freq(int l, int r, const T& lower, const T& upper) const{
        if(upper < lower)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (range_freq).");
        }
        return count_id_less(l, r, lower_id(upper)) -
            count_id_less(l, r, lower_id(lower));
    }
    int count_greater(int l, int r, const T& value) const{
        return r - l - count_id_less(l, r, upper_id(value));
    }

    T range_min(int l, int r) const{ return kth_smallest(l, r, 0); }
    T range_max(int l, int r) const{ return kth_largest(l, r, 0); }
    T median_floor(int l, int r) const{
        check_range(l, r, "library assertion fault: range violation (median_floor).");
        if(l == r)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (median_floor).");
        }
        return kth_smallest(l, r, (r - l - 1) / 2);
    }
    T median_ceil(int l, int r) const{
        check_range(l, r, "library assertion fault: range violation (median_ceil).");
        if(l == r)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (median_ceil).");
        }
        return kth_smallest(l, r, (r - l) / 2);
    }

    std::optional<T> prev_value(int l, int r, const T& upper) const{
        int count = range_freq(l, r, upper);
        if(count == 0) return std::nullopt;
        return kth_smallest(l, r, count - 1);
    }
    std::optional<T> next_value(int l, int r, const T& lower) const{
        int count = range_freq(l, r, lower);
        if(count == r - l) return std::nullopt;
        return kth_smallest(l, r, count);
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_WAVELET_MATRIX_STATIC_COMPRESSED_WAVELET_MATRIX_HPP_INCLUDED
