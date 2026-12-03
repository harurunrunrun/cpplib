#ifndef CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_RESOURCE_BITSET_KNAPSACK_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_RESOURCE_BITSET_KNAPSACK_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

struct BitsetKnapsack{
    int capacity;
    std::vector<std::uint64_t> bits;

private:
    int last_nonempty_word() const{
        auto current = bits.rbegin();
        while(current != bits.rend() && *current == 0) ++current;
        return static_cast<int>(bits.rend() - current) - 1;
    }

public:
    explicit BitsetKnapsack(int capacity_)
        : capacity(capacity_ < 0
            ? throw std::runtime_error(
                "library assertion fault: negative capacity "
                "(BitsetKnapsack)."
            )
            : capacity_),
          bits(static_cast<std::size_t>(capacity / 64 + 1), 0){
        bits[0] = 1;
    }

    void add(int weight){
        if(weight < 0)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: negative weight "
                "(BitsetKnapsack::add)."
            );
        }
        if(weight == 0 || weight > capacity) return;
        const int word_shift = weight / 64;
        const int bit_shift = weight % 64;
        const int active = last_nonempty_word();
        if(active < 0) return;
        const int last = static_cast<int>(bits.size()) - 1;
        if(bit_shift == 0){
            for(int source = std::min(active, last - word_shift); source >= 0; --source){
                bits[source + word_shift] |= bits[source];
            }
        }else if(word_shift <= last){
            int source = std::min(active + 1, last - word_shift);
            auto high = bits[source];
            for(; source > 0; --source){
                const auto low = bits[source - 1];
                bits[source + word_shift] |= (high << bit_shift) | (low >> (64 - bit_shift));
                high = low;
            }
            bits[word_shift] |= high << bit_shift;
        }
        const int valid_bits = capacity % 64 + 1;
        if(valid_bits != 64){
            bits.back() &= (std::uint64_t{1} << valid_bits) - 1;
        }
    }

    bool reachable(int weight) const{
        if(weight < 0 || capacity < weight) return false;
        return (
            bits[static_cast<std::size_t>(weight / 64)]
            >> (weight % 64) & 1U
        ) != 0;
    }

    int maximum_reachable() const{
        const int word = last_nonempty_word();
        return word < 0 ? 0 : word * 64 + 63 - std::countl_zero(bits[word]);
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_DYNAMIC_PROGRAMMING_RESOURCE_BITSET_KNAPSACK_HPP_INCLUDED
