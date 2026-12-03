#ifndef CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_PRIME_ENUMERATE_SAMPLED_PRIMES_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_PRIME_ENUMERATE_SAMPLED_PRIMES_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <climits>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace math{

struct SampledPrimeEnumeration{
    std::uint64_t count=0;
    std::vector<int> primes;
};

// Counts primes <= limit and stores zero-based prime indices offset mod stride.
// Segmented odd-only Eratosthenes; the sieve memory is O(sqrt(limit)).
inline SampledPrimeEnumeration enumerate_sampled_primes(
    int limit,int stride=1,int offset=0
){
    if(limit<0 || stride<=0 || offset<0 || offset>=stride){
        throw std::invalid_argument("invalid enumerate_sampled_primes arguments");
    }
    SampledPrimeEnumeration result;
    if(limit<2) return result;
    const auto step = static_cast<std::uint64_t>(stride);
    auto next_sample = static_cast<std::uint64_t>(offset);
    auto append=[&](int prime){
        if(result.count == next_sample){
            result.primes.push_back(prime);
            next_sample += step;
        }
        ++result.count;
    };
    append(2);
    int root=0;
    while(static_cast<std::int64_t>(root+1)*(root+1)<=limit) ++root;
    std::vector<bool> composite(root+1);
    std::vector<int> base_primes;
    std::vector<std::int64_t> next;
    for(int p=3;p<=root;p+=2){
        if(composite[p]) continue;
        base_primes.push_back(p);
        next.push_back(static_cast<std::int64_t>(p)*p);
        if(p<=root/p){
            for(int multiple=p*p;multiple<=root;multiple+=2*p) composite[multiple]=true;
        }
    }
    constexpr int block_size=32768;
    std::vector<unsigned char> block(block_size);
    for(std::int64_t low=3;low<=limit;low+=2*block_size){
        const int size=static_cast<int>(std::min<std::int64_t>(block_size,(limit-low)/2+1));
        std::fill_n(block.begin(),size,0);
        const std::int64_t high=low+2*size;
        for(std::size_t i=0;i<base_primes.size();++i){
            const int p=base_primes[i];
            if(static_cast<std::int64_t>(p)*p>=high) break;
            int position = static_cast<int>((next[i] - low) / 2);
            for(; position < size; position += p) block[position] = 1;
            next[i] = low + 2 * position;
        }
        int i = 0;
        if constexpr(CHAR_BIT == 8 && std::endian::native == std::endian::little){
            constexpr std::uint64_t byte_bits = 0x0101010101010101ULL;
            for(; i + 8 <= size; i += 8){
                std::uint64_t marked;
                std::memcpy(&marked, block.data() + i, sizeof(marked));
                auto available = ~marked & byte_bits;
                const auto end_count = result.count + std::popcount(available);
                auto rank = result.count;
                while(next_sample < end_count){
                    while(rank < next_sample){
                        available &= available - 1;
                        ++rank;
                    }
                    const int index = i + std::countr_zero(available) / 8;
                    result.primes.push_back(static_cast<int>(low + 2 * index));
                    available &= available - 1;
                    ++rank;
                    next_sample += step;
                }
                result.count = end_count;
            }
        }
        for(;i<size;++i){
            if(!block[i]) append(static_cast<int>(low+2*i));
        }
    }
    return result;
}

} // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_PRIME_ENUMERATE_SAMPLED_PRIMES_HPP_INCLUDED
