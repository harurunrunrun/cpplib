#ifndef CPPLIB_SRC_ALGORITHM_MATH_SEQUENCE_LINEAR_RECURRENCE_RANGE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_SEQUENCE_LINEAR_RECURRENCE_RANGE_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../fft/transform/montgomery_ntt.hpp"
#include "../polynomial/polynomial_division.hpp"

namespace math{

namespace linear_recurrence_range_internal{

template<int MOD>
Polynomial<MOD> shift_numerator_ntt(
    const Polynomial<MOD>& denominator,
    const Polynomial<MOD>& reciprocal,
    const Polynomial<MOD>& numerator,
    std::uint64_t start
){
    using Residue = montgomery_ntt_internal::Residue<MOD>;
    const std::size_t degree = denominator.size() - 1;
    const std::size_t length = std::bit_ceil(2 * degree);
    std::vector<Residue> divisor_spectrum(length), reciprocal_spectrum(length);
    std::vector<Residue> value(length), workspace(length);
    const auto transform_polynomial = [](auto& spectrum, const Polynomial<MOD>& polynomial){
        for(std::size_t i = 0; i < polynomial.size(); ++i){
            spectrum[i] = Residue(polynomial[i].val());
        }
        std::fill(spectrum.begin() + polynomial.size(), spectrum.end(), Residue{});
        montgomery_ntt_internal::forward_bit_reversed<MOD>(spectrum);
    };
    transform_polynomial(divisor_spectrum, denominator);
    transform_polynomial(reciprocal_spectrum, reciprocal);

    const auto reduce_spectrum = [&]{
        // Only the high coefficients are needed to construct the reversed quotient.
        std::copy(value.begin(), value.end(), workspace.begin());
        montgomery_ntt_internal::inverse_bit_reversed<MOD>(workspace);
        std::reverse_copy(workspace.begin() + degree, workspace.begin() + 2 * degree, workspace.begin());
        std::fill(workspace.begin() + degree, workspace.end(), Residue{});
        montgomery_ntt_internal::forward_bit_reversed<MOD>(workspace);
        for(std::size_t i = 0; i < length; ++i) workspace[i] *= reciprocal_spectrum[i];
        montgomery_ntt_internal::inverse_bit_reversed<MOD>(workspace);
        std::reverse(workspace.begin(), workspace.begin() + degree);
        std::fill(workspace.begin() + degree, workspace.end(), Residue{});
        montgomery_ntt_internal::forward_bit_reversed<MOD>(workspace);
        // Leave the remainder transformed so it can be squared directly.
        for(std::size_t i = 0; i < length; ++i) value[i] -= workspace[i] * divisor_spectrum[i];
    };

    std::array<bool, std::numeric_limits<std::uint64_t>::digits> multiply_by_x{};
    std::size_t steps = 0;
    for(std::uint64_t exponent = start; exponent > 1; exponent = exponent / 2 + exponent % 2){
        multiply_by_x[steps++] = (exponent & 1U) != 0;
    }
    std::vector<Residue> x_spectrum;
    if(!std::has_single_bit(start)){
        x_spectrum.resize(length);
        x_spectrum[1] = Residue(1);
        montgomery_ntt_internal::forward_bit_reversed<MOD>(x_spectrum);
    }
    for(std::size_t i = 0; i < degree; ++i) value[i] = Residue((-denominator[i + 1]).val());
    montgomery_ntt_internal::forward_bit_reversed<MOD>(value);
    while(steps > 0){
        for(auto& coefficient: value) coefficient *= coefficient;
        if(multiply_by_x[--steps]){
            for(std::size_t i = 0; i < length; ++i) value[i] *= x_spectrum[i];
        }
        reduce_spectrum();
    }

    transform_polynomial(workspace, numerator);
    for(std::size_t i = 0; i < length; ++i) value[i] *= workspace[i];
    reduce_spectrum();
    montgomery_ntt_internal::inverse_bit_reversed<MOD>(value);
    Polynomial<MOD> result(degree);
    for(std::size_t i = 0; i < degree; ++i) result[i] = Modint<MOD>::raw(value[i].value());
    polynomial_internal::trim(result);
    return result;
}

}  // namespace linear_recurrence_range_internal

// Consecutive recurrence terms in O(M(d) log(start)+M(d+count)).
template<int MOD>
Polynomial<MOD> linear_recurrence_range(
    const Polynomial<MOD>& initial,const Polynomial<MOD>& coefficient,
    std::uint64_t start,std::size_t count
){
    using mint=Modint<MOD>;
    if(initial.size()!=coefficient.size()){
        throw std::invalid_argument("linear recurrence size mismatch");
    }
    if(count==0 || initial.empty()) return Polynomial<MOD>(count);
    if(count<=initial.size() && start<=initial.size()-count){
        const auto first=initial.begin()+static_cast<std::size_t>(start);
        return Polynomial<MOD>(first,first+count);
    }
    if(std::all_of(initial.begin(),initial.end(),[](const mint& value){ return value==mint(0); })){
        return Polynomial<MOD>(count);
    }
    Polynomial<MOD> denominator(coefficient.size()+1);
    denominator[0]=mint(1);
    for(std::size_t i=0;i<coefficient.size();++i) denominator[i+1]=-coefficient[i];
    polynomial_internal::trim(denominator);
    if(denominator.size()==1){
        Polynomial<MOD> result(count);
        if(start<initial.size()){
            const auto offset=static_cast<std::size_t>(start);
            std::copy_n(initial.begin()+offset,std::min(count,initial.size()-offset),result.begin());
        }
        return result;
    }
    auto numerator=polynomial_multiply<MOD>(initial,denominator);
    numerator.resize(initial.size());
    if(start==0 && denominator.size()>=initial.size()/2){
        auto series=polynomial_multiply<MOD>(numerator,fps_inv<MOD>(denominator,count));
        series.resize(count);
        return series;
    }
    Polynomial<MOD> result(count);
    auto decomposition=polynomial_divmod<MOD>(numerator,denominator);
    for(std::size_t i=0;i<count && start<decomposition.quotient.size();++i){
        if(i>=decomposition.quotient.size()-static_cast<std::size_t>(start)) break;
        result[i]=decomposition.quotient[static_cast<std::size_t>(start)+i];
    }
    if(decomposition.remainder.empty()) return result;
    const std::size_t degree=denominator.size()-1;
    const Polynomial<MOD> reversed(denominator.rbegin(),denominator.rend());
    const auto reciprocal=fps_inv<MOD>(reversed,degree+1);
    auto shift_numerator = [&]{
        if constexpr(convolution_internal::native_ntt_modulus<MOD>){
            constexpr std::size_t max_length =
                std::size_t{1} << std::countr_zero(static_cast<unsigned>(MOD - 1));
            if(start >= 4 && degree >= 64 && degree <= max_length / 2){
                return linear_recurrence_range_internal::shift_numerator_ntt<MOD>(
                    denominator, reciprocal, decomposition.remainder, start
                );
            }
        }
        auto reduce=[&](Polynomial<MOD> value){
            polynomial_internal::trim(value);
            if(value.size()<=degree) return value;
            const std::size_t quotient_size=value.size()-degree;
            Polynomial<MOD> high(quotient_size);
            for(std::size_t i=0;i<quotient_size;++i) high[i]=value[value.size()-1-i];
            auto quotient=polynomial_multiply<MOD>(high,reciprocal);
            quotient.resize(quotient_size);
            std::reverse(quotient.begin(),quotient.end());
            const auto product=polynomial_multiply<MOD>(quotient,denominator);
            value.resize(degree);
            for(std::size_t i=0;i<degree && i<product.size();++i) value[i]-=product[i];
            polynomial_internal::trim(value);
            return value;
        };
        Polynomial<MOD> inverse_x(degree);
        for(std::size_t i=0;i<degree;++i) inverse_x[i]=-denominator[i+1];
        // x^(-k) = x^(k mod 2) * (x^(-ceil(k/2)))^2 modulo Q.
        auto power=[&](auto&& self,std::uint64_t exponent)->Polynomial<MOD>{
            if(exponent==0) return {mint(1)};
            if(exponent==1) return inverse_x;
            auto half=self(self,exponent/2+exponent%2);
            auto square=polynomial_multiply<MOD>(half,half);
            if(exponent%2) square.insert(square.begin(),mint(0));
            return reduce(std::move(square));
        };
        return reduce(polynomial_multiply<MOD>(power(power,start),decomposition.remainder));
    };
    auto shifted=shift_numerator();
    auto series=polynomial_multiply<MOD>(shifted,fps_inv<MOD>(denominator,count));
    series.resize(count);
    for(std::size_t i=0;i<count;++i) result[i]+=series[i];
    return result;
}

} // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_SEQUENCE_LINEAR_RECURRENCE_RANGE_HPP_INCLUDED
