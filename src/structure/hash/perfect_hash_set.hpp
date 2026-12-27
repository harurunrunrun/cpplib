#ifndef CPPLIB_SRC_STRUCTURE_HASH_PERFECT_HASH_SET_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_HASH_PERFECT_HASH_SET_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <numeric>
#include <optional>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

template<class Key, class Hash = std::hash<Key>,
         class Equal = std::equal_to<Key>>
class PerfectHashSet {
    struct MultiplyShift {
        std::uint64_t multiplier = 1;
        std::uint64_t addend = 0;
    };
    struct Bucket {
        // Without a second-level table, addend is zero for an empty bucket.
        // Otherwise it is a one-based singleton index and multiplier is its hash.
        MultiplyShift family;
        std::vector<std::optional<Key>> slots;
    };

    std::vector<Bucket> buckets_;
    std::vector<Key> singletons_;
    std::size_t size_ = 0;
    MultiplyShift first_family_;
    std::uint64_t random_state_ = 0;
    Hash hash_;
    Equal equal_;

    static std::uint64_t mix(std::uint64_t value) noexcept {
        value ^= value >> 30;
        value *= 0xbf58476d1ce4e5b9ULL;
        value ^= value >> 27;
        value *= 0x94d049bb133111ebULL;
        return value ^ (value >> 31);
    }

    void reseed() {
        std::random_device device;
        std::uint64_t seed = static_cast<std::uint64_t>(device());
        seed ^= static_cast<std::uint64_t>(device()) << 32;
        random_state_ = mix(seed);
    }

    [[nodiscard]] std::uint64_t random_word() noexcept {
        random_state_ += 0x9e3779b97f4a7c15ULL;
        return mix(random_state_);
    }

    [[nodiscard]] MultiplyShift random_family() noexcept {
        return {random_word() | 1ULL, random_word()};
    }

    [[nodiscard]] static std::size_t next_power_of_two(
        std::size_t value
    ) {
        if (value <= 1) return 1;
        constexpr int digits = std::numeric_limits<std::size_t>::digits;
        const std::size_t highest = std::size_t{1} << (digits - 1);
        if (value > highest) {
            throw std::length_error("PerfectHashSet is too large");
        }
        return std::size_t{1} << std::bit_width(value - 1);
    }

    [[nodiscard]] static std::size_t index_with(
        std::uint64_t base_hash,
        const MultiplyShift& family,
        std::size_t table_size
    ) noexcept {
        if (table_size == 1) return 0;
        const int bits = static_cast<int>(std::bit_width(table_size) - 1);
        const std::uint64_t permuted =
            family.multiplier * base_hash + family.addend;
        return static_cast<std::size_t>(permuted >> (64 - bits));
    }

    [[nodiscard]] std::uint64_t base_hash(const Key& key) const {
        return static_cast<std::uint64_t>(hash_(key));
    }

    void make_unique(
        const std::vector<Key>& input,
        std::vector<Key>& keys,
        std::vector<std::uint64_t>& hashes
    ) {
        if (input.empty()) return;
        const std::size_t table_size = next_power_of_two(input.size());
        const MultiplyShift family = random_family();
        constexpr std::size_t none =
            std::numeric_limits<std::size_t>::max();
        std::vector<std::size_t> group_first(table_size, none);
        std::vector<std::size_t> next;
        keys.reserve(input.size());
        hashes.reserve(input.size());
        next.reserve(input.size());
        for (const Key& key : input) {
            const std::uint64_t hash_value = base_hash(key);
            const std::size_t group = index_with(
                hash_value, family, table_size
            );
            bool duplicate = false;
            for (std::size_t index = group_first[group];
                 index != none; index = next[index]) {
                if (hashes[index] != hash_value) continue;
                if (!equal_(keys[index], key)) {
                    throw std::invalid_argument(
                        "PerfectHashSet requires a separating base Hash"
                    );
                }
                duplicate = true;
                break;
            }
            if (!duplicate) {
                const std::size_t index = keys.size();
                keys.push_back(key);
                hashes.push_back(hash_value);
                next.push_back(group_first[group]);
                group_first[group] = index;
            }
        }
    }

    [[nodiscard]] std::size_t second_level_size(
        std::size_t bucket_size
    ) const {
        if (bucket_size <= 1) return 1;
        constexpr std::size_t maximum =
            std::numeric_limits<std::size_t>::max();
        if (bucket_size > maximum / bucket_size) {
            throw std::length_error("PerfectHashSet bucket is too large");
        }
        const std::size_t square = bucket_size * bucket_size;
        if (square > maximum / 4) {
            throw std::length_error("PerfectHashSet bucket is too large");
        }
        return next_power_of_two(4 * square);
    }

public:
    PerfectHashSet() = default;
    explicit PerfectHashSet(const std::vector<Key>& keys) { build(keys); }

    void build(const std::vector<Key>& input) {
        reseed();
        std::vector<Key> keys;
        std::vector<std::uint64_t> hashes;
        make_unique(input, keys, hashes);
        const std::size_t new_size = keys.size();
        if (new_size == 0) {
            buckets_.clear();
            singletons_.clear();
            size_ = 0;
            return;
        }

        const std::size_t first_size = next_power_of_two(new_size);
        std::vector<std::size_t> group_offsets(first_size + 1);
        std::vector<std::size_t> group_indices(new_size);
        MultiplyShift first_family;
        std::size_t singleton_count;
        constexpr std::size_t maximum =
            std::numeric_limits<std::size_t>::max();
        const std::size_t square_limit =
            new_size > maximum / 8 ? maximum : 8 * new_size;
        while (true) {
            const MultiplyShift candidate_family = random_family();
            std::fill(group_offsets.begin(), group_offsets.end(), 0);
            for (std::size_t index = 0; index < new_size; ++index) {
                ++group_offsets[index_with(
                    hashes[index], candidate_family, first_size
                ) + 1];
            }
            singleton_count = 0;
            std::size_t square_sum = 0;
            bool excessive = false;
            for (std::size_t i = 1; i <= first_size; ++i) {
                const std::size_t count = group_offsets[i];
                if (count == 0) continue;
                singleton_count += count == 1;
                if (count > maximum / count) {
                    excessive = true;
                    break;
                }
                const std::size_t square = count * count;
                if (square > square_limit
                    || square_sum > square_limit - square) {
                    excessive = true;
                    break;
                }
                square_sum += square;
            }
            if (!excessive && square_sum <= square_limit) {
                first_family = candidate_family;
                std::partial_sum(
                    group_offsets.begin(), group_offsets.end(),
                    group_offsets.begin()
                );
                for (std::size_t index = 0; index < new_size; ++index) {
                    const std::size_t group = index_with(
                        hashes[index], candidate_family, first_size
                    );
                    group_indices[group_offsets[group]++] = index;
                }
                std::move_backward(
                    group_offsets.begin(), group_offsets.end() - 1,
                    group_offsets.end()
                );
                group_offsets.front() = 0;
                break;
            }
        }

        std::vector<Bucket> new_buckets(first_size);
        std::vector<Key> singletons;
        singletons.reserve(singleton_count);
        for (std::size_t i = 0; i < first_size; ++i) {
            const std::size_t group_begin = group_offsets[i];
            const std::size_t group_end = group_offsets[i + 1];
            const std::size_t group_size = group_end - group_begin;
            if (group_size == 0) continue;
            Bucket& bucket = new_buckets[i];
            if (group_size == 1) {
                const auto index = group_indices[group_begin];
                auto&& key = keys[index];
                singletons.push_back(std::move_if_noexcept(key));
                bucket.family = {hashes[index], singletons.size()};
                continue;
            }
            const std::size_t table_size =
                second_level_size(group_size);
            while (true) {
                bucket.family = random_family();
                bucket.slots.assign(table_size, std::nullopt);
                bool collision = false;
                for (std::size_t position = group_begin;
                     position < group_end; ++position) {
                    const std::size_t key_index = group_indices[position];
                    const std::size_t slot = index_with(
                        hashes[key_index], bucket.family, table_size
                    );
                    if (bucket.slots[slot].has_value()) {
                        collision = true;
                        break;
                    }
                    bucket.slots[slot] = keys[key_index];
                }
                if (!collision) break;
            }
        }
        buckets_ = std::move(new_buckets);
        singletons_ = std::move(singletons);
        first_family_ = first_family;
        size_ = new_size;
    }

    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }
    [[nodiscard]] std::size_t size() const noexcept { return size_; }

    [[nodiscard]] bool contains(const Key& key) const {
        if (size_ == 0) return false;
        const std::uint64_t hash_value = base_hash(key);
        const Bucket& bucket = buckets_[
            index_with(hash_value, first_family_, buckets_.size())
        ];
        if (bucket.slots.empty()) {
            const auto [stored_hash, index] = bucket.family;
            return index != 0 && stored_hash == hash_value
                && equal_(singletons_[index - 1], key);
        }
        const auto& slot = bucket.slots[
            index_with(hash_value, bucket.family, bucket.slots.size())
        ];
        return slot.has_value() && equal_(*slot, key);
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_HASH_PERFECT_HASH_SET_HPP_INCLUDED
