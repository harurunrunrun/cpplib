#ifndef CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_SET_POWER_SERIES_COMPOSITION_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_SET_POWER_SERIES_COMPOSITION_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

#include "subset_convolution.hpp"

namespace set_power_series_composition_detail{

template<class T>
inline constexpr bool fixed_modular_coefficients = false;

template<int MOD>
inline constexpr bool fixed_modular_coefficients<Modint<MOD>> = true;

template<int MOD>
inline constexpr bool fixed_modular_coefficients<FastModint<MOD>> = true;

template<class T>
bool only_singleton_terms(const std::vector<T>& series){
    for(std::size_t subset = 3; subset < series.size(); ++subset){
        if(!std::has_single_bit(subset) && !(series[subset] == T{})) return false;
    }
    return true;
}

template<class T>
std::vector<T> singleton_products(const std::vector<T>& series){
    std::vector<T> products(series.size());
    products[0] = T{1};
    for(std::size_t subset = 1; subset < series.size(); ++subset){
        const std::size_t bit = std::size_t{1} << std::countr_zero(subset);
        products[subset] = products[subset ^ bit] * series[bit];
    }
    return products;
}

template<class T>
void add_rank_convolution(T* target, const T* left, const T* right,
                          std::size_t left_rank, std::size_t right_rank){
    for(std::size_t i = 0; i <= left_rank; ++i){
        for(std::size_t j = 0; i + j <= right_rank; ++j){
            target[i + j + 1] += left[i] * right[j];
        }
    }
}

template<int MOD>
void add_rank_convolution(Modint<MOD>* target, const Modint<MOD>* left,
                          const Modint<MOD>* right,
                          std::size_t left_rank, std::size_t right_rank){
    if constexpr(MOD > 1){
        constexpr std::uint64_t maximum = MOD - 1;
        constexpr std::uint64_t block =
            (std::numeric_limits<std::uint64_t>::max() - maximum) / (maximum * maximum);
        if(left_rank < block){
            // The right rank is bounded by the bit count of a subset index.
            std::array<std::uint64_t, std::numeric_limits<std::size_t>::digits> sums;
            for(std::size_t rank = 0; rank <= right_rank; ++rank){
                sums[rank] = target[rank + 1].val();
            }
            for(std::size_t i = 0; i <= left_rank; ++i){
                const auto coefficient = static_cast<std::uint64_t>(left[i].val());
                for(std::size_t j = 0; i + j <= right_rank; ++j){
                    sums[i + j] += coefficient * right[j].val();
                }
            }
            for(std::size_t rank = 0; rank <= right_rank; ++rank){
                target[rank + 1] = Modint<MOD>::raw(static_cast<int>(sums[rank] % MOD));
            }
            return;
        }
        for(std::size_t rank = 0; rank <= right_rank; ++rank){
            std::uint64_t value = target[rank + 1].val();
            const auto length = std::min(rank, left_rank) + 1;
            for(std::size_t i = 0; i < length;){
                const auto end = i + std::min<std::uint64_t>(length - i, block);
                for(; i < end; ++i){
                    value += static_cast<std::uint64_t>(left[i].val()) * right[rank - i].val();
                }
                value %= MOD;
            }
            target[rank + 1] = Modint<MOD>::raw(static_cast<int>(value));
        }
    }
}

inline std::size_t validate_series_size(std::size_t size){
    if(size == 0 || !std::has_single_bit(size))[[unlikely]]{
        throw std::invalid_argument(
            "set power series size must be a nonempty power of two"
        );
    }
    return std::bit_width(size) - 1;
}

template<class T>
std::vector<T> transposed_subset_product(
    const std::vector<T>& multiplier,
    std::vector<T> weights
){
    std::reverse(weights.begin(), weights.end());
    weights = subset_convolution(weights, multiplier);
    std::reverse(weights.begin(), weights.end());
    return weights;
}

template<class T>
std::vector<T> factorials(std::size_t maximum){
    std::vector<T> result(maximum + 1, T{1});
    for(std::size_t value = 1; value <= maximum; ++value){
        result[value] = result[value - 1]
            * T{static_cast<long long>(value)};
    }
    return result;
}

template<class T>
std::vector<T> inverse_factorials(const std::vector<T>& factorial){
    std::vector<T> result(factorial.size(), T{1});
    if(factorial.empty()) return result;
    result.back() = T{1} / factorial.back();
    for(std::size_t value = factorial.size() - 1; value > 0; --value){
        result[value - 1] = result[value]
            * T{static_cast<long long>(value)};
    }
    return result;
}

} // namespace set_power_series_composition_detail

template<class T>
std::vector<T> compose_exponential_generating_function_set_power_series(
    const std::vector<T>& exponential_coefficients,
    const std::vector<T>& series
){
    using namespace set_power_series_composition_detail;
    const std::size_t bit_count = validate_series_size(series.size());
    if(exponential_coefficients.size() != bit_count + 1)[[unlikely]]{
        throw std::invalid_argument(
            "exponential coefficient count must equal bit count plus one"
        );
    }
    if(!(series[0] == T{}))[[unlikely]]{
        throw std::domain_error(
            "EGF composition requires zero empty-set coefficient"
        );
    }
    if(bit_count >= std::numeric_limits<std::size_t>::digits)[[unlikely]]{
        throw std::length_error("set power series bit count is too large");
    }

    std::size_t degree = bit_count;
    while(degree != 0 && exponential_coefficients[degree] == T{}) --degree;
    if(degree <= 1){
        std::vector<T> result(series.size());
        result[0] = exponential_coefficients[0];
        if(degree == 1){
            for(std::size_t subset = 1; subset < series.size(); ++subset){
                result[subset] = series[subset] * exponential_coefficients[1];
            }
        }
        return result;
    }
    if constexpr(fixed_modular_coefficients<T>){
        if(only_singleton_terms(series)){
            auto result = singleton_products(series);
            for(std::size_t subset = 0; subset < series.size(); ++subset){
                result[subset] *= exponential_coefficients[std::popcount(subset)];
            }
            return result;
        }
    }
    const std::size_t first_level = bit_count - degree;
    std::vector<unsigned char> ranks(series.size());
    for(std::size_t subset = 1; subset < series.size(); ++subset){
        ranks[subset] = static_cast<unsigned char>(ranks[subset >> 1] + (subset & 1));
    }
    std::vector<std::vector<T>> levels(bit_count + 1);
    for(std::size_t level = first_level; level <= bit_count; ++level){
        const std::size_t subset_count = std::size_t{1} << level;
        if(subset_count > levels[level].max_size() / (level + 1)){
            throw std::length_error("set power series workspace is too large");
        }
        levels[level].resize(subset_count * (level + 1));
        levels[level][0] = exponential_coefficients[bit_count - level];
    }

    std::vector<T> slice;
    for(std::size_t dimension = 0; dimension < bit_count; ++dimension){
        const std::size_t half = std::size_t{1} << dimension;
        const std::size_t width = dimension + 1;
        slice.assign(half * width, T{});
        for(std::size_t subset = 0; subset < half; ++subset){
            slice[subset * width + ranks[subset]] = series[half + subset];
        }
        for(std::size_t flag = 1; flag < half; flag <<= 1){
            for(std::size_t block = 0; block < half; block += flag << 1){
                for(std::size_t subset = block; subset < block + flag; ++subset){
                    const auto* from = slice.data() + subset * width;
                    auto* to = slice.data() + (subset + flag) * width;
                    for(std::size_t rank = 0; rank <= ranks[subset]; ++rank) to[rank] += from[rank];
                }
            }
        }
        for(std::size_t level = std::max(first_level, dimension + 1); level <= bit_count; ++level){
            const auto count = half * (level + 1);
            std::copy_n(levels[level].begin(), count, levels[level].begin() + count);
        }
        for(std::size_t level = std::max(first_level, dimension); level < bit_count; ++level){
            for(std::size_t subset = 0; subset < half; ++subset){
                add_rank_convolution(
                    levels[level + 1].data() + (half + subset) * (level + 2),
                    slice.data() + subset * width,
                    levels[level].data() + subset * (level + 1),
                    ranks[subset], level
                );
            }
        }
    }

    const std::size_t width = bit_count + 1;
    auto& composed = levels[bit_count];
    for(std::size_t flag = 1; flag < series.size(); flag <<= 1){
        for(std::size_t block = 0; block < series.size(); block += flag << 1){
            for(std::size_t subset = block; subset < block + flag; ++subset){
                const auto* from = composed.data() + subset * width;
                auto* to = composed.data() + (subset + flag) * width;
                for(std::size_t rank = ranks[subset] + 1; rank < width; ++rank) to[rank] -= from[rank];
            }
        }
    }
    std::vector<T> result(series.size());
    for(std::size_t subset = 0; subset < series.size(); ++subset){
        result[subset] = composed[subset * width + ranks[subset]];
    }
    return result;
}

template<class T>
std::vector<T> polynomial_composite_set_power_series(
    const std::vector<T>& polynomial,
    const std::vector<T>& series
){
    using namespace set_power_series_composition_detail;
    const std::size_t bit_count = validate_series_size(series.size());
    const T constant = series[0];
    std::vector<T> shifted_coefficients(bit_count + 1);
    const bool need_shift = !(constant == T{});
    if(need_shift){
        for(auto iterator = polynomial.rbegin(); iterator != polynomial.rend(); ++iterator){
            for(std::size_t degree = bit_count; degree > 0; --degree){
                shifted_coefficients[degree] = shifted_coefficients[degree] * constant
                    + shifted_coefficients[degree - 1];
            }
            shifted_coefficients[0] = shifted_coefficients[0] * constant + *iterator;
        }
    }else{
        std::copy_n(polynomial.begin(), std::min(polynomial.size(), shifted_coefficients.size()),
            shifted_coefficients.begin());
    }
    const std::vector<T> factorial = factorials<T>(bit_count);
    for(std::size_t degree = 0; degree <= bit_count; ++degree){
        shifted_coefficients[degree] *= factorial[degree];
    }
    if(!need_shift){
        return compose_exponential_generating_function_set_power_series(shifted_coefficients, series);
    }
    std::vector<T> zero_constant_series = series;
    zero_constant_series[0] = T{};
    return compose_exponential_generating_function_set_power_series(
        shifted_coefficients,
        zero_constant_series
    );
}

template<class T>
std::vector<T> set_power_series_power_projection(
    const std::vector<T>& series,
    const std::vector<T>& weights,
    std::size_t output_count
){
    using namespace set_power_series_composition_detail;
    const std::size_t bit_count = validate_series_size(series.size());
    if(weights.size() != series.size())[[unlikely]]{
        throw std::invalid_argument(
            "set power series and weight arrays must have equal sizes"
        );
    }
    if(output_count == 0) return {};
    if(output_count == 1) return {weights[0]};
    if constexpr(fixed_modular_coefficients<T>){
        if(output_count == 2){
            T projection{};
            for(std::size_t subset = 0; subset < series.size(); ++subset){
                projection += weights[subset] * series[subset];
            }
            return {weights[0], projection};
        }
    }

    const T constant = series[0];
    const auto projection_degree = std::min(bit_count, output_count - 1);
    std::vector<T> exponential_projection(projection_degree + 1);
    bool singleton_terms = false;
    if constexpr(fixed_modular_coefficients<T>) singleton_terms = only_singleton_terms(series);
    if(singleton_terms){
        const auto products = singleton_products(series);
        for(std::size_t subset = 0; subset < series.size(); ++subset){
            const auto rank = static_cast<std::size_t>(std::popcount(subset));
            if(rank <= projection_degree) exponential_projection[rank] += weights[subset] * products[subset];
        }
    }else{
        std::vector<T> current_weights = weights;
        exponential_projection[0] = current_weights[0];
        for(std::size_t step = 0; step < projection_degree; ++step){
            const std::size_t current_bit_count = bit_count - step;
            const std::size_t next_size =
                std::size_t{1} << (current_bit_count - 1);
            std::vector<T> next_weights(next_size);
            for(std::size_t dimension = 0;
                dimension < current_bit_count;
                ++dimension){
                const std::size_t block_size = std::size_t{1} << dimension;
                std::vector<T> multiplier(
                    series.begin()
                        + static_cast<std::ptrdiff_t>(block_size),
                    series.begin()
                        + static_cast<std::ptrdiff_t>(block_size << 1)
                );
                std::vector<T> block_weights(
                    current_weights.begin()
                        + static_cast<std::ptrdiff_t>(block_size),
                    current_weights.begin()
                        + static_cast<std::ptrdiff_t>(block_size << 1)
                );
                const std::vector<T> contribution =
                    transposed_subset_product(
                        multiplier,
                        std::move(block_weights)
                    );
                for(std::size_t index = 0;
                    index < contribution.size();
                    ++index){
                    next_weights[index] += contribution[index];
                }
            }
            current_weights = std::move(next_weights);
            exponential_projection[step + 1] = current_weights[0];
        }
    }

    if constexpr(requires { static_cast<bool>(constant == T{}); }){
        if(constant == T{}){
            std::vector<T> result(output_count);
            T factorial{1};
            for(std::size_t degree = 0; degree <= projection_degree; ++degree){
                result[degree] = exponential_projection[degree] * factorial;
                factorial *= T{static_cast<long long>(degree + 1)};
            }
            return result;
        }
    }
    const std::size_t factorial_limit = output_count - 1;
    const std::vector<T> factorial = factorials<T>(factorial_limit);
    const std::vector<T> inverse_factorial =
        inverse_factorials(factorial);
    std::vector<T> constant_kernel(output_count);
    T constant_power{1};
    for(std::size_t degree = 0; degree < output_count; ++degree){
        constant_kernel[degree] =
            constant_power * inverse_factorial[degree];
        constant_power *= constant;
    }

    std::vector<T> result(output_count);
    for(std::size_t degree = 0; degree < output_count; ++degree){
        T value{};
        const std::size_t last =
            std::min(projection_degree, degree);
        for(std::size_t used = 0; used <= last; ++used){
            value += exponential_projection[used]
                * constant_kernel[degree - used];
        }
        result[degree] = value * factorial[degree];
    }
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_SET_POWER_SERIES_COMPOSITION_HPP_INCLUDED
