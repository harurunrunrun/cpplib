#ifndef CPPLIB_SRC_ALGORITHM_FFT_MIN_PLUS_MIN_PLUS_CONVOLUTION_SMAWK_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_FFT_MIN_PLUS_MIN_PLUS_CONVOLUTION_SMAWK_HPP_INCLUDED

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

#include "min_plus_convolution.hpp"
#include "../../other/utility/smawk.hpp"

template<std::signed_integral T>
std::vector<T> min_plus_convolution_convex_arbitrary_smawk(
    const std::vector<T>& convex,
    const std::vector<T>& arbitrary
){
    static_assert(sizeof(T) <= sizeof(long long));
    if(convex.empty() || arbitrary.empty()) return {};
    if(!is_discrete_convex(convex))[[unlikely]]{
        throw std::invalid_argument(
            "min_plus_convolution_convex_arbitrary_smawk requires a convex first sequence"
        );
    }
    if(convex.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
       arbitrary.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
       convex.size() + arbitrary.size() - 1 >
           static_cast<std::size_t>(std::numeric_limits<int>::max()))[[unlikely]]{
        throw std::length_error(
            "min-plus convolution input is too large for SMAWK indices"
        );
    }

    const auto checked = [](__int128_t value){
        if(value < static_cast<__int128_t>(std::numeric_limits<T>::min()) ||
           static_cast<__int128_t>(std::numeric_limits<T>::max()) < value){
            throw std::overflow_error(
                "min-plus convolution result is outside the value type"
            );
        }
        return static_cast<T>(value);
    };
    if(convex.size() == 1 || arbitrary.size() == 1){
        const auto& values = convex.size() == 1 ? arbitrary : convex;
        const T constant = convex.size() == 1 ? convex.front() : arbitrary.front();
        std::vector<T> result;
        result.reserve(values.size());
        for(T value: values) result.push_back(checked(static_cast<__int128_t>(value) + constant));
        return result;
    }

    const int convex_size = static_cast<int>(convex.size());
    const int arbitrary_size = static_cast<int>(arbitrary.size());
    const int output_size = (convex_size - 1) + arbitrary_size;

    struct Score{
        int padding_distance;
        __int128_t sum;
        bool operator<(const Score& other) const{
            if(padding_distance != other.padding_distance){
                return padding_distance < other.padding_distance;
            }
            return sum < other.sum;
        }
    };
    const std::vector<int> minima = smawk_row_minima(
        output_size,
        arbitrary_size,
        [&](int row, int candidate){
            const int convex_index = row - candidate;
            const __int128_t addend = arbitrary[candidate];
            // Each padding step dominates the full range of finite sums.
            if(convex_index < 0){
                return Score{-convex_index, convex.front() + addend};
            }
            if(convex_size <= convex_index){
                return Score{convex_index - convex_size + 1, convex.back() + addend};
            }
            return Score{0, convex[convex_index] + addend};
        }
    );

    std::vector<T> result(static_cast<std::size_t>(output_size));
    for(int index = 0; index < output_size; ++index){
        const int candidate = minima[static_cast<std::size_t>(index)];
        const int convex_index = index - candidate;
        if(convex_index < 0 || convex_size <= convex_index)[[unlikely]]{
            throw std::logic_error("SMAWK returned a padded min-plus candidate");
        }
        const __int128_t value =
            static_cast<__int128_t>(convex[static_cast<std::size_t>(convex_index)]) +
            arbitrary[static_cast<std::size_t>(candidate)];
        result[static_cast<std::size_t>(index)] = checked(value);
    }
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_FFT_MIN_PLUS_MIN_PLUS_CONVOLUTION_SMAWK_HPP_INCLUDED
