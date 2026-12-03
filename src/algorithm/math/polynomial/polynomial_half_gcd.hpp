#ifndef CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_POLYNOMIAL_HALF_GCD_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_POLYNOMIAL_HALF_GCD_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstddef>
#include <initializer_list>
#include <stdexcept>
#include <utility>

#include "polynomial_division.hpp"

namespace math{

template<int MOD>
struct PolynomialMatrix2x2{
    Polynomial<MOD> top_left;
    Polynomial<MOD> top_right;
    Polynomial<MOD> bottom_left;
    Polynomial<MOD> bottom_right;
};

template<int MOD>
struct PolynomialExtendedGcdResult{
    Polynomial<MOD> gcd;
    Polynomial<MOD> left_coefficient;
    Polynomial<MOD> right_coefficient;
};

namespace polynomial_half_gcd_internal{

template<int MOD>
Polynomial<MOD> negate(Polynomial<MOD> value){
    for(Modint<MOD>& coefficient: value) coefficient = -coefficient;
    polynomial_internal::trim(value);
    return value;
}

template<int MOD>
Polynomial<MOD> high_part(
    const Polynomial<MOD>& value,
    const std::size_t skipped_coefficients
){
    if(skipped_coefficients >= value.size()) return {};
    return Polynomial<MOD>(
        value.begin() + static_cast<std::ptrdiff_t>(skipped_coefficients),
        value.end()
    );
}

template<int MOD>
PolynomialMatrix2x2<MOD> identity_matrix(){
    return {{Modint<MOD>(1)}, {}, {}, {Modint<MOD>(1)}};
}

template<int MOD>
std::size_t common_transform_size(
    std::initializer_list<std::size_t> left_sizes,
    std::initializer_list<std::size_t> right_sizes
){
    const auto [left_min, left_max] = std::minmax_element(left_sizes.begin(), left_sizes.end());
    const auto [right_min, right_max] = std::minmax_element(right_sizes.begin(), right_sizes.end());
    // Share a transform when all products are large and use comparable lengths.
    if(std::min(*left_min, *right_min) <= 64) return 0;
    if(std::max(*left_max, *right_max) >= static_cast<std::size_t>(MOD)) return 0;
    const std::size_t need = *left_max + *right_max - 1;
    if(need >= static_cast<std::size_t>(MOD)) return 0;
    const std::size_t size = std::bit_ceil(need);
    if((MOD - 1) % size != 0 || *left_min + *right_min - 1 <= size / 4) return 0;
    return size;
}

template<int MOD>
Polynomial<MOD> transform_polynomial(const Polynomial<MOD>& value, std::size_t size){
    Polynomial<MOD> spectrum(size);
    std::copy(value.begin(), value.end(), spectrum.begin());
    number_theoretic_transform<MOD>(spectrum);
    return spectrum;
}

template<int MOD>
void recover_polynomial(Polynomial<MOD>& spectrum, std::size_t size){
    number_theoretic_transform<MOD>(spectrum, true);
    spectrum.resize(size);
    polynomial_internal::trim(spectrum);
}

template<int MOD>
PolynomialMatrix2x2<MOD> multiply_matrix(
    const PolynomialMatrix2x2<MOD>& left,
    const PolynomialMatrix2x2<MOD>& right
){
    const auto& [a, b, c, d] = left;
    const auto& [e, f, g, h] = right;
    const std::size_t size = common_transform_size<MOD>(
        {a.size(), b.size(), c.size(), d.size()}, {e.size(), f.size(), g.size(), h.size()}
    );
    if(size != 0){
        const auto e_ntt = transform_polynomial<MOD>(e, size);
        const auto f_ntt = transform_polynomial<MOD>(f, size);
        const auto g_ntt = transform_polynomial<MOD>(g, size);
        const auto h_ntt = transform_polynomial<MOD>(h, size);
        const auto multiply_row = [&](const Polynomial<MOD>& x, const Polynomial<MOD>& y){
            auto first = transform_polynomial<MOD>(x, size);
            auto second = transform_polynomial<MOD>(y, size);
            for(std::size_t i = 0; i < size; ++i){
                const auto x_i = first[i], y_i = second[i];
                first[i] = x_i * e_ntt[i] + y_i * g_ntt[i];
                second[i] = x_i * f_ntt[i] + y_i * h_ntt[i];
            }
            recover_polynomial<MOD>(first, std::max(x.size() + e.size(), y.size() + g.size()) - 1);
            recover_polynomial<MOD>(second, std::max(x.size() + f.size(), y.size() + h.size()) - 1);
            return std::pair(std::move(first), std::move(second));
        };
        auto [top_left, top_right] = multiply_row(a, b);
        auto [bottom_left, bottom_right] = multiply_row(c, d);
        return {std::move(top_left), std::move(top_right), std::move(bottom_left), std::move(bottom_right)};
    }
    return {
        polynomial_add<MOD>(
            polynomial_multiply<MOD>(left.top_left, right.top_left),
            polynomial_multiply<MOD>(left.top_right, right.bottom_left)
        ),
        polynomial_add<MOD>(
            polynomial_multiply<MOD>(left.top_left, right.top_right),
            polynomial_multiply<MOD>(left.top_right, right.bottom_right)
        ),
        polynomial_add<MOD>(
            polynomial_multiply<MOD>(left.bottom_left, right.top_left),
            polynomial_multiply<MOD>(left.bottom_right, right.bottom_left)
        ),
        polynomial_add<MOD>(
            polynomial_multiply<MOD>(left.bottom_left, right.top_right),
            polynomial_multiply<MOD>(left.bottom_right, right.bottom_right)
        )
    };
}

template<int MOD>
std::pair<Polynomial<MOD>, Polynomial<MOD>> multiply_matrix_vector(
    const Polynomial<MOD>& a, const Polynomial<MOD>& b,
    const Polynomial<MOD>& c, const Polynomial<MOD>& d,
    const Polynomial<MOD>& first,
    const Polynomial<MOD>& second
){
    const std::size_t size = common_transform_size<MOD>(
        {a.size(), b.size(), c.size(), d.size()}, {first.size(), second.size()}
    );
    if(size != 0){
        const auto x = transform_polynomial<MOD>(first, size);
        const auto y = transform_polynomial<MOD>(second, size);
        const auto multiply_row = [&](const Polynomial<MOD>& left, const Polynomial<MOD>& right){
            auto product = transform_polynomial<MOD>(left, size);
            const auto rhs = transform_polynomial<MOD>(right, size);
            for(std::size_t i = 0; i < size; ++i){
                product[i] = product[i] * x[i] + rhs[i] * y[i];
            }
            const std::size_t length = std::max(left.size() + first.size(), right.size() + second.size()) - 1;
            recover_polynomial<MOD>(product, length);
            return product;
        };
        return {multiply_row(a, b), multiply_row(c, d)};
    }
    return {
        polynomial_add<MOD>(
            polynomial_multiply<MOD>(a, first),
            polynomial_multiply<MOD>(b, second)
        ),
        polynomial_add<MOD>(
            polynomial_multiply<MOD>(c, first),
            polynomial_multiply<MOD>(d, second)
        )
    };
}

template<int MOD>
std::pair<Polynomial<MOD>, Polynomial<MOD>> apply_matrix(
    const PolynomialMatrix2x2<MOD>& matrix,
    const Polynomial<MOD>& first,
    const Polynomial<MOD>& second
){
    return multiply_matrix_vector<MOD>(
        matrix.top_left, matrix.top_right, matrix.bottom_left, matrix.bottom_right, first, second
    );
}

template<int MOD>
PolynomialMatrix2x2<MOD> half_gcd_recursive(
    const Polynomial<MOD>& first,
    const Polynomial<MOD>& second
){
    const std::size_t target_degree = first.size() / 2;
    if(second.empty() || second.size() - 1 < target_degree){
        return identity_matrix<MOD>();
    }

    const PolynomialMatrix2x2<MOD> first_matrix =
        half_gcd_recursive<MOD>(
            high_part<MOD>(first, target_degree),
            high_part<MOD>(second, target_degree)
        );
    auto [reduced_first, reduced_second] = apply_matrix<MOD>(
        first_matrix, first, second
    );
    if(reduced_second.empty() ||
       reduced_second.size() - 1 < target_degree){
        return first_matrix;
    }

    PolynomialDivModResult<MOD> division = polynomial_divmod<MOD>(
        reduced_first, reduced_second
    );
    const std::size_t shift = 2 * target_degree -
        (reduced_second.size() - 1);
    const PolynomialMatrix2x2<MOD> euclidean_step{
        {}, {Modint<MOD>(1)},
        {Modint<MOD>(1)}, negate<MOD>(std::move(division.quotient))
    };
    const PolynomialMatrix2x2<MOD> second_matrix =
        half_gcd_recursive<MOD>(
            high_part<MOD>(reduced_second, shift),
            high_part<MOD>(division.remainder, shift)
        );
    return multiply_matrix<MOD>(
        multiply_matrix<MOD>(second_matrix, euclidean_step),
        first_matrix
    );
}

template<int MOD>
PolynomialExtendedGcdResult<MOD> gcd_coefficients(
    const Polynomial<MOD>& first,
    const Polynomial<MOD>& second
){
    if(first.empty()) return {second, {}, {Modint<MOD>(1)}};
    if(second.empty()) return {first, {Modint<MOD>(1)}, {}};
    if(first.size() <= second.size()){
        PolynomialDivModResult<MOD> division = polynomial_divmod<MOD>(
            second, first
        );
        auto result = gcd_coefficients<MOD>(first, division.remainder);
        result.left_coefficient = polynomial_add<MOD>(
            result.left_coefficient,
            polynomial_multiply<MOD>(result.right_coefficient, negate<MOD>(std::move(division.quotient)))
        );
        return result;
    }
    const PolynomialMatrix2x2<MOD> reduction =
        half_gcd_recursive<MOD>(first, second);
    auto [reduced_first, reduced_second] = apply_matrix<MOD>(
        reduction, first, second
    );
    auto result = gcd_coefficients<MOD>(reduced_second, reduced_first);
    // Undo the swap and multiply the Bézout row by the reduction matrix.
    auto [left, right] = multiply_matrix_vector<MOD>(
        reduction.top_left, reduction.bottom_left, reduction.top_right, reduction.bottom_right,
        result.right_coefficient, result.left_coefficient
    );
    return {std::move(result.gcd), std::move(left), std::move(right)};
}

} // namespace polynomial_half_gcd_internal

template<int MOD>
std::pair<Polynomial<MOD>, Polynomial<MOD>> apply_polynomial_matrix(
    const PolynomialMatrix2x2<MOD>& matrix,
    const Polynomial<MOD>& first,
    const Polynomial<MOD>& second
){
    return polynomial_half_gcd_internal::apply_matrix<MOD>(
        matrix, first, second
    );
}

template<int MOD>
PolynomialMatrix2x2<MOD> polynomial_half_gcd(
    Polynomial<MOD> first,
    Polynomial<MOD> second
){
    polynomial_internal::trim(first);
    polynomial_internal::trim(second);
    if(first.empty() ||
       (!second.empty() && first.size() <= second.size()))[[unlikely]]{
        throw std::invalid_argument(
            "polynomial_half_gcd requires deg(first) > deg(second)"
        );
    }
    return polynomial_half_gcd_internal::half_gcd_recursive<MOD>(
        first, second
    );
}

template<int MOD>
PolynomialExtendedGcdResult<MOD> polynomial_extended_gcd_half(
    Polynomial<MOD> first,
    Polynomial<MOD> second
){
    polynomial_internal::trim(first);
    polynomial_internal::trim(second);
    if(first.empty() && second.empty()) return {};
    auto result = polynomial_half_gcd_internal::gcd_coefficients<MOD>(first, second);
    const Modint<MOD> inverse_leading = result.gcd.back().inv();
    for(Modint<MOD>& coefficient: result.gcd) coefficient *= inverse_leading;
    for(Modint<MOD>& coefficient: result.left_coefficient){
        coefficient *= inverse_leading;
    }
    for(Modint<MOD>& coefficient: result.right_coefficient){
        coefficient *= inverse_leading;
    }
    polynomial_internal::trim(result.gcd);
    polynomial_internal::trim(result.left_coefficient);
    polynomial_internal::trim(result.right_coefficient);
    return result;
}

template<int MOD>
Polynomial<MOD> polynomial_gcd_half(
    Polynomial<MOD> first,
    Polynomial<MOD> second
){
    return polynomial_extended_gcd_half<MOD>(
        std::move(first), std::move(second)
    ).gcd;
}

} // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_POLYNOMIAL_HALF_GCD_HPP_INCLUDED
