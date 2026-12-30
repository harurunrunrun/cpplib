#ifndef CPPLIB_SRC_STRUCTURE_TRIE_BINARY_XOR_MEX_SET_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_TRIE_BINARY_XOR_MEX_SET_HPP_INCLUDED

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

template<unsigned BitWidth = 30>
class XorMexSet{
    static_assert(1 <= BitWidth && BitWidth <= 62);
    struct Node{
        // The root (index zero) is never a child, so zero denotes a missing edge.
        std::array<std::uint32_t, 2> child{};
        // Internal nodes count distinct values. Leaves count occurrences.
        std::uint64_t count = 0;
    };

    static constexpr std::uint64_t limit_ = std::uint64_t{1} << BitWidth;
    std::vector<Node> nodes_{Node{}};
    std::uint64_t xor_mask_ = 0;

    void validate(std::uint64_t value) const{
        if(value >= limit_) throw std::out_of_range("XorMexSet: value is outside the bit universe");
    }

public:
    static constexpr std::uint64_t universe() noexcept{ return limit_; }
    std::uint64_t distinct_size() const noexcept{ return nodes_[0].count; }
    std::uint64_t xor_mask() const noexcept{ return xor_mask_; }

    bool insert(std::uint64_t logical_value){
        validate(logical_value);
        const std::uint64_t value = logical_value ^ xor_mask_;
        std::array<std::uint32_t, BitWidth> path;
        std::uint32_t node = 0;
        for(unsigned depth = 0; depth < BitWidth; depth++){
            const unsigned bit_index = BitWidth - 1 - depth;
            path[depth] = node;
            const unsigned bit = static_cast<unsigned>((value >> bit_index) & 1U);
            const auto next = nodes_[node].child[bit];
            if(next == 0){
                // The rest of the path is new. Grow once and link consecutive nodes.
                const auto start = nodes_.size();
                const auto required = start + (BitWidth - depth);
                if(required - 1 > std::numeric_limits<std::uint32_t>::max()){
                    throw std::length_error("XorMexSet: node index overflow");
                }
                if(required > nodes_.capacity()) nodes_.reserve(std::bit_ceil(required));
                nodes_.resize(required);
                for(std::size_t i = start; i < required; ++i){
                    const auto branch = (value >> (required - i - 1)) & 1U;
                    nodes_[node].child[branch] = static_cast<std::uint32_t>(i);
                    nodes_[i].count = 1;
                    node = static_cast<std::uint32_t>(i);
                }
                for(unsigned i = 0; i <= depth; ++i){
                    ++nodes_[path[i]].count;
                }
                return true;
            }
            node = next;
        }
        Node& leaf = nodes_[node];
        const bool was_absent = leaf.count == 0;
        ++leaf.count;
        if(was_absent){
            for(const auto index: path) ++nodes_[index].count;
        }
        return was_absent;
    }

    bool erase(std::uint64_t logical_value){
        validate(logical_value);
        const std::uint64_t value = logical_value ^ xor_mask_;
        std::array<std::uint32_t, BitWidth> path;
        std::uint32_t node = 0;
        for(unsigned depth = 0; depth < BitWidth; depth++){
            const unsigned bit_index = BitWidth - 1 - depth;
            path[depth] = node;
            const unsigned bit = static_cast<unsigned>((value >> bit_index) & 1U);
            node = nodes_[node].child[bit];
            if(node == 0) return false;
        }
        Node& leaf = nodes_[node];
        if(leaf.count == 0) return false;
        --leaf.count;
        if(leaf.count == 0){
            for(const auto index: path) --nodes_[index].count;
        }
        return true;
    }

    void apply_xor(std::uint64_t value){
        validate(value);
        xor_mask_ ^= value;
    }

    std::uint64_t mex() const noexcept{
        const auto size = distinct_size();
        // Only the empty and full sets have a count divisible by the universe.
        if(size % limit_ == 0) return size;
        std::uint32_t node = 0;
        std::uint64_t answer = 0;
        for(unsigned depth = 0; depth < BitWidth; depth++){
            const unsigned bit_index = BitWidth - 1 - depth;
            const unsigned mask_bit = static_cast<unsigned>((xor_mask_ >> bit_index) & 1U);
            const auto zero_child = nodes_[node].child[mask_bit];
            const std::uint64_t capacity = std::uint64_t{1} << bit_index;
            if(zero_child == 0) return answer;
            const std::uint64_t zero_count = nodes_[zero_child].count;
            // At a leaf capacity is one, so any positive multiplicity fills it.
            if(zero_count < capacity){
                node = zero_child;
            }else{
                answer |= capacity;
                // If this full subtree contains every value, its sibling is empty.
                if(size == capacity) return answer;
                node = nodes_[node].child[mask_bit ^ 1U];
                if(node == 0) return answer;
            }
        }
        return answer;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_TRIE_BINARY_XOR_MEX_SET_HPP_INCLUDED
