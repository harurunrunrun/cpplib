#ifndef CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MODULAR_HARMONIC_NUMBER_MOD_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MODULAR_HARMONIC_NUMBER_MOD_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../../fft/transform/convolution_mod_2_64.hpp"
#include "../../polynomial/polynomial_geometric_sequence.hpp"
#include "../arithmetic/basic_number_theory.hpp"

namespace math{
namespace harmonic_number_mod_detail{

// (1 - X)^p modulo X^m - 1 and p^2, with m a power of two.
template<int P>
std::vector<std::uint64_t> binomial_power(int m){
    constexpr std::uint64_t mod = std::uint64_t(P) * P;
    std::vector<std::uint64_t> a(m);
    a[0] = 1;
    a[1] = mod - 1;
    for(unsigned bit = std::bit_floor(static_cast<unsigned>(P)) >> 1; bit; bit >>= 1){
        // m <= 1024, so each coefficient is below 2^134, within the five-prime CRT range.
        const auto square = convolution_mod_2_64_detail::convolve_crt<mod>(
            a, a, std::make_index_sequence<5>{}
        );
        for(int i = 0; i < m - 1; ++i) a[i] = (square[i] + square[i + m]) % mod;
        a.back() = square[m - 1];
        if(P & bit){
            const auto last = a.back();
            for(int i = m - 1; i > 0; --i) a[i] = (a[i] + mod - a[i - 1]) % mod;
            a[0] = (a[0] + mod - last) % mod;
        }
    }
    return a;
}

// Reduce (1 - X^p - (1 - X)^p) / p modulo X^m - 1 to group 1/i by i mod m.
template<int P, int M>
Polynomial<P> bucket_prefix(){
    using Mint = Modint<P>;
    Polynomial<P> sums(M);
    if constexpr((P - 1) % M == 0){
        constexpr long long mod = 1LL * P * P;
        const Mint root = Mint(convolution_internal::primitive_root<P>()).pow((P - 1) / M);
        Mint point = 1;
        for(auto& value: sums){
            const int x = point.val();
            value = (1 - pow_mod(x, P, mod) - pow_mod(1 - x, P, mod)) / P;
            point *= root;
        }
        number_theoretic_transform(sums, true);
    }else{
        const auto power = binomial_power<P>(M);
        for(int i = 0; i < M; ++i){
            sums[i] = ((i == 0) - (i == P % M) - static_cast<long long>(power[i])) / P;
        }
    }

    // For floor(i*m/p) = j, i*m mod p runs through the class -j*p mod m.
    Polynomial<P> prefix(M + 1);
    for(int j = 0, r = 0; j < M; ++j){
        prefix[j + 1] = prefix[j] + Mint(M) * sums[r];
        r = (r + M - P % M) % M;
    }
    return prefix;
}

template<int P>
Modint<P> interval_sum(int first, int length){
    using Mint = Modint<P>;
    Mint product = 1, derivative = 0;
    if(length >= 64){
        int block = 1;
        while(block * block < length) block *= 2;
        const int count = length / block;
        const Mint inverse_block = Mint(block).inv();

        // Samples of F_k(x) = x(x+1)...(x+k-1) and F'_k at x = first + i*block.
        Polynomial<P> f{first, first + block}, df{1, 1};
        for(int k = 1; k < block; k *= 2){
            const int size = 2 * k == block ? count : 2 * k + 1;
            const Mint shift = Mint(k) * inverse_block;
            const auto g = polynomial_shift_samples<P>(f, shift, size);
            const auto dg = polynomial_shift_samples<P>(df, shift, size);
            if(size > k + 1){
                for(auto* samples: {&f, &df}){
                    const auto extra = polynomial_shift_samples<P>(*samples, k + 1, size - k - 1);
                    samples->insert(samples->end(), extra.begin(), extra.end());
                }
            }
            for(int i = 0; i < size; ++i){
                df[i] = df[i] * g[i] + f[i] * dg[i];
                f[i] *= g[i];
            }
        }
        for(int i = 0; i < count; ++i){
            derivative = derivative * f[i] + product * df[i];
            product *= f[i];
        }
        first += count * block;
        length %= block;
    }
    for(int i = 0; i < length; ++i){
        derivative = derivative * Mint(first + i) + product;
        product *= Mint(first + i);
    }
    // The logarithmic derivative of the product is the sum of the reciprocals.
    return derivative / product;
}

} // namespace harmonic_number_mod_detail

// QCFium, https://codeforces.com/blog/entry/160387
template<int MOD>
Modint<MOD> harmonic_number_mod(long long n){
    static_assert(MOD >= 2);
    if(n < 0 || n >= MOD){
        throw std::out_of_range("harmonic_number_mod requires 0 <= n < MOD");
    }
    if constexpr(MOD != 2) n = std::min(n, MOD - 1 - n);
    if(n <= 1) return Modint<MOD>(n);
    constexpr int m = []{
        int size = 1;
        while(8LL * size * size * size <= MOD) size *= 2;
        return size;
    }();
    const int bucket = n * m / MOD;
    const int start = 1LL * bucket * MOD / m;
    auto result = harmonic_number_mod_detail::interval_sum<MOD>(start + 1, n - start);
    if(bucket > 0){
        static const auto prefix = harmonic_number_mod_detail::bucket_prefix<MOD, m>();
        result += prefix[bucket];
    }
    return result;
}

} // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MODULAR_HARMONIC_NUMBER_MOD_HPP_INCLUDED
