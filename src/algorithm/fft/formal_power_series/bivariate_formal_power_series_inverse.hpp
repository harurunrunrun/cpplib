#ifndef CPPLIB_SRC_ALGORITHM_FFT_FORMAL_POWER_SERIES_BIVARIATE_FORMAL_POWER_SERIES_INVERSE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_FFT_FORMAL_POWER_SERIES_BIVARIATE_FORMAL_POWER_SERIES_INVERSE_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <vector>

#include "../transform/montgomery_ntt.hpp"

namespace bivariate_formal_power_series_inverse_detail{

template<int MOD>
using Matrix = std::vector<std::vector<Modint<MOD>>>;

inline std::size_t transform_size(std::size_t required){
    std::size_t result = 1;
    while(result < required){
        if(result > std::numeric_limits<std::size_t>::max() / 2)[[unlikely]]{
            throw std::length_error("bivariate transform size overflow");
        }
        result *= 2;
    }
    return result;
}

template<int MOD>
inline constexpr bool use_montgomery = convolution_internal::native_ntt_modulus<MOD>;

template<int MOD>
using Ring = std::conditional_t<use_montgomery<MOD>,
    montgomery_ntt_internal::Residue<MOD>, Modint<MOD>>;

template<int MOD>
void transform_2d(
    std::vector<Ring<MOD>>& values,
    std::size_t row_count,
    std::size_t column_count,
    bool inverse
){
    const auto validate_length = [](std::size_t length){
        if(length > static_cast<std::size_t>(std::numeric_limits<int>::max())
            || static_cast<std::size_t>(MOD - 1) % length != 0)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: invalid bivariate transform size"
            );
        }
    };
    validate_length(row_count);
    validate_length(column_count);
    if constexpr(MOD > 1){
        if(row_count == 1 || column_count == 1){
            convolution_internal::radix_four_transform<MOD>(values, inverse);
            return;
        }
        std::vector<Ring<MOD>> row_buffer(column_count);
        for(std::size_t row = 0; row < row_count; ++row){
            auto* data = values.data() + row * column_count;
            std::copy_n(data, column_count, row_buffer.begin());
            convolution_internal::radix_four_transform<MOD>(row_buffer, inverse);
            std::copy(row_buffer.begin(), row_buffer.end(), data);
        }
        const auto& roots = inverse
            ? convolution_internal::transform_roots<MOD, Ring<MOD>, true>()
            : convolution_internal::transform_roots<MOD, Ring<MOD>, false>();
        for(std::size_t index = 1, reversed = 0; index < row_count; ++index){
            std::size_t bit = row_count >> 1;
            while(reversed & bit){
                reversed ^= bit;
                bit >>= 1;
            }
            reversed ^= bit;
            if(index < reversed){
                auto* first = values.data() + index * column_count;
                std::swap_ranges(first, first + column_count,
                    values.data() + reversed * column_count);
            }
        }
        for(std::size_t length = 2; length <= row_count; length <<= 1){
            const auto step = roots[std::countr_zero(length)];
            const std::size_t half = length >> 1;
            for(std::size_t block = 0; block < row_count; block += length){
                Ring<MOD> factor{1};
                for(std::size_t offset = 0; offset < half; ++offset){
                    auto* first = values.data() + (block + offset) * column_count;
                    auto* second = first + half * column_count;
                    for(std::size_t column = 0; column < column_count; ++column){
                        const auto left = first[column];
                        const auto right = second[column] * factor;
                        first[column] = left + right;
                        second[column] = left - right;
                    }
                    factor *= step;
                }
            }
        }
        if(inverse){
            const auto scale = Ring<MOD>(row_count).inv();
            for(auto& coefficient: values) coefficient *= scale;
        }
    }
}

template<int MOD, bool ExtendRows>
void extend_inverse(
    const Matrix<MOD>& series,
    Matrix<MOD>& inverse,
    std::size_t next
){
    const std::size_t old = ExtendRows ? inverse.size() : inverse.front().size();
    const std::size_t width = ExtendRows ? inverse.front().size() : inverse.size();
    const std::size_t rows = transform_size(next);
    const std::size_t columns = transform_size(width + (width - 1));
    if(rows > std::numeric_limits<std::size_t>::max() / columns)[[unlikely]]{
        throw std::length_error("bivariate transform storage overflow");
    }
    const auto pack = [columns](const Matrix<MOD>& input, std::size_t height,
        std::size_t width, std::vector<Ring<MOD>>& output){
        for(std::size_t row = 0; row < height; ++row){
            for(std::size_t column = 0; column < width; ++column){
                const auto& coefficient = ExtendRows ? input[row][column] : input[column][row];
                output[row * columns + column] = Ring<MOD>(coefficient.val());
            }
        }
    };
    std::vector<Ring<MOD>> current(rows * columns), work(rows * columns);
    pack(inverse, old, width, current);
    pack(series, next, width, work);
    transform_2d<MOD>(current, rows, columns, false);
    transform_2d<MOD>(work, rows, columns, false);
    for(std::size_t index = 0; index < work.size(); ++index) work[index] *= current[index];
    transform_2d<MOD>(work, rows, columns, true);

    // 循環畳み込みで折り返すのは次数 old 未満だけ。必要な誤差の上半分を取り出す。
    const std::size_t added = next - old;
    for(std::size_t row = 0; row < added; ++row){
        auto* destination = work.data() + row * columns;
        const auto* source = work.data() + (row + old) * columns;
        for(std::size_t column = 0; column < width; ++column){
            destination[column] = Ring<MOD>{} - source[column];
        }
        std::fill(destination + width, destination + columns, Ring<MOD>{});
    }
    std::fill(work.begin() + added * columns, work.end(), Ring<MOD>{});
    transform_2d<MOD>(work, rows, columns, false);
    for(std::size_t index = 0; index < work.size(); ++index) work[index] *= current[index];
    transform_2d<MOD>(work, rows, columns, true);

    if constexpr(ExtendRows) inverse.resize(next, std::vector<Modint<MOD>>(width));
    else for(auto& row: inverse) row.resize(next);
    for(std::size_t row = 0; row < added; ++row){
        for(std::size_t column = 0; column < width; ++column){
            const auto& coefficient = work[row * columns + column];
            auto& destination = ExtendRows ? inverse[row + old][column] : inverse[column][row + old];
            if constexpr(use_montgomery<MOD>) destination = Modint<MOD>::raw(coefficient.value());
            else destination = coefficient;
        }
    }
}

template<int MOD>
void validate(const Matrix<MOD>& series){
    if(series.empty() || series.front().empty())[[unlikely]]{
        throw std::invalid_argument(
            "bivariate formal power series must be nonempty"
        );
    }
    const std::size_t column_count = series.front().size();
    for(const auto& row: series){
        if(row.size() != column_count)[[unlikely]]{
            throw std::invalid_argument(
                "bivariate formal power series must be rectangular"
            );
        }
    }
    if(series[0][0] == Modint<MOD>{})[[unlikely]]{
        throw std::domain_error(
            "bivariate formal power series constant term is zero"
        );
    }
}

}  // namespace bivariate_formal_power_series_inverse_detail

template<int MOD>
std::vector<std::vector<Modint<MOD>>>
bivariate_formal_power_series_inverse(
    const std::vector<std::vector<Modint<MOD>>>& series
){
    using namespace bivariate_formal_power_series_inverse_detail;
    validate(series);
    const std::size_t row_count = series.size();
    const std::size_t column_count = series.front().size();
    Matrix<MOD> inverse{{series[0][0].inv()}};
    while(inverse.front().size() < column_count){
        const auto next = std::min(column_count, 2 * inverse.front().size());
        extend_inverse<MOD, false>(series, inverse, next);
    }
    while(inverse.size() < row_count){
        const auto next = std::min(row_count, 2 * inverse.size());
        extend_inverse<MOD, true>(series, inverse, next);
    }
    return inverse;
}

#endif  // CPPLIB_SRC_ALGORITHM_FFT_FORMAL_POWER_SERIES_BIVARIATE_FORMAL_POWER_SERIES_INVERSE_HPP_INCLUDED
