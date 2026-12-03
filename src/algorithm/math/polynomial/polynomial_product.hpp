#ifndef CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_POLYNOMIAL_PRODUCT_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_POLYNOMIAL_PRODUCT_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <deque>
#include <limits>
#include <span>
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
    using Mint = Modint<MOD>;
    struct Product{
        std::size_t degree;
        Polynomial<MOD> coefficients;
    };
    struct Factor{
        std::size_t degree;
        Polynomial<MOD> owned;
        std::span<const Mint> input;

        std::span<const Mint> coefficients() const{
            return input.empty() ? std::span<const Mint>(owned) : input;
        }
        Polynomial<MOD>& materialize(){
            if(!input.empty()){
                owned.assign(input.begin(), input.end());
                input = {};
            }
            return owned;
        }
    };
    Modint<MOD> scale{1};
    std::size_t zero_prefix = 0;
    std::vector<std::span<const Mint>> inputs;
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
        else inputs.emplace_back(first, last);
    }
    if(scale == Modint<MOD>{}) return {};
    if(inputs.empty()){
        Polynomial<MOD> monomial(zero_prefix);
        monomial.push_back(scale);
        return monomial;
    }
    const auto smaller = [](const auto& left, const auto& right){ return left.size() < right.size(); };
    if(!std::is_sorted(inputs.begin(), inputs.end(), smaller)) std::sort(inputs.begin(), inputs.end(), smaller);

    // 入力と合成済みの積を、それぞれ次数の昇順で取り出す。
    std::size_t next = 0;
    std::deque<Product> combined;
    const auto take_smallest = [&]() -> Factor{
        if(next < inputs.size() && (combined.empty() || inputs[next].size() - 1 <= combined.front().degree)){
            const auto input = inputs[next++];
            return {input.size() - 1, {}, input};
        }
        auto result = std::move(combined.front());
        combined.pop_front();
        return {result.degree, std::move(result.coefficients), {}};
    };
    while(inputs.size() - next + combined.size() > 1){
        auto left = take_smallest();
        auto right = take_smallest();
        const auto first = left.coefficients(), second = right.coefficients();
        auto product = first.size() <= polynomial_internal::naive_work_limit / second.size()
            ? polynomial_internal::naive_multiply<MOD>(first, second)
            : polynomial_multiply<MOD>(left.materialize(), right.materialize());
        if(product.empty()) return {};
        combined.push_back({left.degree + right.degree, std::move(product)});
    }
    auto final_factor = take_smallest();
    auto result = std::move(final_factor.materialize());
    if(scale != Modint<MOD>{1}){
        for(auto& coefficient: result) coefficient *= scale;
        polynomial_internal::trim(result);
    }
    if(!result.empty()) result.insert(result.begin(), zero_prefix, Modint<MOD>{});
    return result;
}

} // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_POLYNOMIAL_PRODUCT_HPP_INCLUDED
