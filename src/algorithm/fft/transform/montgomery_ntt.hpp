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
void transform(std::vector<Residue<MOD>>& values,bool inverse=false){
    const std::size_t size=values.size();
    if(size==0 || !std::has_single_bit(size) || (MOD-1)%size!=0){
        throw std::invalid_argument("invalid Montgomery NTT length");
    }
    convolution_internal::radix_four_transform<MOD>(values, inverse);
}

template<int MOD>
void convolve(std::vector<Residue<MOD>>& left, std::vector<Residue<MOD>>& right){
    transform<MOD>(left);
    if(&left != &right) transform<MOD>(right);
    for(std::size_t i = 0; i < left.size(); ++i) left[i] *= right[i];
    transform<MOD>(left, true);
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
        montgomery_ntt_internal::convolve<MOD>(left, left);
    }else{
        std::vector<residue> right(size);
        for(std::size_t i=0;i<b.size();++i) right[i]=residue(b[i].val());
        montgomery_ntt_internal::convolve<MOD>(left, right);
    }
    std::vector<Modint<MOD>> result(length);
    for(std::size_t i=0;i<length;++i) result[i]=Modint<MOD>::raw(left[i].value());
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_FFT_TRANSFORM_MONTGOMERY_NTT_HPP_INCLUDED
