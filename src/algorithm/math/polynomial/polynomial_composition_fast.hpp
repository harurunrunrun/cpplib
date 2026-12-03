#ifndef CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_POLYNOMIAL_COMPOSITION_FAST_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_POLYNOMIAL_COMPOSITION_FAST_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <limits>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../fft/transform/montgomery_ntt.hpp"
#include "../../fft/formal_power_series/formal_power_series.hpp"
#include "polynomial_common.hpp"
#include "polynomial_taylor_shift.hpp"

namespace math{
namespace polynomial_composition_fast_internal{

template<int MOD>
std::optional<std::size_t> single_positive_term(const Polynomial<MOD>& polynomial, std::size_t degree){
    const std::size_t limit = degree < polynomial.size() ? degree + 1 : polynomial.size();
    std::size_t term = 0;
    for(std::size_t i = 1; i < limit; ++i){
        if(polynomial[i] == Modint<MOD>(0)) continue;
        if(term != 0) return std::nullopt;
        term = i;
    }
    return term;
}

template<int MOD>
struct Bivariate{
    std::size_t rows,columns;
    Polynomial<MOD> coefficients;
    Bivariate(std::size_t height,std::size_t width):
        rows(height),columns(width),coefficients(height*width){}
    Modint<MOD>& operator()(std::size_t i,std::size_t j){return coefficients[i*columns+j];}
    const Modint<MOD>& operator()(std::size_t i,std::size_t j) const{return coefficients[i*columns+j];}
};

template<int MOD>
Bivariate<MOD> multiply(const Bivariate<MOD>& a,const Bivariate<MOD>& b){
    const std::size_t stride=a.columns+b.columns-1;
    Polynomial<MOD> left((a.rows-1)*stride+a.columns),right((b.rows-1)*stride+b.columns);
    for(std::size_t i=0;i<a.rows;++i)
        std::copy_n(a.coefficients.begin()+i*a.columns,a.columns,left.begin()+i*stride);
    for(std::size_t i=0;i<b.rows;++i)
        std::copy_n(b.coefficients.begin()+i*b.columns,b.columns,right.begin()+i*stride);
    Bivariate<MOD> result(a.rows+b.rows-1,stride);
    result.coefficients=fast_convolution_ntt<MOD>(left,right);
    return result;
}

template<int MOD>
Bivariate<MOD> negative_variable(Bivariate<MOD> value){
    for(std::size_t i=1;i<value.rows;i+=2)
        for(std::size_t j=0;j<value.columns;++j) value(i,j)=-value(i,j);
    return value;
}

template<int MOD>
using ProjectionSpectra = std::array<std::vector<montgomery_ntt_internal::Residue<MOD>>, 2>;

template<int MOD>
Bivariate<MOD> project_products(
    const Bivariate<MOD>& denominator,
    std::size_t columns,
    Bivariate<MOD>* numerator = nullptr,
    bool odd = false,
    ProjectionSpectra<MOD>* retained = nullptr
){
    const std::size_t rows = (denominator.rows + 1) / 2;
    const std::size_t stride = 2 * denominator.columns - 1;
    if(denominator.coefficients.size() <= 128){
        const auto signed_denominator = negative_variable<MOD>(denominator);
        const auto compress = [&](const Bivariate<MOD>& product, bool parity){
            Bivariate<MOD> result(rows, columns);
            for(std::size_t i = 0; i < rows; ++i){
                std::copy_n(product.coefficients.begin() + (2 * i + parity) * stride,
                            columns, result.coefficients.begin() + i * columns);
            }
            return result;
        };
        if(numerator) *numerator = compress(multiply(*numerator, signed_denominator), odd);
        return compress(multiply(denominator, signed_denominator), false);
    }

    using Residue = montgomery_ntt_internal::Residue<MOD>;
    constexpr std::size_t max_length =
        std::size_t{1} << std::countr_zero(static_cast<unsigned>(MOD - 1));
    if(denominator.rows > max_length / stride){
        throw std::length_error("projection exceeds NTT root order");
    }
    const std::size_t length = std::bit_ceil(denominator.rows * stride);
    const auto prepare = [&](const Bivariate<MOD>& polynomial){
        std::array<std::vector<Residue>, 2> coefficients{
            std::vector<Residue>(length), std::vector<Residue>(length)
        };
        for(std::size_t i = 0; i < polynomial.rows; ++i){
            for(std::size_t j = 0; j < polynomial.columns; ++j){
                coefficients[i % 2][i / 2 * stride + j] = Residue(polynomial(i, j).val());
            }
        }
        for(auto& parity: coefficients) montgomery_ntt_internal::forward_bit_reversed<MOD>(parity);
        return coefficients;
    };
    const auto extract = [&](std::vector<Residue>& spectrum){
        montgomery_ntt_internal::inverse_bit_reversed<MOD>(spectrum);
        Bivariate<MOD> result(rows, columns);
        for(std::size_t i = 0; i < rows; ++i){
            for(std::size_t j = 0; j < columns; ++j){
                result(i, j) = Modint<MOD>::raw(spectrum[i * stride + j].value());
            }
        }
        return result;
    };

    auto [q_even, q_odd] = prepare(denominator);
    const unsigned levels = std::countr_zero(length);
    const Residue row_shift = convolution_internal::transform_roots<MOD, Residue, false>()[
        levels
    ].pow(stride);
    // A one-row shift follows the bit-reversed frequencies of the transform.
    std::array<Residue, std::numeric_limits<std::size_t>::digits> frequency_steps;
    Residue step = row_shift * row_shift * row_shift;
    for(unsigned bit = levels; bit > 0; --bit){
        frequency_steps[bit - 1] = step;
        step *= step;
    }
    frequency_steps[levels] = Residue(1);
    if(numerator){
        auto [p_even, p_odd] = prepare(*numerator);
        if(odd){
            for(std::size_t i = 0; i < length; ++i){
                p_even[i] = p_odd[i] * q_even[i] - p_even[i] * q_odd[i];
            }
        }else{
            Residue phase(1);
            for(std::size_t i = 0; i < length; ++i){
                p_even[i] = p_even[i] * q_even[i] - phase * p_odd[i] * q_odd[i];
                phase *= frequency_steps[std::countr_zero(i + 1)];
            }
        }
        *numerator = extract(p_even);
    }

    // Q(x,y)Q(-x,y) の偶数行は Q_even(t,y)^2 - t Q_odd(t,y)^2。
    std::vector<Residue> projected;
    if(retained) projected.resize(length);
    auto& output = retained ? projected : q_even;
    Residue phase(1);
    for(std::size_t i = 0; i < length; ++i){
        output[i] = q_even[i] * q_even[i] - phase * q_odd[i] * q_odd[i];
        phase *= frequency_steps[std::countr_zero(i + 1)];
    }
    if(retained) *retained = {std::move(q_even), std::move(q_odd)};
    return extract(output);
}

template<int MOD>
Bivariate<MOD> transpose_products(const Bivariate<MOD>& denominator, const Bivariate<MOD>& child,
    const ProjectionSpectra<MOD>& retained){
    using Residue = montgomery_ntt_internal::Residue<MOD>;
    const std::size_t rows = denominator.rows, width = denominator.columns, stride = child.columns;
    const std::size_t size = std::bit_ceil(rows * stride);
    if((MOD - 1) % size != 0) throw std::length_error("middle product exceeds NTT root order");
    std::vector<Residue> values(size), kernel(size);
    for(std::size_t i = 0; i < child.coefficients.size(); ++i) values[i] = Residue(child.coefficients[i].val());
    montgomery_ntt_internal::forward_bit_reversed<MOD>(values);

    Bivariate<MOD> result(rows, width);
    const std::size_t selected_parity = (rows - 1) % 2;
    for(std::size_t parity = 0; parity < 2; ++parity){
        const std::size_t kernel_parity = selected_parity ^ parity;
        const std::size_t row_carry = parity & kernel_parity;
        if(!retained[kernel_parity].empty()){
            const auto& spectrum = retained[kernel_parity];
            const auto multiply_frequency = [&](std::size_t i, std::size_t opposite){
                const Residue product = values[i] * spectrum[opposite];
                kernel[i] = kernel_parity ? Residue{} - product : product;
            };
            // Negating a frequency reverses the bit-reversed indices in each
            // block with the same highest set bit.
            multiply_frequency(0, 0);
            for(std::size_t block = 1; block < size; block *= 2){
                for(std::size_t i = 0; i < block; ++i){
                    multiply_frequency(block + i, 2 * block - 1 - i);
                }
            }
        }else{
            std::fill(kernel.begin(), kernel.end(), Residue{});
            // Reverse the selected parity kernel to compute cyclic correlation.
            for(std::size_t i = kernel_parity; i < rows; i += 2){
                for(std::size_t j = 0; j < width; ++j){
                    const auto coefficient = kernel_parity ? -denominator(i, j) : denominator(i, j);
                    const auto index = i / 2 * stride + j;
                    kernel[(size - index) & (size - 1)] = Residue(coefficient.val());
                }
            }
            montgomery_ntt_internal::forward_bit_reversed<MOD>(kernel);
            for(std::size_t i = 0; i < size; ++i) kernel[i] *= values[i];
        }
        montgomery_ntt_internal::inverse_bit_reversed<MOD>(kernel);
        for(std::size_t i = parity; i < rows; i += 2){
            for(std::size_t j = 0; j < width; ++j){
                result(i, j) = Modint<MOD>::raw(kernel[(i / 2 + row_carry) * stride + j].value());
            }
        }
    }
    return result;
}

template<int MOD>
Bivariate<MOD> transpose_projection(Bivariate<MOD> denominator, const Polynomial<MOD>& outer,
    std::size_t budget = std::size_t{1} << 24){
    const std::size_t degree=denominator.rows-1;
    const std::size_t width=denominator.columns;
    if(degree==0){
        Bivariate<MOD> result(1,width);
        std::copy(outer.begin(),outer.end(),result.coefficients.begin());
        return result;
    }
    const std::size_t stride=2*width-1;
    // Bound the number of spectra retained across recursive levels.
    const bool cache = denominator.rows <= budget / stride &&
        std::bit_ceil(denominator.rows * stride) <= budget / 2;
    ProjectionSpectra<MOD> spectra;
    auto compressed = project_products<MOD>(denominator, stride, nullptr, false, cache ? &spectra : nullptr);
    if(!spectra[0].empty()) std::vector<Modint<MOD>>().swap(denominator.coefficients);
    auto child = transpose_projection<MOD>(std::move(compressed), outer, budget - 2 * spectra[0].size());
    return transpose_products(denominator, child, spectra);
}

} // namespace polynomial_composition_fast_internal

// Transposed bivariate Bostan--Mori composition, O(M(n) log n).
template<int MOD>
Polynomial<MOD> polynomial_compose_fast(
    Polynomial<MOD> outer,Polynomial<MOD> inner,std::size_t size
){
    using mint=Modint<MOD>;
    using namespace polynomial_composition_fast_internal;
    if(size==0) return {};
    const mint constant=inner.empty()?mint(0):inner[0];
    if(outer.empty()) return Polynomial<MOD>(size);
    const auto term = single_positive_term<MOD>(inner, size - 1);
    if(term && *term == 0){
        if(constant != mint(0) && outer.size() >= static_cast<std::size_t>(MOD))[[unlikely]]{
            throw std::length_error("polynomial_taylor_shift requires polynomial.size() < MOD");
        }
        Polynomial<MOD> result(size);
        if(constant == mint(0)){
            result[0] = outer[0];
        }else{
            for(auto i = outer.rbegin(); i != outer.rend(); ++i) result[0] = result[0] * constant + *i;
        }
        return result;
    }
    if(constant!=mint(0)) outer=polynomial_taylor_shift<MOD>(outer,constant);
    if(term){
        const std::size_t degree = *term;
        const mint leading = inner[degree];
        if(degree == 1 && leading == mint(1)){
            outer.resize(size);
            return outer;
        }
        Polynomial<MOD> result(size);
        const std::size_t terms = std::min(outer.size(), (size - 1) / degree + 1);
        mint scale = 1;
        for(std::size_t i = 0; i < terms; ++i){
            result[i * degree] = outer[i] * scale;
            scale *= leading;
        }
        return result;
    }
    outer.resize(size);inner.resize(size);inner[0]=mint(0);
    Bivariate<MOD> denominator(size,2);
    denominator(0,0)=mint(1);
    for(std::size_t i=0;i<size;++i) denominator(i,1)=-inner[i];
    const auto transposed=transpose_projection<MOD>(std::move(denominator),outer);
    Polynomial<MOD> result(size);
    for(std::size_t i=0;i<size;++i) result[size-1-i]=transposed(i,0);
    return result;
}

// Returns [x^degree] weight(x)*function(x)^i, 0 <= i < count.
template<int MOD>
Polynomial<MOD> polynomial_power_projection(
    const Polynomial<MOD>& function,const Polynomial<MOD>& weight,
    std::size_t degree,std::size_t count
){
    using mint=Modint<MOD>;
    using namespace polynomial_composition_fast_internal;
    if(count==0) return {};
    const mint constant = function.empty() ? mint(0) : function[0];
    if(const auto term = single_positive_term<MOD>(function, degree); term){
        if(*term == 0){
            Polynomial<MOD> result(count);
            if(degree < weight.size()){
                mint value = weight[degree];
                for(auto& coefficient: result){
                    coefficient = value;
                    value *= constant;
                }
            }
            return result;
        }
        if(constant == mint(0)){
            Polynomial<MOD> result(count);
            const std::size_t step = *term;
            const std::size_t last = std::min(count - 1, degree / step);
            mint scale = 1;
            for(std::size_t i = 0; i <= last; ++i){
                const std::size_t position = degree - i * step;
                if(position < weight.size()) result[i] = scale * weight[position];
                scale *= function[step];
            }
            return result;
        }
    }
    if(degree >= Polynomial<MOD>().max_size() / 2)[[unlikely]]{
        throw std::length_error("power projection degree exceeds storage capacity");
    }
    Bivariate<MOD> numerator(degree+1,2),denominator(degree+1,2);
    denominator(0,0)=mint(1);
    for(std::size_t i=0;i<=degree;++i){
        if(i<function.size()) denominator(i,1)=-function[i];
        if(i<weight.size()) numerator(i,0)=weight[i];
    }
    while(degree>0){
        const std::size_t width=std::min(count,2*denominator.columns-1);
        denominator=project_products(denominator,width,&numerator,degree%2!=0);
        degree/=2;
    }
    numerator.coefficients.resize(count);denominator.coefficients.resize(count);
    if(function.empty() || function[0]==mint(0)) return numerator.coefficients;
    auto result=fast_convolution_ntt<MOD>(numerator.coefficients,fps_inv<MOD>(denominator.coefficients,count));
    result.resize(count);return result;
}

template<int MOD>
Polynomial<MOD> polynomial_reversion_fast(Polynomial<MOD> function,std::size_t size){
    using mint=Modint<MOD>;
    if(size==0) return {};
    if(size>=static_cast<std::size_t>(MOD)) throw std::invalid_argument("reversion degree reaches field characteristic");
    if(function.empty() || function[0]!=mint(0)) throw std::invalid_argument("reversion requires zero constant coefficient");
    if(size==1) return {mint(0)};
    if(function.size()<2 || function[1]==mint(0)) throw std::invalid_argument("reversion requires invertible linear coefficient");
    const mint inverse_linear=function[1].inv();
    if(polynomial_composition_fast_internal::single_positive_term<MOD>(function, size - 1) == 1){
        Polynomial<MOD> result(size);
        result[1] = inverse_linear;
        return result;
    }
    function.resize(size);
    for(auto& x:function) x*=inverse_linear;
    const std::size_t degree=size-1;
    const auto projections=polynomial_power_projection<MOD>(function,{mint(1)},degree,size);
    Polynomial<MOD> inverse_integer(size,mint(1)),unit(degree);
    for(std::size_t i=2;i<size;++i) inverse_integer[i]=-mint(MOD/i)*inverse_integer[MOD%i];
    for(std::size_t i=1;i<=degree;++i) unit[degree-i]=mint(degree)*projections[i]*inverse_integer[i];
    auto logarithm=fps_log<MOD>(unit,degree);
    const mint exponent=-mint(degree).inv();
    for(auto& x:logarithm) x*=exponent;
    const auto powered=fps_exp<MOD>(logarithm,degree);
    Polynomial<MOD> result(size);
    mint scale=inverse_linear;
    for(std::size_t i=1;i<size;++i){result[i]=powered[i-1]*scale;scale*=inverse_linear;}
    return result;
}

} // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_POLYNOMIAL_COMPOSITION_FAST_HPP_INCLUDED
