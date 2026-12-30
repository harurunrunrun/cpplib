#ifndef CPPLIB_SRC_ALGORITHM_FFT_TRANSFORM_CONVOLUTION_MOD_2_64_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_FFT_TRANSFORM_CONVOLUTION_MOD_2_64_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

#include "montgomery_ntt.hpp"

inline constexpr std::size_t convolution_mod_2_64_max_input_size = 524288;

namespace convolution_mod_2_64_detail{

inline constexpr std::array<std::uint64_t, 5> primes{
    998244353ULL,
    1004535809ULL,
    985661441ULL,
    943718401ULL,
    935329793ULL,
};

constexpr std::uint64_t power_mod(
    std::uint64_t base,
    std::uint64_t exponent,
    std::uint64_t modulus
){
    std::uint64_t result = 1;
    while(exponent > 0){
        if(exponent & 1U) result = result * base % modulus;
        base = base * base % modulus;
        exponent >>= 1;
    }
    return result;
}

template<int Modulus>
std::vector<std::uint32_t> residue_convolution(
    const std::vector<std::uint64_t>& first,
    const std::vector<std::uint64_t>& second
){
    using Residue = montgomery_ntt_internal::Residue<Modulus>;
    const std::size_t result_size = first.size() + second.size() - 1;
    const std::size_t length = std::bit_ceil(result_size);
    std::vector<Residue> left(length);
    for(std::size_t i = 0; i < first.size(); ++i) left[i] = Residue(first[i]);
    if(&first == &second){
        montgomery_ntt_internal::convolve<Modulus>(left, left);
    }else{
        std::vector<Residue> right(length);
        for(std::size_t i = 0; i < second.size(); ++i) right[i] = Residue(second[i]);
        montgomery_ntt_internal::convolve<Modulus>(left, right);
    }
    std::vector<std::uint32_t> result(result_size);
    for(std::size_t i = 0; i < result_size; ++i) result[i] = left[i].value();
    return result;
}

inline std::vector<std::uint64_t> direct(
    const std::vector<std::uint64_t>& outer, const std::vector<std::uint64_t>& inner
){
    std::vector<std::uint64_t> result(outer.size() + inner.size() - 1);
    for(std::size_t i = 0; i < outer.size(); ++i){
        if(outer[i] == 0) continue;
        for(std::size_t j = 0; j < inner.size(); ++j) result[i + j] += outer[i] * inner[j];
    }
    return result;
}

struct CoefficientBounds{
    std::uint64_t max = 0;
    std::size_t nonzero = 0;
};

inline CoefficientBounds coefficient_bounds(const std::vector<std::uint64_t>& values){
    CoefficientBounds bounds;
    for(const auto value: values){
        bounds.max = std::max(bounds.max, value);
        bounds.nonzero += value != 0;
    }
    return bounds;
}

struct RadixConstants{
    std::array<std::array<std::uint64_t, primes.size()>, primes.size()> modular_weights{};
    std::array<std::uint64_t, primes.size()> inverse{};
    std::array<std::uint64_t, primes.size()> wrapping_weights{};
};

inline constexpr auto radix = []{
    RadixConstants result;
    std::uint64_t wrapping_product = 1;
    for(std::size_t i = 0; i < primes.size(); ++i){
        std::uint64_t product = 1;
        for(std::size_t j = 0; j < i; ++j){
            result.modular_weights[i][j] = product;
            product = product * primes[j] % primes[i];
        }
        result.inverse[i] = power_mod(product, primes[i] - 2, primes[i]);
        result.wrapping_weights[i] = wrapping_product;
        wrapping_product *= primes[i];
    }
    return result;
}();

template<std::uint64_t Modulus = 0, std::size_t... Indices>
std::vector<std::uint64_t> convolve_crt(
    const std::vector<std::uint64_t>& first,
    const std::vector<std::uint64_t>& second,
    std::index_sequence<Indices...>
){
    const std::array<std::vector<std::uint32_t>, sizeof...(Indices)> residues{
        residue_convolution<primes[Indices]>(first, second)...
    };
    std::vector<std::uint64_t> result(residues[0].size());
    for(std::size_t coefficient = 0; coefficient < result.size(); ++coefficient){
        std::array<std::uint64_t, sizeof...(Indices)> digits{};
        const auto fill_digit = [&]<std::size_t Index>(){
            if constexpr(Index == 0){
                digits[0] = residues[0][coefficient];
            }else{
                constexpr std::uint64_t modulus = primes[Index];
                std::uint64_t partial = 0;
                // 各法は 2^30 未満なので、4 項まで積を加えてから剰余を取れる。
                for(std::size_t j = 0; j < Index; ++j){
                    partial += radix.modular_weights[Index][j] * digits[j];
                }
                const std::uint64_t difference =
                    residues[Index][coefficient] + modulus - partial % modulus;
                digits[Index] = difference * radix.inverse[Index] % modulus;
            }
        };
        (fill_digit.template operator()<Indices>(), ...);
        if constexpr(Modulus == 0){
            result[coefficient] = ((radix.wrapping_weights[Indices] * digits[Indices]) + ...);
        }else{
            // Reduce the mixed-radix expansion before it can wrap modulo 2^64.
            unsigned __int128 value = 0;
            for(std::size_t j = digits.size(); j-- > 0;){
                value = (value * primes[j] + digits[j]) % Modulus;
            }
            result[coefficient] = static_cast<std::uint64_t>(value);
        }
    }
    return result;
}

}  // namespace convolution_mod_2_64_detail

inline std::vector<std::uint64_t> convolution_mod_2_64(
    const std::vector<std::uint64_t>& first,
    const std::vector<std::uint64_t>& second
){
    using namespace convolution_mod_2_64_detail;
    if(first.empty() || second.empty()) return {};
    if(first.size() > convolution_mod_2_64_max_input_size
        || second.size() > convolution_mod_2_64_max_input_size)[[unlikely]]{
        throw std::length_error(
            "convolution_mod_2_64 input exceeds its exact CRT bound"
        );
    }

    const auto& shorter = first.size() <= second.size() ? first : second;
    const auto& longer = first.size() <= second.size() ? second : first;
    const std::size_t result_size = first.size() + second.size() - 1;
    if(shorter.size() <= convolution_internal::direct_convolution_threshold){
        return direct(shorter, longer);
    }
    const auto first_bounds = coefficient_bounds(first);
    const auto second_bounds = &first == &second ? first_bounds : coefficient_bounds(second);
    const auto max_product = static_cast<unsigned __int128>(first_bounds.max) * second_bounds.max;
    if(max_product == 0) return std::vector<std::uint64_t>(result_size);
    const auto term_limit = std::min(first_bounds.nonzero, second_bounds.nonzero);

    // 法の積が係数上限を超えれば、一意に復元できる。上限の積は作らずに比較する。
    unsigned __int128 modulus_product = 1;
    std::size_t count = 1;
    for(; count < primes.size(); ++count){
        modulus_product *= primes[count - 1];
        if(max_product <= (modulus_product - 1) / term_limit) break;
    }
    const std::uint64_t first_work = std::uint64_t(first_bounds.nonzero) * second.size();
    const std::uint64_t second_work = std::uint64_t(second_bounds.nonzero) * first.size();
    const std::uint64_t direct_work = std::uint64_t(result_size) * count * 32;
    if(std::min(first_work, second_work) <= direct_work){
        return first_work <= second_work ? direct(first, second) : direct(second, first);
    }
    switch(count){
        case 1: return convolve_crt(first, second, std::make_index_sequence<1>{});
        case 2: return convolve_crt(first, second, std::make_index_sequence<2>{});
        case 3: return convolve_crt(first, second, std::make_index_sequence<3>{});
        case 4: return convolve_crt(first, second, std::make_index_sequence<4>{});
        default: return convolve_crt(first, second, std::make_index_sequence<5>{});
    }
}

#endif  // CPPLIB_SRC_ALGORITHM_FFT_TRANSFORM_CONVOLUTION_MOD_2_64_HPP_INCLUDED
