#ifndef CPPLIB_SRC_STRUCTURE_COMPRESSED_ELIAS_FANO_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_COMPRESSED_ELIAS_FANO_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

#include "../bit/select_set_bit.hpp"

class EliasFano {
    std::size_t size_ = 0;
    std::uint64_t universe_ = 0;
    int low_bits_ = 0;
    std::vector<std::uint64_t> lows_;
    std::vector<std::uint64_t> high_bits_;
    std::vector<std::size_t> select_samples_;
    std::vector<std::size_t> select_long_offsets_;
    std::vector<std::size_t> select_long_positions_;
    static constexpr std::size_t SAMPLE = 256;
    static constexpr std::size_t MAX_SHORT_SPAN_BITS = SAMPLE * SAMPLE;
    static constexpr std::size_t NO_LONG_BLOCK =
        std::numeric_limits<std::size_t>::max();

    [[nodiscard]] std::uint64_t low_at(std::size_t index) const {
        if (low_bits_ == 0) return 0;
        const std::size_t bit = index * static_cast<std::size_t>(low_bits_);
        const std::size_t word = bit / 64;
        const int offset = static_cast<int>(bit % 64);
        std::uint64_t value = lows_[word] >> offset;
        if (offset + low_bits_ > 64) {
            value |= lows_[word + 1] << (64 - offset);
        }
        return value & ((std::uint64_t{1} << low_bits_) - 1);
    }
    [[nodiscard]] std::size_t select_high(std::size_t index) const {
        const std::size_t block = index / SAMPLE;
        if (select_long_offsets_[block] != NO_LONG_BLOCK) {
            return select_long_positions_[
                select_long_offsets_[block] + index % SAMPLE
            ];
        }
        const auto position = select_samples_[block];
        if (index % SAMPLE == 0) return position;
        return select_from<true>(position + 1, index % SAMPLE - 1);
    }

    // Select by zero-based rank from position. For zeros, limit is the
    // requested high part plus the index just past the candidate block.
    template<bool One>
    [[nodiscard]] std::size_t select_from(
        std::size_t position, std::size_t rank, std::size_t limit = 0
    ) const {
        constexpr auto mask = One ? std::uint64_t{0} : ~std::uint64_t{0};
        auto word = position / 64;
        auto bits = (high_bits_[word] ^ mask) &
            (~std::uint64_t{0} << (position % 64));
        while (true) {
            const auto count = static_cast<std::size_t>(std::popcount(bits));
            if (rank < count) {
                return word * 64 + cpplib_detail::select_set_bit(
                    bits, static_cast<int>(rank)
                );
            }
            rank -= count;
            ++word;
            if constexpr (!One) {
                // word * 64 + rank + 1 is the requested high part plus
                // the number of ones already passed. Stop at the block end
                // even if the next sample follows a very long gap.
                if (word * 64 + rank + 1 == limit) return limit - 1;
            }
            bits = high_bits_[word] ^ mask;
        }
    }

public:
    EliasFano() = default;
    explicit EliasFano(const std::vector<std::uint64_t>& values) {
        build(values);
    }
    void build(const std::vector<std::uint64_t>& values) {
        for (std::size_t i = 1; i < values.size(); ++i) {
            if (values[i - 1] > values[i]) {
                throw std::invalid_argument("EliasFano values not sorted");
            }
        }
        size_ = values.size();
        universe_ = values.empty() ? 0 : values.back();
        low_bits_ = 0;
        if (size_ != 0 && universe_ / size_ > 1) {
            low_bits_ = static_cast<int>(
                std::bit_width(universe_ / size_) - 1
            );
        }
        const std::size_t low_total =
            size_ * static_cast<std::size_t>(low_bits_);
        lows_.assign((low_total + 63) / 64 + 1, 0);
        const std::uint64_t low_mask = low_bits_ == 0
            ? 0 : (std::uint64_t{1} << low_bits_) - 1;
        if (low_bits_ != 0) {
            for (std::size_t i = 0; i < size_; ++i) {
                const std::size_t bit =
                    i * static_cast<std::size_t>(low_bits_);
                lows_[bit / 64] |= (values[i] & low_mask) << (bit % 64);
                if (bit % 64 + static_cast<std::size_t>(low_bits_) > 64) {
                    lows_[bit / 64 + 1] |=
                        (values[i] & low_mask) >> (64 - bit % 64);
                }
            }
        }
        const std::size_t high_length = size_ == 0 ? 1
            : static_cast<std::size_t>(universe_ >> low_bits_) + size_ + 1;
        high_bits_.assign((high_length + 63) / 64, 0);
        select_samples_.resize((size_ + SAMPLE - 1) / SAMPLE);
        select_long_positions_.clear();
        std::size_t word_index = 0;
        std::uint64_t word = 0;
        for (std::size_t i = 0; i < size_; ++i) {
            const std::size_t position =
                static_cast<std::size_t>(values[i] >> low_bits_) + i;
            if (position / 64 != word_index) {
                high_bits_[word_index] = word;
                word_index = position / 64;
                word = 0;
            }
            word |= std::uint64_t{1} << (position % 64);
            if (i % SAMPLE == 0) select_samples_[i / SAMPLE] = position;
        }
        high_bits_[word_index] = word;
        select_long_offsets_.assign(select_samples_.size(), NO_LONG_BLOCK);
        for (std::size_t block = 0; block < select_samples_.size(); ++block) {
            const std::size_t first = block * SAMPLE;
            const std::size_t last =
                std::min(size_, first + SAMPLE) - 1;
            const std::size_t last_position =
                static_cast<std::size_t>(values[last] >> low_bits_) + last;
            if (last_position - select_samples_[block]
                <= MAX_SHORT_SPAN_BITS) {
                continue;
            }
            select_long_offsets_[block] = select_long_positions_.size();
            for (std::size_t i = first; i <= last; ++i) {
                select_long_positions_.push_back(
                    static_cast<std::size_t>(values[i] >> low_bits_) + i
                );
            }
        }
    }
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }
    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] std::uint64_t select(std::size_t index) const {
        if (index >= size_) throw std::out_of_range("EliasFano::select");
        const std::uint64_t high =
            static_cast<std::uint64_t>(select_high(index) - index);
        return (high << low_bits_) | low_at(index);
    }
    [[nodiscard]] std::size_t lower_bound(std::uint64_t value) const {
        if (value == 0) return 0;
        if (value > universe_) return size_;
        const auto high = static_cast<std::size_t>(value >> low_bits_);
        const auto low = value & ((std::uint64_t{1} << low_bits_) - 1);

        // Find the first sample at least as large as the query.
        std::size_t left = 0, right = select_samples_.size();
        while (left < right) {
            const auto mid = (left + right) / 2;
            const auto part = select_samples_[mid] - mid * SAMPLE;
            if (part < high || (part == high && low_at(mid * SAMPLE) < low)) {
                left = mid + 1;
            } else {
                right = mid;
            }
        }
        if (left == 0) return 0;
        const auto block = left - 1;
        right = std::min(size_, left * SAMPLE);
        left = block * SAMPLE;
        auto pos = select_samples_[block];
        if (select_long_offsets_[block] != NO_LONG_BLOCK) {
            // Avoid scanning a long run of zeros in a sparse block.
            while (left < right) {
                const auto mid = (left + right) / 2;
                if (select(mid) < value) left = mid + 1;
                else right = mid;
            }
            return left;
        }
        // Each zero separates consecutive high parts. After skipping gap
        // separators, pos - high counts the preceding ones.
        const auto gap = high - (pos - left);
        if (gap != 0) {
            pos = select_from<false>(pos, gap - 1, right + high) + 1;
        }
        left = pos - high;
        if (low == 0 || left == right) return left;

        // Only the consecutive ones in this bucket share the query's high part.
        std::size_t end = left;
        while (end < right) {
            const auto word = high_bits_[pos / 64] >> (pos % 64);
            const auto run = static_cast<std::size_t>(std::countr_one(word));
            end += run;
            pos += run;
            if (run == 0 || pos % 64 != 0) break;
        }
        right = std::min(right, end);
        while (left < right) {
            const auto mid = (left + right) / 2;
            if (low_at(mid) < low) left = mid + 1;
            else right = mid;
        }
        return left;
    }
    [[nodiscard]] std::size_t rank(std::uint64_t value) const {
        if (value == UINT64_MAX) return size_;
        return lower_bound(value + 1);
    }
    [[nodiscard]] std::uint64_t universe() const noexcept { return universe_; }
};

#endif  // CPPLIB_SRC_STRUCTURE_COMPRESSED_ELIAS_FANO_HPP_INCLUDED
