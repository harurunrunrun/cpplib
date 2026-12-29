#ifndef CPPLIB_SRC_STRUCTURE_HEAP_PRIORITY_QUEUE_RADIX_HEAP_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_HEAP_PRIORITY_QUEUE_RADIX_HEAP_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

template<class Key, class Value>
class RadixHeap {
    static_assert(std::is_unsigned_v<Key>);
    static constexpr int BITS = std::numeric_limits<Key>::digits;
    using Entry = std::pair<Key, Value>;
    static constexpr std::size_t retained_capacity = 4096 / sizeof(Entry);
    std::array<std::vector<Entry>, BITS + 1> buckets_;
    Key last_ = 0;
    std::size_t size_ = 0;

    static int bucket_index(Key key, Key last) {
        return std::bit_width(static_cast<Key>(key ^ last));
    }
    std::vector<Entry>& first_bucket() {
        int index = 1;
        while (buckets_[index].empty()) ++index;
        return buckets_[index];
    }
    void pull(std::vector<Entry>& source) {
        const Key first = source.front().first;
        // In bucket 1, every key differs from last_ only in the lowest bit.
        const auto different = &source == &buckets_[1] ? source.end() :
            std::find_if(source.begin() + 1, source.end(),
                [first](const Entry& entry) { return entry.first != first; });
        if (different == source.end()) {
            last_ = first;
            buckets_[0].swap(source);
            // Limit how much memory an emptied bucket retains.
            if (source.capacity() > retained_capacity) std::vector<Entry>().swap(source);
            return;
        }

        Key next = first;
        for (auto it = different; it != source.end(); ++it) next = std::min(next, it->first);
        last_ = next;
        // Every key shares the highest differing bit with next, so all
        // destinations have smaller indices and cannot invalidate source.
        for (auto& entry : source) {
            buckets_[bucket_index(entry.first, next)].push_back(std::move(entry));
        }
        if (source.capacity() > retained_capacity) std::vector<Entry>().swap(source);
        else source.clear();
    }

    Entry take_back(std::vector<Entry>& bucket) {
        auto result = std::move(bucket.back());
        bucket.pop_back();
        --size_;
        return result;
    }

public:
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }
    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] Key last_popped_key() const noexcept { return last_; }
    [[nodiscard]] bool has_current_key() const noexcept { return !buckets_[0].empty(); }
    void push(Key key, const Value& value) {
        if (key < last_) throw std::invalid_argument("RadixHeap key decreased");
        buckets_[bucket_index(key, last_)].emplace_back(key, value);
        ++size_;
    }
    void push(Key key, Value&& value) {
        if (key < last_) throw std::invalid_argument("RadixHeap key decreased");
        buckets_[bucket_index(key, last_)].emplace_back(key, std::move(value));
        ++size_;
    }
    const std::pair<Key, Value>& top() {
        if (empty()) throw std::out_of_range("RadixHeap::top on empty heap");
        if (buckets_[0].empty()) pull(first_bucket());
        return buckets_[0].back();
    }
    std::pair<Key, Value> pop() {
        if (empty()) throw std::out_of_range("RadixHeap::pop on empty heap");
        if (buckets_[0].empty()) {
            auto& source = first_bucket();
            if (retained_capacity != 0 && std::is_nothrow_move_constructible_v<Entry> &&
                source.size() == 1) {
                last_ = source.back().first;
                return take_back(source);
            }
            pull(source);
        }
        return take_back(buckets_[0]);
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_HEAP_PRIORITY_QUEUE_RADIX_HEAP_HPP_INCLUDED
