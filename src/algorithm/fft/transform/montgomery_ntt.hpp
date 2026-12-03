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
class Residue{
    static_assert(MOD>=3 && MOD<(1<<30) && MOD%2==1);
    static consteval std::uint32_t negative_inverse(){
        std::uint32_t inverse=MOD;
        for(int i=0;i<5;++i) inverse*=2U-MOD*inverse;
        return 0U-inverse;
    }
    static constexpr std::uint32_t inverse_=negative_inverse();
    static constexpr std::uint32_t square_=static_cast<std::uint32_t>(
        (std::uint64_t{0}-MOD)%MOD);
    std::uint32_t value_=0;
    static std::uint32_t reduce(std::uint64_t value){
        return static_cast<std::uint32_t>((value+static_cast<std::uint64_t>(
            static_cast<std::uint32_t>(value)*inverse_)*MOD)>>32);
    }
public:
    Residue()=default;
    explicit Residue(std::uint64_t value):value_(reduce(value%MOD*square_)){}
    std::uint32_t value() const{
        const auto value=reduce(value_);
        return value>=MOD?value-MOD:value;
    }
    Residue& operator+=(Residue other){
        value_+=other.value_;
        if(value_>=2U*MOD) value_-=2U*MOD;
        return *this;
    }
    Residue& operator-=(Residue other){
        if(value_<other.value_) value_+=2U*MOD;
        value_-=other.value_;return *this;
    }
    Residue& operator*=(Residue other){
        value_=reduce(static_cast<std::uint64_t>(value_)*other.value_);return *this;
    }
    friend Residue operator+(Residue a,Residue b){return a+=b;}
    friend Residue operator-(Residue a,Residue b){return a-=b;}
    friend Residue operator*(Residue a,Residue b){return a*=b;}
    Residue pow(std::uint64_t exponent) const{
        Residue result(1),base=*this;
        while(exponent){if(exponent%2) result*=base;base*=base;exponent/=2;}
        return result;
    }
    Residue inv() const { return pow(MOD - 2); }
};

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
