#ifndef CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_POLYNOMIAL_INTERPOLATION_FAST_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_POLYNOMIAL_INTERPOLATION_FAST_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

#include "multipoint_evaluation.hpp"

namespace math{

template<int MOD>
Polynomial<MOD> polynomial_interpolation(
    const std::vector<Modint<MOD>>& points,
    const std::vector<Modint<MOD>>& values
){
    if(points.size() != values.size())[[unlikely]]{
        throw std::invalid_argument("polynomial interpolation size mismatch");
    }
    if(points.empty()) return {};

    const polynomial_internal::ProductTree<MOD> tree(points);
    const Polynomial<MOD> derivative = polynomial_derivative<MOD>(tree[1]);
    const std::vector<Modint<MOD>> denominators =
        polynomial_internal::evaluate_with_product_tree<MOD>(derivative, tree);

    using Mint = Modint<MOD>;
    const auto require_nonzero = [](const Mint& denominator){
        if(denominator == Mint(0))[[unlikely]]{
            throw std::invalid_argument("duplicate polynomial interpolation points");
        }
    };
    Polynomial<MOD> weight;
    if constexpr(convolution_internal::native_ntt_modulus<MOD>){
        for(const Mint& denominator: denominators) require_nonzero(denominator);
        weight = polynomial_internal::batch_inverse<MOD>(denominators);
        for(std::size_t i = 0; i < points.size(); ++i) weight[i] *= values[i];
    }else{
        weight.resize(points.size());
        for(std::size_t i = 0; i < points.size(); ++i){
            require_nonzero(denominators[i]);
            weight[i] = values[i] / denominators[i];
        }
    }

    const std::size_t block = points.size() < 128 ? 1 : 16;
    const std::size_t block_count = tree.leaf_count() / block;
    std::vector<Polynomial<MOD>> interpolation(block_count * 2);
    for(std::size_t start = 0; start < points.size(); start += block){
        const std::size_t count = std::min(block, points.size() - start);
        const std::size_t node = block_count + start / block;
        const auto& product = tree[node];
        auto& local = interpolation[node];
        local.resize(count);
        for(std::size_t i = start; i < start + count; ++i){
            // Synthetic division of the local product by x - points[i].
            Mint coefficient = 1;
            for(std::size_t j = count; j > 1; --j){
                local[j - 1] += coefficient * weight[i];
                coefficient = product[j - 1] + coefficient * points[i];
            }
            local[0] += coefficient * weight[i];
        }
        polynomial_internal::trim(local);
    }

    for(std::size_t node = block_count; node > 1; --node){
        const std::size_t parent = node - 1;
        const std::size_t left = parent * 2, right = left + 1;
        auto result = polynomial_multiply<MOD>(interpolation[left], tree[right]);
        const auto other = polynomial_multiply<MOD>(interpolation[right], tree[left]);
        result.resize(std::max(result.size(), other.size()));
        for(std::size_t i = 0; i < other.size(); ++i) result[i] += other[i];
        polynomial_internal::trim(result);
        interpolation[parent] = std::move(result);
        Polynomial<MOD>().swap(interpolation[left]);
        Polynomial<MOD>().swap(interpolation[right]);
    }
    polynomial_internal::trim(interpolation[1]);
    return std::move(interpolation[1]);
}

} // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_POLYNOMIAL_INTERPOLATION_FAST_HPP_INCLUDED
