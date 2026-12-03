#ifndef CPPLIB_SRC_STRUCTURE_HASH_ASSOCIATIVE_ARRAY_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_HASH_ASSOCIATIVE_ARRAY_HPP_INCLUDED

#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include "../array/static_or_vector.hpp"

namespace associative_array_detail{

template<int Capacity, class Derived, bool Dynamic = (Capacity < 0)>
struct CapacityReport{
    static constexpr std::size_t capacity() noexcept{return Derived::CAPACITY;}
};

template<int Capacity, class Derived>
struct CapacityReport<Capacity, Derived, true>{
    std::size_t capacity() const noexcept{
        return static_cast<const Derived*>(this)->table_storage_capacity();
    }
};

} // namespace associative_array_detail

template<
    class Key,
    class T,
    int MAX_SIZE = -1,
    class Hash = std::hash<Key>,
    class KeyEqual = std::equal_to<Key>
>
class AssociativeArray : public associative_array_detail::CapacityReport<
    MAX_SIZE, AssociativeArray<Key, T, MAX_SIZE, Hash, KeyEqual>>{
    friend struct associative_array_detail::CapacityReport<MAX_SIZE, AssociativeArray>;
    static_assert(MAX_SIZE == -1 || MAX_SIZE > 0);

    static constexpr std::size_t table_capacity(){
        std::size_t capacity = 1;
        const std::size_t required = MAX_SIZE < 0 ? 16 : static_cast<std::size_t>(MAX_SIZE) * 2;
        while(capacity < required) capacity <<= 1;
        return capacity;
    }

    static constexpr std::size_t CAPACITY = table_capacity();
    static constexpr std::size_t MASK = CAPACITY - 1;

    struct Entry{
        Key key;
        T value;
    };

    struct Slot{
        static constexpr bool inline_entry = std::is_trivially_copyable_v<Entry> &&
            std::is_trivially_default_constructible_v<Entry> &&
            std::is_trivially_move_assignable_v<Entry>;

        std::conditional_t<inline_entry, Entry, std::optional<Entry>> storage{};
        // Zero marks an empty slot. Occupied slots store probe distance plus one.
        std::uint32_t distance = 0;

        Entry& entry(){
            if constexpr(inline_entry) return storage;
            else return *storage;
        }
        const Entry& entry() const{
            if constexpr(inline_entry) return storage;
            else return *storage;
        }
        void emplace(Entry&& item, std::uint32_t probe_distance){
            if constexpr(inline_entry) storage = std::move(item);
            else storage.emplace(std::move(item));
            distance = probe_distance;
        }
        void clear(){
            if constexpr(!inline_entry) storage.reset();
            distance = 0;
        }
    };

    struct Position{
        std::size_t index;
        std::uint32_t distance;
        bool found;
    };

    struct State{
        cpplib_detail::StaticOrVector<Slot, (MAX_SIZE < 0 ? -1 : CAPACITY)> slots;
        State(){if constexpr(MAX_SIZE < 0) slots.resize(16);}
    };

    int size_ = 0;
    std::uint64_t seed_;
    Hash hash_;
    KeyEqual equal_;
    std::unique_ptr<State> state_;

    std::size_t table_storage_capacity() const noexcept{
        if constexpr(MAX_SIZE < 0) return state_->slots.size();
        else return CAPACITY;
    }

    void rehash(std::size_t capacity){
        if constexpr(MAX_SIZE < 0){
            decltype(state_->slots) replacement(capacity);
            auto previous = std::move(state_->slots);
            state_->slots = std::move(replacement);
            size_ = 0;
            for(auto& slot: previous){
                if(slot.distance != 0){
                    const auto index = hash_key(slot.entry().key) & (capacity - 1);
                    place_entry(index, 1, std::move(slot.entry()));
                }
            }
        }
    }

    static std::uint64_t mix(std::uint64_t value){
        value += 0x9e3779b97f4a7c15ULL;
        value = (value ^ (value >> 30)) * 0xbf58476d1ce4e5b9ULL;
        value = (value ^ (value >> 27)) * 0x94d049bb133111ebULL;
        return value ^ (value >> 31);
    }

    std::size_t hash_key(const Key& key) const{
        return static_cast<std::size_t>(
            mix(static_cast<std::uint64_t>(hash_(key)) + seed_)
        );
    }

    Position probe(const Key& key, std::size_t hash) const{
        const std::size_t mask = table_storage_capacity() - 1;
        std::size_t index = hash & mask;
        std::uint32_t distance = 1;
        while(true){
            const Slot& slot = state_->slots[index];
            if(slot.distance < distance) return {index, distance, false};
            if(equal_(slot.entry().key, key)) return {index, distance, true};
            index = (index + 1) & mask;
            ++distance;
        }
    }

    T& place_entry(std::size_t index, std::uint32_t distance, Entry&& incoming){
        const std::size_t mask = table_storage_capacity() - 1;
        // The first swap places the new entry. Later swaps only move displaced entries.
        Slot* placed = nullptr;
        while(true){
            Slot& slot = state_->slots[index];
            if(slot.distance == 0){
                slot.emplace(std::move(incoming), distance);
                ++size_;
                return (placed ? placed : &slot)->entry().value;
            }
            if(slot.distance < distance){
                std::swap(slot.entry(), incoming);
                std::swap(slot.distance, distance);
                if(placed == nullptr) placed = &slot;
            }
            index = (index + 1) & mask;
            ++distance;
        }
    }

    T& insert_new(Position position, std::size_t hash, Entry incoming){
        if constexpr(MAX_SIZE < 0){
            cpplib_detail::checked_int_size(static_cast<std::size_t>(size_) + 1);
            if((static_cast<std::size_t>(size_) + 1) * 2 > table_storage_capacity()){
                rehash(table_storage_capacity() * 2);
                position.index = hash & (table_storage_capacity() - 1);
                position.distance = 1;
            }
        }
        if(size_ == MAX_SIZE)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: capacity exceeded (AssociativeArray)."
            );
        }
        return place_entry(position.index, position.distance, std::move(incoming));
    }

    template<class K>
    T& get_or_insert(K&& key){
        const auto hash = hash_key(key);
        const auto position = probe(key, hash);
        if(position.found) return state_->slots[position.index].entry().value;
        return insert_new(position, hash, {std::forward<K>(key), T()});
    }

public:
    explicit AssociativeArray(
        std::uint64_t seed = 0x243f6a8885a308d3ULL,
        Hash hash = Hash(),
        KeyEqual equal = KeyEqual()
    ):
        seed_(seed),
        hash_(std::move(hash)),
        equal_(std::move(equal)),
        state_(std::make_unique<State>()){}

    AssociativeArray(const AssociativeArray&) = delete;
    AssociativeArray& operator=(const AssociativeArray&) = delete;
    AssociativeArray(AssociativeArray&&) noexcept = default;
    AssociativeArray& operator=(AssociativeArray&&) noexcept = default;

    int size() const noexcept{ return size_; }
    bool empty() const noexcept{ return size_ == 0; }
    static constexpr int max_size() noexcept{ return MAX_SIZE < 0 ? std::numeric_limits<int>::max() : MAX_SIZE; }

    T* find(const Key& key){
        const auto position = probe(key, hash_key(key));
        return position.found ? &state_->slots[position.index].entry().value : nullptr;
    }

    const T* find(const Key& key) const{
        const auto position = probe(key, hash_key(key));
        return position.found ? &state_->slots[position.index].entry().value : nullptr;
    }

    bool contains(const Key& key) const{ return find(key) != nullptr; }

    T& at(const Key& key){
        T* value = find(key);
        if(value == nullptr)[[unlikely]] throw std::out_of_range("AssociativeArray::at");
        return *value;
    }

    const T& at(const Key& key) const{
        const T* value = find(key);
        if(value == nullptr)[[unlikely]] throw std::out_of_range("AssociativeArray::at");
        return *value;
    }

    bool insert_or_assign(Key key, T value){
        const auto hash = hash_key(key);
        const auto position = probe(key, hash);
        if(position.found){
            state_->slots[position.index].entry().value = std::move(value);
            return false;
        }
        insert_new(position, hash, {std::move(key), std::move(value)});
        return true;
    }

    T& operator[](const Key& key){ return get_or_insert(key); }
    T& operator[](Key&& key){ return get_or_insert(std::move(key)); }

    bool erase(const Key& key){
        const auto position = probe(key, hash_key(key));
        if(!position.found) return false;

        const auto mask = table_storage_capacity() - 1;
        auto index = position.index;
        std::size_t next = (index + 1) & mask;
        while(state_->slots[next].distance > 1){
            state_->slots[index] = std::move(state_->slots[next]);
            --state_->slots[index].distance;
            index = next;
            next = (next + 1) & mask;
        }
        state_->slots[index].clear();
        --size_;
        return true;
    }

    void clear(){
        for(Slot& slot: state_->slots) slot.clear();
        size_ = 0;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_HASH_ASSOCIATIVE_ARRAY_HPP_INCLUDED
