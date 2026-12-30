#ifndef CPPLIB_SRC_STRUCTURE_ORDERED_SET_INTEGER_DETAIL_Y_FAST_TRIE_IMPLEMENTATION_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_ORDERED_SET_INTEGER_DETAIL_Y_FAST_TRIE_IMPLEMENTATION_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <set>
#include <unordered_map>
#include <utility>

#include "../x_fast_trie.hpp"

template<class UInt, int BITS>
class YFastTrieImplementation {
    static constexpr std::size_t TARGET =
        static_cast<std::size_t>(std::max(BITS, 2));
    XFastTrie<UInt, BITS> representatives_;
    std::unordered_map<UInt, std::set<UInt>> buckets_;
    std::size_t size_ = 0;

    [[nodiscard]] UInt bucket_for(UInt key) const {
        const auto lower = representatives_.lower_bound(key);
        return lower ? *lower : representatives_.maximum();
    }
    void add_bucket(std::set<UInt> values) {
        const UInt representative = *values.rbegin();
        representatives_.insert(representative);
        buckets_.emplace(representative, std::move(values));
    }
    void split_bucket(UInt representative) {
        // The right half keeps its maximum, so its representative stays put.
        auto& right = buckets_.at(representative);
        const std::size_t middle = right.size() / 2;
        std::set<UInt> left;
        for (std::size_t i = 0; i < middle; ++i) {
            left.insert(left.end(), right.extract(right.begin()));
        }
        add_bucket(std::move(left));
    }
    void rebalance_small(UInt representative) {
        if (buckets_.size() <= 1
            || buckets_.at(representative).size() >= TARGET / 2) return;
        auto neighbor = representatives_.successor(representative);
        if (!neighbor) neighbor = representatives_.predecessor(representative);
        if (!neighbor) return;
        const UInt left = std::min(representative, *neighbor);
        const UInt right = std::max(representative, *neighbor);
        auto& values = buckets_.at(right);
        values.merge(buckets_.at(left));
        buckets_.erase(left);
        representatives_.erase(left);
        if (values.size() > 2 * TARGET) split_bucket(right);
    }

public:
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }
    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] bool contains(UInt key) const {
        (void)representatives_.contains(key);
        return !empty() && buckets_.at(bucket_for(key)).contains(key);
    }
    bool insert(UInt key) {
        const auto lower = representatives_.lower_bound(key);
        if (empty()) {
            add_bucket(std::set<UInt>{key});
            size_ = 1;
            return true;
        }
        if (lower && *lower == key) return false;
        UInt representative = lower ? *lower : representatives_.maximum();
        auto& bucket = buckets_.at(representative);
        if (!bucket.insert(key).second) return false;
        const bool split = bucket.size() > 2 * TARGET;
        ++size_;
        if (key > representative) {
            auto handle = buckets_.extract(representative);
            representatives_.erase(representative);
            representative = key;
            representatives_.insert(representative);
            handle.key() = representative;
            buckets_.insert(std::move(handle));
        }
        if (split) split_bucket(representative);
        return true;
    }
    bool erase(UInt key) {
        const auto lower = representatives_.lower_bound(key);
        if (!lower) return false;
        UInt representative = *lower;
        auto& bucket = buckets_.at(representative);
        if (bucket.erase(key) == 0) return false;
        --size_;
        if (bucket.empty()) {
            buckets_.erase(representative);
            representatives_.erase(representative);
            return true;
        }
        if (key == representative) {
            auto handle = buckets_.extract(representative);
            representatives_.erase(representative);
            representative = *handle.mapped().rbegin();
            representatives_.insert(representative);
            handle.key() = representative;
            buckets_.insert(std::move(handle));
        }
        rebalance_small(representative);
        return true;
    }
    [[nodiscard]] UInt minimum() const {
        const UInt representative = representatives_.minimum();
        return *buckets_.at(representative).begin();
    }
    [[nodiscard]] UInt maximum() const { return representatives_.maximum(); }
    [[nodiscard]] std::optional<UInt> lower_bound(UInt key) const {
        (void)representatives_.contains(key);
        if (empty()) return std::nullopt;
        const UInt representative = bucket_for(key);
        const auto& bucket = buckets_.at(representative);
        const auto iterator = bucket.lower_bound(key);
        if (iterator != bucket.end()) return *iterator;
        const auto next = representatives_.successor(representative);
        return next
            ? std::optional<UInt>(*buckets_.at(*next).begin())
            : std::nullopt;
    }
    [[nodiscard]] std::optional<UInt> predecessor(UInt key) const {
        (void)representatives_.contains(key);
        if (empty()) return std::nullopt;
        const UInt representative = bucket_for(key);
        const auto& bucket = buckets_.at(representative);
        auto iterator = bucket.lower_bound(key);
        if (iterator != bucket.begin()) return *--iterator;
        const auto previous = representatives_.predecessor(representative);
        return previous ? std::optional<UInt>(*previous) : std::nullopt;
    }
    [[nodiscard]] std::optional<UInt> successor(UInt key) const {
        (void)representatives_.contains(key);
        if (empty()) return std::nullopt;
        const UInt representative = bucket_for(key);
        const auto& bucket = buckets_.at(representative);
        const auto iterator = bucket.upper_bound(key);
        if (iterator != bucket.end()) return *iterator;
        const auto next = representatives_.successor(representative);
        return next
            ? std::optional<UInt>(*buckets_.at(*next).begin())
            : std::nullopt;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_ORDERED_SET_INTEGER_DETAIL_Y_FAST_TRIE_IMPLEMENTATION_HPP_INCLUDED
