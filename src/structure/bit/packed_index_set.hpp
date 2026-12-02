#ifndef CPPLIB_SRC_STRUCTURE_BIT_PACKED_INDEX_SET_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_BIT_PACKED_INDEX_SET_HPP_INCLUDED

#include <bit>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace cpplib_detail{

// Each bit above the first level marks a nonempty word one level below.
class PackedIndexSet{
    int size;
    std::vector<std::vector<std::uint64_t>> levels;

public:
    explicit PackedIndexSet(int size_): size(size_){
        std::size_t count = size;
        do{
            count = (count + 63) / 64;
            levels.emplace_back(count);
        }while(count > 1);
    }

    void set(std::size_t position, bool present){
        for(auto& words: levels){
            const std::size_t index = position / 64;
            auto& word = words[index];
            const bool empty = word == 0;
            const auto bit = std::uint64_t(1) << (position % 64);
            if(present) word |= bit;
            else word &= ~bit;
            if(empty == (word == 0)) break;
            position = index;
        }
    }

    int next(std::size_t position) const{
        for(std::size_t level = 0; level < levels.size(); ++level){
            const std::size_t index = position / 64;
            if(index >= levels[level].size()) break;
            const auto suffix = levels[level][index] & (~std::uint64_t(0) << (position % 64));
            if(suffix != 0){
                position = index * 64 + std::countr_zero(suffix);
                while(level > 0){
                    --level;
                    position = position * 64 + std::countr_zero(levels[level][position]);
                }
                return static_cast<int>(position);
            }
            position = index + 1;
        }
        return size;
    }
};

} // namespace cpplib_detail

#endif  // CPPLIB_SRC_STRUCTURE_BIT_PACKED_INDEX_SET_HPP_INCLUDED
