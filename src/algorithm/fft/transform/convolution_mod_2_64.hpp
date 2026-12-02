#ifndef CPPLIB_SRC_ALGORITHM_FFT_TRANSFORM_CONVOLUTION_MOD_2_64_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_FFT_TRANSFORM_CONVOLUTION_MOD_2_64_HPP_INCLUDED

#include <algorithm>
#include <array>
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
    using Mint = Modint<Modulus>;
    std::vector<Mint> left(first.size()), right(second.size());
    for(std::size_t i = 0; i < first.size(); ++i){
        left[i] = Mint::raw(static_cast<int>(first[i] % Modulus));
    }
    for(std::size_t i = 0; i < second.size(); ++i){
        right[i] = Mint::raw(static_cast<int>(second[i] % Modulus));
    }
    const std::vector<Mint> product = fast_convolution_ntt<Modulus>(left, right);
    std::vector<std::uint32_t> result(product.size());
    for(std::size_t i = 0; i < product.size(); ++i) result[i] = product[i].val();
    return result;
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

template<std::size_t... Indices>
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
        result[coefficient] = ((radix.wrapping_weights[Indices] * digits[Indices]) + ...);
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
        std::vector<std::uint64_t> result(result_size);
        for(std::size_t i = 0; i < shorter.size(); ++i){
            for(std::size_t j = 0; j < longer.size(); ++j){
                result[i + j] += shorter[i] * longer[j];
            }
        }
        return result;
    }
    const auto max_first = *std::max_element(first.begin(), first.end());
    const auto max_second = *std::max_element(second.begin(), second.end());
    const auto max_product = static_cast<unsigned __int128>(max_first) * max_second;
    if(max_product == 0) return std::vector<std::uint64_t>(result_size);

    // 法の積が係数上限を超えれば、一意に復元できる。上限の積は作らずに比較する。
    unsigned __int128 modulus_product = 1;
    std::size_t count = 1;
    for(; count < primes.size(); ++count){
        modulus_product *= primes[count - 1];
        if(max_product <= (modulus_product - 1) / shorter.size()) break;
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
