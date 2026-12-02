#ifndef CPPLIB_SRC_ALGORITHM_MATH_COMBINATORICS_LARGE_FACTORIAL_TABLE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_COMBINATORICS_LARGE_FACTORIAL_TABLE_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>
#include "../../fft/transform/convolution.hpp"

template<int MOD, int BLOCK = 512>
class LargeFactorialTable{
    static_assert(MOD >= 2 && BLOCK > 0);
    using Mint = Modint<MOD>;
    std::uint32_t maximum_;
    std::vector<Mint> block_factorial_;

    static Mint multiply_range(Mint product, int first, int last){
        if(last - first >= 15){
            Mint second(1), third(1), fourth(1);
            for(; first <= last - 3; first += 4){
                product *= Mint::raw(first);
                second *= Mint::raw(first + 1);
                third *= Mint::raw(first + 2);
                fourth *= Mint::raw(first + 3);
            }
            product *= second * (third * fourth);
        }
        for(; first <= last; ++first) product *= Mint::raw(first);
        return product;
    }

public:
    explicit LargeFactorialTable(std::uint32_t maximum = MOD-1)
        : maximum_(std::min(maximum, std::uint32_t(MOD-1))){
        const std::size_t blocks = maximum_ / BLOCK;
        block_factorial_.resize(blocks + 1);
        block_factorial_[0] = Mint(1);
        const std::size_t samples = std::min(blocks, static_cast<std::size_t>(BLOCK) + 1);
        std::vector<Mint> left(samples);
        for(std::size_t block = 0; block < samples; ++block){
            const int first = static_cast<int>(block * BLOCK);
            const Mint product = multiply_range(Mint(1), first + 1, first + BLOCK);
            left[block] = product;
            block_factorial_[block + 1] = block_factorial_[block] * product;
        }
        if(blocks == samples) return;

        // Replace the factorial prefix in place with individual inverses.
        std::vector<Mint> inverse(blocks);
        inverse[0] = Mint(1);
        for(std::size_t i = 1; i < blocks; ++i){
            inverse[i] = inverse[i - 1] * Mint::raw(static_cast<int>(i));
        }
        Mint inverse_product = inverse.back().inv();
        for(std::size_t i = blocks - 1; i > 0; --i){
            inverse[i] = inverse[i - 1] * inverse_product;
            inverse_product *= Mint::raw(static_cast<int>(i));
        }
        inverse[0] = Mint(0);

        std::vector<Mint> inverse_factorial(samples, Mint(1));
        for(std::size_t i = 1; i < samples; ++i){
            inverse_factorial[i] = inverse_factorial[i - 1] * inverse[i];
        }
        for(int i = 0; i <= BLOCK; ++i){
            left[i] *= inverse_factorial[i] * inverse_factorial[BLOCK - i];
            if((BLOCK - i) & 1) left[i] = -left[i];
        }
        std::size_t transform_size = 1;
        while(transform_size < left.size() + inverse.size() - 1) transform_size <<= 1;
        std::vector<Mint> values;
        if((MOD - 1) % transform_size == 0) values = convolution_ntt(std::move(left), inverse);
        else values = arbitrary_mod_convolution(left, inverse);

        Mint falling(1);
        for(std::size_t i = 1; i <= samples; ++i) falling *= Mint::raw(static_cast<int>(i));
        for(std::size_t i = samples; i < blocks; ++i){
            block_factorial_[i + 1] = block_factorial_[i] * values[i] * falling;
            if(i + 1 < blocks){
                falling *= Mint::raw(static_cast<int>(i + 1)) * inverse[i + 1 - samples];
            }
        }
    }
    Mint factorial(std::uint64_t n) const{
        if(n>=static_cast<std::uint64_t>(MOD))return Mint(0);
        if(n>maximum_)throw std::out_of_range("LargeFactorialTable: query exceeds table maximum");
        const int end = static_cast<int>(n);
        const int block = end / BLOCK;
        return multiply_range(block_factorial_[block], block * BLOCK + 1, end);
    }
    Mint range_product(std::uint64_t left,std::uint64_t right) const{
        if(left>right)return Mint(1);
        if(left==0 || right/MOD!=(left-1)/MOD)return Mint(0);
        return factorial(right%MOD)/factorial((left-1)%MOD);
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_MATH_COMBINATORICS_LARGE_FACTORIAL_TABLE_HPP_INCLUDED
