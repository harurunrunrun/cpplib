#ifndef CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_MULTIPOINT_EVALUATION_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_MULTIPOINT_EVALUATION_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstddef>
#include <type_traits>
#include <utility>
#include <vector>

#include "../../fft/transform/montgomery_ntt.hpp"
#include "polynomial_division.hpp"
#include "polynomial_product.hpp"

namespace math{
namespace polynomial_internal{

template<int MOD>
class ProductTree{
public:
    using mint = Modint<MOD>;

private:
    std::size_t point_count_ = 0;
    std::size_t leaf_count_ = 1;
    std::vector<Polynomial<MOD>> nodes_;
    inline static const Polynomial<MOD> unit_{mint(1)};

public:
    explicit ProductTree(const std::vector<mint>& points):
        point_count_(points.size())
    {
        while(leaf_count_ < point_count_) leaf_count_ *= 2;
        nodes_.resize(leaf_count_ * 2);
        for(std::size_t index = 0; index < point_count_; ++index){
            nodes_[leaf_count_ + index] = {-points[index], mint(1)};
        }
        for(std::size_t node = leaf_count_; node > 1; --node){
            const std::size_t parent = node - 1;
            const auto& left = nodes_[parent * 2];
            const auto& right = nodes_[parent * 2 + 1];
            if(!left.empty()){
                nodes_[parent] = right.empty() ? left : polynomial_multiply<MOD>(left, right);
            }
        }
    }

    std::size_t point_count() const{ return point_count_; }
    std::size_t leaf_count() const{ return leaf_count_; }
    const Polynomial<MOD>& operator[](std::size_t node) const{
        return nodes_[node].empty() ? unit_ : nodes_[node];
    }
};

template<int MOD>
class ProductTreeEvaluator{
    using Mint = Modint<MOD>;
    static constexpr bool use_montgomery = convolution_internal::native_ntt_modulus<MOD>;
    using Ring = std::conditional_t<use_montgomery, montgomery_ntt_internal::Residue<MOD>, Mint>;

    const ProductTree<MOD>& tree;
    std::vector<Mint>& weights;
    std::vector<Mint> direct_input;
    std::vector<Ring> transformed, kernel;

    void project_direct(Mint* output, std::size_t count, const Polynomial<MOD>& sibling){
        for(std::size_t i = 0; i < count; ++i){
            Mint value{};
            for(std::size_t j = 0; j < sibling.size(); ++j){
                value += direct_input[i + j] * sibling[sibling.size() - 1 - j];
            }
            output[i] = value;
        }
    }

    void project_ntt(Mint* output, std::size_t count, const Polynomial<MOD>& sibling){
        kernel.assign(transformed.size(), Ring{});
        for(std::size_t i = 0; i < sibling.size(); ++i) kernel[i] = Ring(sibling[i].val());
        convolution_internal::radix_four_transform<MOD>(kernel, false);
        for(std::size_t i = 0; i < kernel.size(); ++i) kernel[i] *= transformed[i];
        convolution_internal::radix_four_transform<MOD>(kernel, true);

        // 折り返す係数は sibling の次数より小さく、取り出す範囲の外にある。
        const std::size_t offset = sibling.size() - 1;
        for(std::size_t i = 0; i < count; ++i){
            if constexpr(use_montgomery) output[i] = Mint::raw(kernel[offset + i].value());
            else output[i] = kernel[offset + i];
        }
    }

    void descend(std::size_t node, std::size_t left, std::size_t right){
        if(right - left == 1) return;
        const std::size_t middle = left + (right - left) / 2;
        const std::size_t last = std::min(right, tree.point_count());
        if(middle < last){
            const auto& left_factor = tree[2 * node];
            const auto& right_factor = tree[2 * node + 1];
            const std::size_t count = last - left;
            const auto length = std::bit_ceil(count);
            auto* first = weights.data() + left;
            auto* second = weights.data() + middle;
            if(count <= 64 || (MOD - 1) % length != 0){
                direct_input.assign(first, first + count);
                project_direct(first, middle - left, right_factor);
                project_direct(second, last - middle, left_factor);
            }else{
                transformed.assign(length, Ring{});
                for(std::size_t i = 0; i < count; ++i) transformed[i] = Ring(first[i].val());
                convolution_internal::radix_four_transform<MOD>(transformed, false);
                project_ntt(first, middle - left, right_factor);
                project_ntt(second, last - middle, left_factor);
            }
            descend(2 * node + 1, middle, right);
        }
        descend(2 * node, left, middle);
    }

public:
    ProductTreeEvaluator(const ProductTree<MOD>& products, std::vector<Mint>& result):
        tree(products), weights(result){}

    void evaluate(){ descend(1, 0, tree.leaf_count()); }
};

template<int MOD>
void evaluate_by_remainders(
    const ProductTree<MOD>& tree,
    std::size_t node,
    std::size_t left,
    std::size_t right,
    const Polynomial<MOD>& polynomial,
    std::vector<Modint<MOD>>& result
){
    if(right - left == 1){
        result[left] = polynomial.empty() ? Modint<MOD>{} : polynomial[0];
        return;
    }
    const auto middle = left + (right - left) / 2;
    evaluate_by_remainders(tree, 2 * node, left, middle,
        polynomial_remainder<MOD>(polynomial, tree[2 * node]), result);
    if(middle < tree.point_count()){
        evaluate_by_remainders(tree, 2 * node + 1, middle, right,
            polynomial_remainder<MOD>(polynomial, tree[2 * node + 1]), result);
    }
}

template<int MOD>
std::vector<Modint<MOD>> evaluate_with_product_tree(
    Polynomial<MOD> polynomial,
    const ProductTree<MOD>& tree
){
    using Mint = Modint<MOD>;
    std::vector<Mint> result(tree.point_count());
    if(result.empty()) return result;
    trim(polynomial);
    if(polynomial.size() >= tree[1].size()){
        polynomial = polynomial_remainder<MOD>(std::move(polynomial), tree[1]);
    }
    if(polynomial.size() <= 1){
        if(!polynomial.empty()) std::fill(result.begin(), result.end(), polynomial[0]);
        return result;
    }

    const std::size_t count = polynomial.size();
    const auto length = std::bit_ceil(count + (count - 1));
    if(!formal_power_series_internal::modulus_is_prime<MOD>() || (MOD - 1) % length != 0){
        evaluate_by_remainders(tree, 1, 0, tree.leaf_count(), polynomial, result);
        return result;
    }
    const Polynomial<MOD> reversed_root(tree[1].rbegin(), tree[1].rbegin() + count);
    const auto reciprocal = fps_inv<MOD>(reversed_root, count);
    std::reverse(polynomial.begin(), polynomial.end());
    auto product = polynomial_multiply<MOD>(polynomial, reciprocal);
    product.resize(count);
    std::reverse_copy(product.begin(), product.end(), result.begin());
    // 重み付き評価の分子を作る積の木に対し、係数の内積を逆向きに伝播する。
    ProductTreeEvaluator<MOD>(tree, result).evaluate();
    return result;
}

} // namespace polynomial_internal

template<int MOD>
std::vector<Modint<MOD>> multipoint_evaluation(
    Polynomial<MOD> polynomial,
    const std::vector<Modint<MOD>>& points
){
    polynomial_internal::trim(polynomial);
    if(polynomial.size() <= 8){
        std::vector<Modint<MOD>> result(points.size());
        for(std::size_t i = 0; i < points.size(); ++i){
            for(auto coefficient = polynomial.rbegin(); coefficient != polynomial.rend(); ++coefficient){
                result[i] = result[i] * points[i] + *coefficient;
            }
        }
        return result;
    }
    const polynomial_internal::ProductTree<MOD> tree(points);
    return polynomial_internal::evaluate_with_product_tree<MOD>(
        std::move(polynomial), tree
    );
}

} // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_MULTIPOINT_EVALUATION_HPP_INCLUDED
