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
    void pull() {
        int index = 1;
        while (buckets_[index].empty()) ++index;
        auto& source = buckets_[index];
        const Key first = source.front().first;
        const auto different = std::find_if(source.begin() + 1, source.end(),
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
        auto entries = std::move(source);
        source.clear();
        for (auto& entry : entries) {
            buckets_[bucket_index(entry.first, last_)].push_back(
                std::move(entry)
            );
        }
        if (entries.capacity() <= retained_capacity) {
            entries.clear();
            source.swap(entries);
        }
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
        if (buckets_[0].empty()) pull();
        return buckets_[0].back();
    }
    std::pair<Key, Value> pop() {
        if (empty()) throw std::out_of_range("RadixHeap::pop on empty heap");
        if (buckets_[0].empty()) pull();
        auto result = std::move(buckets_[0].back());
        buckets_[0].pop_back();
        --size_;
        return result;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_HEAP_PRIORITY_QUEUE_RADIX_HEAP_HPP_INCLUDED
