#ifndef CPPLIB_SRC_STRUCTURE_ORDERED_SET_INTEGER_MEX_MULTISET_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_ORDERED_SET_INTEGER_MEX_MULTISET_HPP_INCLUDED

#include <bit>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <vector>

#include "../../bit/select_set_bit.hpp"

class MexMultiset{
    static constexpr std::size_t width = 64;
    struct Block{
        std::uint64_t present = 0;
        std::size_t tree_count = 0;
    };
    std::size_t distinct_ = 0;
    std::size_t mex_ = 0;
    std::vector<std::size_t> frequency_;
    std::vector<Block> blocks_;

    // Only called when the frequency crosses zero.
    void refresh(std::size_t value, bool adding){
        const std::size_t block = value / width;
        blocks_[block].present ^= std::uint64_t{1} << (value % width);
        if(adding) ++distinct_;
        else --distinct_;
        for(std::size_t i = block; i < blocks_.size(); i |= i + 1){
            if(adding) ++blocks_[i].tree_count;
            else --blocks_[i].tree_count;
        }
    }

    // Skip whole Fenwick intervals containing at most index missing values.
    // The caller checks the rank, so padding in the last block is never selected.
    std::size_t find_missing(std::size_t index) const noexcept{
        std::size_t block = 0;
        for(std::size_t step = std::bit_floor(blocks_.size()); step; step >>= 1){
            const std::size_t next = block + step;
            if(next > blocks_.size()) continue;
            const std::size_t missing = step * width - blocks_[next - 1].tree_count;
            if(missing <= index){
                block = next;
                index -= missing;
            }
        }
        const auto bits = ~blocks_[block].present;
        return block * width + cpplib_detail::select_set_bit(bits, static_cast<int>(index));
    }

public:
    explicit MexMultiset(std::size_t universe):
        frequency_(universe, 0), blocks_(universe / width + (universe % width != 0)){}

    std::size_t universe() const noexcept{ return frequency_.size(); }
    std::size_t distinct_size() const noexcept{ return distinct_; }
    bool empty() const noexcept{ return distinct_size() == 0; }

    std::size_t count(std::size_t value) const{
        if(value >= universe()) throw std::out_of_range("MexMultiset::count: value is outside the universe");
        return frequency_[value];
    }

    bool insert(std::size_t value){
        if(value >= universe()) throw std::out_of_range("MexMultiset::insert: value is outside the universe");
        const bool was_missing = frequency_[value] == 0;
        ++frequency_[value];
        if(was_missing){
            refresh(value, true);
            if(value == mex_){
                const std::size_t block = value / width;
                const auto bits = ~blocks_[block].present;
                if(distinct_ == universe()) mex_ = universe();
                else if(bits) mex_ = block * width + std::countr_zero(bits);
                else mex_ = find_missing(0);
            }
        }
        return was_missing;
    }

    bool erase(std::size_t value){
        if(value >= universe()) throw std::out_of_range("MexMultiset::erase: value is outside the universe");
        if(frequency_[value] == 0) return false;
        --frequency_[value];
        if(frequency_[value] == 0){
            refresh(value, false);
            if(value < mex_) mex_ = value;
            return true;
        }
        return false;
    }

    std::size_t mex() const noexcept{ return mex_; }

    std::optional<std::size_t> kth_missing(std::size_t index) const noexcept{
        if(index >= universe() - distinct_) return std::nullopt;
        if(index == 0) return mex_;
        return find_missing(index);
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_ORDERED_SET_INTEGER_MEX_MULTISET_HPP_INCLUDED
