#ifndef CPPLIB_SRC_STRUCTURE_ORDERED_SET_INTEGER_STATIC_MISSING_SET_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_ORDERED_SET_INTEGER_STATIC_MISSING_SET_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

class StaticMissingSet{
    std::vector<std::uint64_t> missing_before_;
    std::uint64_t first_ = 0;

public:
    explicit StaticMissingSet(
        std::vector<std::uint64_t> values,
        std::uint64_t first = 0
    ): first_(first){
        if(first != 0){
            values.erase(std::remove_if(values.begin(), values.end(),
                [first](std::uint64_t x){ return x < first; }), values.end());
        }
        if(!std::is_sorted(values.begin(), values.end())){
            std::sort(values.begin(), values.end());
        }
        std::size_t count = 0;
        std::uint64_t previous = 0;
        for(const auto x : values){
            if(count && x == previous) continue;
            previous = x;
            // Distinct value x has exactly count stored values below it.
            values[count] = x - first - count;
            ++count;
        }
        values.resize(count);
        // Avoid retaining an oversized buffer after filtering or deduplication.
        if(count < values.capacity() - count){
            missing_before_.assign(values.begin(), values.end());
        }else{
            missing_before_.swap(values);
        }
    }

    std::size_t stored_size() const noexcept{ return missing_before_.size(); }
    std::uint64_t first() const noexcept{ return first_; }

    std::uint64_t kth_missing(std::uint64_t index) const{
        std::size_t skipped = missing_before_.size();
        if(skipped && index < missing_before_.back()){
            // Search for the first count greater than index. Both branches
            // keep the same interval length, rounding up for odd lengths.
            std::size_t length = skipped;
            skipped = 0;
            while(length > 1){
                const std::size_t half = length / 2;
                if(missing_before_[skipped + half - 1] <= index) skipped += half;
                length -= half;
            }
        }
        const unsigned __int128 answer =
            static_cast<unsigned __int128>(first_) + index + skipped;
        if(answer > std::numeric_limits<std::uint64_t>::max()){
            throw std::overflow_error("StaticMissingSet::kth_missing: result overflows uint64_t");
        }
        return static_cast<std::uint64_t>(answer);
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_ORDERED_SET_INTEGER_STATIC_MISSING_SET_HPP_INCLUDED
