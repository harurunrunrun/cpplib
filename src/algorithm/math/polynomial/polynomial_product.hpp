#ifndef CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_POLYNOMIAL_PRODUCT_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_POLYNOMIAL_PRODUCT_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <deque>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

#include "polynomial_common.hpp"

namespace math{

template<int MOD>
Polynomial<MOD> product_of_polynomial_sequence(
    const std::vector<Polynomial<MOD>>& polynomials
){
    if(polynomials.empty()) return {Modint<MOD>(1)};
    struct Factor{
        std::size_t degree;
        Polynomial<MOD> coefficients;
    };
    Modint<MOD> scale{1};
    std::size_t zero_prefix = 0;
    std::vector<Factor> inputs;
    inputs.reserve(polynomials.size());
    const auto nonzero = [](const Modint<MOD>& coefficient){ return coefficient != Modint<MOD>{}; };
    for(const auto& polynomial: polynomials){
        const auto first = std::find_if(polynomial.begin(), polynomial.end(), nonzero);
        if(first == polynomial.end()) return {};
        const auto last = std::find_if(polynomial.rbegin(), polynomial.rend(), nonzero).base();
        const auto offset = static_cast<std::size_t>(first - polynomial.begin());
        if(offset > std::numeric_limits<std::size_t>::max() - zero_prefix){
            throw std::length_error("polynomial product is too large");
        }
        zero_prefix += offset;
        const auto degree = static_cast<std::size_t>(last - first - 1);
        if(degree == 0) scale *= *first;
        else inputs.push_back({degree, Polynomial<MOD>(first, last)});
    }
    if(scale == Modint<MOD>{}) return {};
    if(inputs.empty()){
        Polynomial<MOD> monomial(zero_prefix);
        monomial.push_back(scale);
        return monomial;
    }
    const auto smaller = [](const Factor& left, const Factor& right){ return left.degree < right.degree; };
    if(!std::is_sorted(inputs.begin(), inputs.end(), smaller)) std::sort(inputs.begin(), inputs.end(), smaller);

    // 入力と合成済みの積を、それぞれ次数の昇順で取り出す。
    std::size_t next = 0;
    std::deque<Factor> combined;
    const auto take_smallest = [&]() -> Factor{
        if(next < inputs.size() && (combined.empty() || inputs[next].degree <= combined.front().degree)){
            return std::move(inputs[next++]);
        }
        Factor result = std::move(combined.front());
        combined.pop_front();
        return result;
    };
    while(inputs.size() - next + combined.size() > 1){
        auto left = take_smallest();
        auto right = take_smallest();
        auto product = polynomial_multiply<MOD>(left.coefficients, right.coefficients);
        if(product.empty()) return {};
        combined.push_back({left.degree + right.degree, std::move(product)});
    }
    auto result = take_smallest().coefficients;
    if(scale != Modint<MOD>{1}){
        for(auto& coefficient: result) coefficient *= scale;
        polynomial_internal::trim(result);
    }
    if(!result.empty()) result.insert(result.begin(), zero_prefix, Modint<MOD>{});
    return result;
}

} // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_POLYNOMIAL_PRODUCT_HPP_INCLUDED
