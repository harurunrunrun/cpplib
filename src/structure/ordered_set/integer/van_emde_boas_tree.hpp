#ifndef CPPLIB_SRC_STRUCTURE_ORDERED_SET_INTEGER_VAN_EMDE_BOAS_TREE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_ORDERED_SET_INTEGER_VAN_EMDE_BOAS_TREE_HPP_INCLUDED

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <unordered_map>
#include <utility>

template<int BITS>
class VanEmdeBoasTree {
    static_assert(1 <= BITS && BITS <= 63);
    // Up to six key bits fit in one word. A leaf needs no child map or
    // cached extrema, and can be stored directly in its parent's map.
    class Leaf {
        std::uint64_t mask_ = 0;

    public:
        Leaf() = default;
        Leaf(const Leaf&) = delete;
        Leaf& operator=(const Leaf&) = delete;
        Leaf(Leaf&&) = default;
        Leaf& operator=(Leaf&&) = default;

        [[nodiscard]] bool empty() const noexcept { return mask_ == 0; }
        [[nodiscard]] std::uint64_t minimum() const {
            return static_cast<std::uint64_t>(__builtin_ctzll(mask_));
        }
        [[nodiscard]] std::uint64_t maximum() const {
            return 63U - static_cast<std::uint64_t>(__builtin_clzll(mask_));
        }
        [[nodiscard]] bool contains(std::uint64_t value) const {
            return (mask_ >> value) & 1U;
        }
        void insert(std::uint64_t value) {
            mask_ |= std::uint64_t{1} << value;
        }
        void erase(std::uint64_t value) {
            mask_ &= ~(std::uint64_t{1} << value);
        }
        [[nodiscard]] std::optional<std::uint64_t> successor(
            std::uint64_t value
        ) const {
            // Shift by at most 63 even when the query is the last key.
            const auto above = mask_ & (~std::uint64_t{1} << value);
            if (!above) return std::nullopt;
            return static_cast<std::uint64_t>(__builtin_ctzll(above));
        }
        [[nodiscard]] std::optional<std::uint64_t> predecessor(
            std::uint64_t value
        ) const {
            const auto below = mask_ & ((std::uint64_t{1} << value) - 1);
            if (!below) return std::nullopt;
            return 63U - static_cast<std::uint64_t>(__builtin_clzll(below));
        }
    };

    template<int Bits>
    class Node;
    template<int Bits>
    using Subtree = std::conditional_t<(Bits <= 6), Leaf, Node<Bits>>;

    template<int Bits>
    class Node {
        static constexpr int low_bits_ = Bits / 2;
        using Summary = Subtree<Bits - low_bits_>;
        using Cluster = Subtree<low_bits_>;
        std::uint64_t minimum_ = 0;
        std::uint64_t maximum_ = 0;
        bool empty_ = true;
        std::unique_ptr<Summary> summary_;
        std::unordered_map<std::uint64_t, Cluster> clusters_;

        [[nodiscard]] std::uint64_t high(std::uint64_t value) const {
            return value >> low_bits_;
        }
        [[nodiscard]] std::uint64_t low(std::uint64_t value) const {
            return value & ((std::uint64_t{1} << low_bits_) - 1);
        }
        [[nodiscard]] std::uint64_t combine(
            std::uint64_t high_part, std::uint64_t low_part
        ) const {
            return (high_part << low_bits_) | low_part;
        }

    public:
        [[nodiscard]] bool empty() const noexcept { return empty_; }
        [[nodiscard]] std::uint64_t minimum() const { return minimum_; }
        [[nodiscard]] std::uint64_t maximum() const { return maximum_; }

        [[nodiscard]] bool contains(std::uint64_t value) const {
            if (empty_) return false;
            if (value == minimum_ || value == maximum_) return true;
            const auto iterator = clusters_.find(high(value));
            return iterator != clusters_.end()
                && iterator->second.contains(low(value));
        }

        // Callers insert only missing keys and erase only present keys.
        void insert(std::uint64_t value) {
            if (empty_) {
                minimum_ = maximum_ = value;
                empty_ = false;
                return;
            }
            if (value < minimum_) std::swap(value, minimum_);
            const std::uint64_t cluster_index = high(value);
            const std::uint64_t offset = low(value);
            auto [iterator, created] = clusters_.try_emplace(cluster_index);
            if (created) {
                if (!summary_) summary_ = std::make_unique<Summary>();
                summary_->insert(cluster_index);
            }
            iterator->second.insert(offset);
            if (value > maximum_) maximum_ = value;
        }

        void erase(std::uint64_t value) {
            if (minimum_ == maximum_) {
                empty_ = true;
                return;
            }
            // The minimum is stored outside the clusters. Promote the next key
            // and remove it using the same cluster lookup.
            const bool promote = value == minimum_;
            const auto cluster_index = promote ? summary_->minimum() : high(value);
            auto iterator = clusters_.find(cluster_index);
            if (promote) {
                value = combine(cluster_index, iterator->second.minimum());
                minimum_ = value;
            }
            iterator->second.erase(low(value));
            if (iterator->second.empty()) {
                summary_->erase(cluster_index);
                clusters_.erase(iterator);
                if (summary_->empty()) {
                    summary_.reset();
                    maximum_ = minimum_;
                } else if (value == maximum_) {
                    const std::uint64_t last_cluster = summary_->maximum();
                    maximum_ = combine(
                        last_cluster, clusters_.at(last_cluster).maximum()
                    );
                }
            } else if (value == maximum_) {
                maximum_ = combine(
                    cluster_index, iterator->second.maximum()
                );
            }
        }

        [[nodiscard]] std::optional<std::uint64_t> successor(
            std::uint64_t value
        ) const {
            if (empty_ || value >= maximum_) return std::nullopt;
            if (value < minimum_) return minimum_;
            const std::uint64_t cluster_index = high(value);
            const std::uint64_t offset = low(value);
            const auto iterator = clusters_.find(cluster_index);
            if (iterator != clusters_.end()
                && offset < iterator->second.maximum()) {
                return combine(
                    cluster_index,
                    *iterator->second.successor(offset)
                );
            }
            const auto next_cluster = summary_
                ? summary_->successor(cluster_index) : std::nullopt;
            if (!next_cluster) return std::nullopt;
            return combine(
                *next_cluster, clusters_.at(*next_cluster).minimum()
            );
        }

        [[nodiscard]] std::optional<std::uint64_t> predecessor(
            std::uint64_t value
        ) const {
            if (empty_ || value <= minimum_) return std::nullopt;
            if (value > maximum_) return maximum_;
            const std::uint64_t cluster_index = high(value);
            const std::uint64_t offset = low(value);
            const auto iterator = clusters_.find(cluster_index);
            if (iterator != clusters_.end()
                && offset > iterator->second.minimum()) {
                return combine(
                    cluster_index,
                    *iterator->second.predecessor(offset)
                );
            }
            const auto previous_cluster = summary_
                ? summary_->predecessor(cluster_index) : std::nullopt;
            if (!previous_cluster) return minimum_;
            return combine(
                *previous_cluster, clusters_.at(*previous_cluster).maximum()
            );
        }
    };

    Subtree<BITS> root_;
    std::size_t size_ = 0;
    static constexpr std::uint64_t LIMIT =
        std::uint64_t{1} << BITS;

    static void check_key(std::uint64_t key) {
        if (key >= LIMIT) {
            throw std::out_of_range("VanEmdeBoasTree key outside universe");
        }
    }

public:
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }
    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] bool contains(std::uint64_t key) const {
        check_key(key);
        return root_.contains(key);
    }
    bool insert(std::uint64_t key) {
        check_key(key);
        if (root_.contains(key)) return false;
        root_.insert(key);
        ++size_;
        return true;
    }
    bool erase(std::uint64_t key) {
        check_key(key);
        if (!root_.contains(key)) return false;
        root_.erase(key);
        --size_;
        return true;
    }
    [[nodiscard]] std::uint64_t minimum() const {
        if (empty()) throw std::out_of_range("VanEmdeBoasTree::minimum");
        return root_.minimum();
    }
    [[nodiscard]] std::uint64_t maximum() const {
        if (empty()) throw std::out_of_range("VanEmdeBoasTree::maximum");
        return root_.maximum();
    }
    [[nodiscard]] std::optional<std::uint64_t> successor(
        std::uint64_t key
    ) const {
        check_key(key);
        return root_.successor(key);
    }
    [[nodiscard]] std::optional<std::uint64_t> predecessor(
        std::uint64_t key
    ) const {
        check_key(key);
        return root_.predecessor(key);
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_ORDERED_SET_INTEGER_VAN_EMDE_BOAS_TREE_HPP_INCLUDED
