#ifndef CPPLIB_SRC_ALGORITHM_FFT_TRANSFORM_MONTGOMERY_NTT_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_FFT_TRANSFORM_MONTGOMERY_NTT_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

#include "convolution.hpp"

namespace montgomery_ntt_internal{

template<int MOD>
void validate_transform_size(std::size_t size){
    if(size==0 || !std::has_single_bit(size) || (MOD-1)%size!=0){
        throw std::invalid_argument("invalid Montgomery NTT length");
    }
}

template<int MOD>
void transform(std::vector<Residue<MOD>>& values,bool inverse=false){
    validate_transform_size<MOD>(values.size());
    convolution_internal::radix_four_transform<MOD>(values, inverse);
}

template<int MOD>
void forward_bit_reversed(std::vector<Residue<MOD>>& values){
    using Ring = Residue<MOD>;
    const std::size_t size = values.size();
    validate_transform_size<MOD>(size);
    if(size <= 1) return;
    const auto& roots = convolution_internal::transform_roots<MOD, Ring, false>();
    const Ring imaginary = roots[2];
    struct Twiddles{
        Ring first;
        Ring squared;
        Ring imaginary;
    };
    constexpr std::size_t cache_limit = 4096;
    std::vector<Twiddles> cache;
    if(size >= 32) cache.reserve(std::min(size / 16, cache_limit));
    for(std::size_t length = size; length >= 4; length /= 4){
        const std::size_t quarter = length / 4;
        const std::size_t half = length / 2;
        const Ring root = roots[std::countr_zero(length)];
        const bool cached = length < size && quarter > 1 && quarter <= cache_limit;
        if(cached){
            cache.clear();
            Ring factor = root;
            for(std::size_t j = 1; j < quarter; ++j){
                cache.push_back({factor, factor * factor, factor * imaginary});
                factor *= root;
            }
        }
        for(std::size_t block = 0; block < size; block += length){
            Ring* const group = values.data() + block;
            const Ring a = group[0], b = group[quarter];
            const Ring c = group[half], d = group[half + quarter];
            const Ring ac_sum = a + c, bd_sum = b + d;
            const Ring ac_difference = a - c, bd_difference = (b - d) * imaginary;
            group[0] = ac_sum + bd_sum;
            group[quarter] = ac_sum - bd_sum;
            group[half] = ac_difference + bd_difference;
            group[half + quarter] = ac_difference - bd_difference;

            Ring factor = root;
            for(std::size_t j = 1; j < quarter; ++j){
                Twiddles weight;
                if(cached){
                    weight = cache[j - 1];
                }else{
                    weight = {factor, factor * factor, factor * imaginary};
                    factor *= root;
                }
                const Ring a = group[j], b = group[quarter + j];
                const Ring c = group[half + j], d = group[half + quarter + j];
                const Ring ac_sum = a + c, bd_sum = b + d;
                const Ring ac_difference = (a - c) * weight.first;
                const Ring bd_difference = (b - d) * weight.imaginary;
                group[j] = ac_sum + bd_sum;
                group[quarter + j] = (ac_sum - bd_sum) * weight.squared;
                group[half + j] = ac_difference + bd_difference;
                group[half + quarter + j] = (ac_difference - bd_difference) * weight.squared;
            }
        }
    }
    if(std::countr_zero(size) % 2 != 0){
        for(std::size_t block = 0; block < size; block += 2){
            const Ring odd = values[block + 1];
            values[block + 1] = values[block] - odd;
            values[block] += odd;
        }
    }
}

template<int MOD, bool Normalize = true>
void inverse_bit_reversed(std::vector<Residue<MOD>>& values){
    validate_transform_size<MOD>(values.size());
    convolution_internal::radix_four_from_bit_reversed<MOD, Normalize>(values, true);
}

template<int MOD>
std::uint32_t inverse_transform_scale(std::size_t size){
    static const Residue<MOD> inverse_two = Residue<MOD>(2).inv();
    return inverse_two.pow(std::countr_zero(size)).value();
}

template<int MOD, bool Normalize = true>
void convolve(std::vector<Residue<MOD>>& left, std::vector<Residue<MOD>>& right){
    forward_bit_reversed<MOD>(left);
    if(&left != &right) forward_bit_reversed<MOD>(right);
    for(std::size_t i = 0; i < left.size(); ++i) left[i] *= right[i];
    inverse_bit_reversed<MOD, Normalize>(left);
}

} // namespace montgomery_ntt_internal

template<int MOD>
std::vector<Modint<MOD>> fast_convolution_ntt(
    const std::vector<Modint<MOD>>& a,const std::vector<Modint<MOD>>& b
){
    if(a.empty() || b.empty()) return {};
    const std::size_t length=a.size()+b.size()-1;
    if(std::min(a.size(),b.size())<=convolution_internal::direct_convolution_threshold){
        return convolution_internal::direct_convolution(a,b);
    }
    const auto size=std::bit_ceil(length);
    if((MOD-1)%size!=0) throw std::length_error("convolution exceeds NTT root order");
    using residue=montgomery_ntt_internal::Residue<MOD>;
    std::vector<residue> left(size);
    for(std::size_t i=0;i<a.size();++i) left[i]=residue(a[i].val());
    if(&a == &b){
        montgomery_ntt_internal::convolve<MOD, false>(left, left);
    }else{
        std::vector<residue> right(size);
        for(std::size_t i=0;i<b.size();++i) right[i]=residue(b[i].val());
        montgomery_ntt_internal::convolve<MOD, false>(left, right);
    }
    std::vector<Modint<MOD>> result(length);
    const auto scale = montgomery_ntt_internal::inverse_transform_scale<MOD>(size);
    for(std::size_t i = 0; i < length; ++i) result[i] = Modint<MOD>::raw(left[i].scaled_value(scale));
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_FFT_TRANSFORM_MONTGOMERY_NTT_HPP_INCLUDED
