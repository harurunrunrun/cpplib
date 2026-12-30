#ifndef CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MODULAR_HARMONIC_NUMBER_MOD_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MODULAR_HARMONIC_NUMBER_MOD_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstdint>
#include <cstdlib>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../../fft/transform/convolution_mod_2_64.hpp"
#include "../../polynomial/polynomial_geometric_sequence.hpp"
#include "../arithmetic/basic_number_theory.hpp"

namespace math{
namespace harmonic_number_mod_detail{

// (1 - X)^p modulo X^m - 1 and p^2. The denominator m need not be a power of two.
template<int P>
std::vector<std::uint64_t> binomial_power(int m){
    constexpr std::uint64_t mod = std::uint64_t(P) * P;
    std::vector<std::uint64_t> a(m), next(m);
    a[0] = 1;
    a[1] = mod - 1;
    for(unsigned bit = std::bit_floor(static_cast<unsigned>(P)) >> 1; bit; bit >>= 1){
        if(m <= 128){
            // Pair equal products and fold degree d + m into degree d.
            for(int d = 0; d < 2 * m - 1; ++d){
                unsigned __int128 sum = 0;
                for(int i = std::max(0, d - m + 1); 2 * i < d; ++i){
                    sum += static_cast<unsigned __int128>(a[i]) * a[d - i];
                    // With 62-bit residues, reduce every eight pairs before doubling.
                    if constexpr(P > (1 << 30)){
                        if((i & 7) == 7) sum %= mod;
                    }
                }
                sum *= 2;
                if(d % 2 == 0) sum += static_cast<unsigned __int128>(a[d / 2]) * a[d / 2];
                if(d >= m) sum += next[d - m];
                next[d < m ? d : d - m] = sum % mod;
            }
            a.swap(next);
        }else{
            // m <= 1024, so coefficients below 2^134 fit the five-prime CRT range.
            const auto square = convolution_mod_2_64_detail::convolve_crt<mod>(
                a, a, std::make_index_sequence<5>{}
            );
            for(int i = 0; i < m - 1; ++i) a[i] = (square[i] + square[i + m]) % mod;
            a.back() = square[m - 1];
        }
        if(P & bit){
            const auto last = a.back();
            for(int i = m - 1; i > 0; --i) a[i] = (a[i] + mod - a[i - 1]) % mod;
            a[0] = (a[0] + mod - last) % mod;
        }
    }
    return a;
}

// Reduce (1 - X^p - (1 - X)^p) / p modulo X^m - 1 to group 1/i by i mod m.
template<int P>
Polynomial<P> bucket_prefix(int m){
    using Mint = Modint<P>;
    Polynomial<P> sums(m);
    if(std::has_single_bit(static_cast<unsigned>(m)) && (P - 1) % m == 0){
        constexpr long long mod = 1LL * P * P;
        const Mint root = m == 2 ? Mint(-1)
            : Mint(convolution_internal::primitive_root<P>()).pow((P - 1) / m);
        Mint point = 1;
        for(auto& value: sums){
            const int x = point.val();
            value = (1 - pow_mod(x, P, mod) - pow_mod(1 - x, P, mod)) / P;
            point *= root;
        }
        number_theoretic_transform(sums, true);
    }else{
        const auto power = binomial_power<P>(m);
        for(int i = 0; i < m; ++i){
            sums[i] = ((i == 0) - (i == P % m) - static_cast<long long>(power[i])) / P;
        }
    }

    // For floor(i*m/p) = j, i*m mod p runs through the class -j*p mod m.
    Polynomial<P> prefix(m + 1);
    for(int j = 0, r = 0; j < m; ++j){
        prefix[j + 1] = prefix[j] + Mint(m) * sums[r];
        r = (r + m - P % m) % m;
    }
    return prefix;
}

template<int P>
Modint<P> interval_sum(int first, int length){
    using Mint = Modint<P>;
    Mint product = 1, derivative = 0;
    constexpr int direct_limit = convolution_internal::native_ntt_modulus<P> ? 32768 : 131072;
    if(length >= direct_limit){
        int block = 1;
        while(4 * block * block < length) block *= 2;
        const int count = length / block;

        // F_k(x) = x(x+1)...(x+k-1), sampled at x = first + i*k.
        // Each pair of adjacent samples gives one sample for length 2*k.
        Polynomial<P> f{first, first + 1}, df{1, 1};
        for(int k = 1; k < block; k *= 2){
            const int size = 2 * k == block ? count : 2 * k + 1;
            for(auto* samples: {&f, &df}){
                const auto extra = polynomial_shift_samples<P>(*samples, k + 1, 2 * size - k - 1);
                samples->insert(samples->end(), extra.begin(), extra.end());
            }
            for(int i = 0; i < size; ++i){
                df[i] = df[2 * i] * f[2 * i + 1] + f[2 * i] * df[2 * i + 1];
                f[i] = f[2 * i] * f[2 * i + 1];
            }
            f.resize(size);
            df.resize(size);
        }
        for(int i = 0; i < count; ++i){
            derivative = derivative * f[i] + product * df[i];
            product *= f[i];
        }
        first += count * block;
        length %= block;
    }
    // Keep the four product chains independent.
    Mint f[4]{1, 1, 1, 1}, df[4]{};
    for(int i = 0; i < length; ++i){
        const Mint x = Mint::raw(first + i);
        const int j = i % 4;
        df[j] = df[j] * x + f[j];
        f[j] *= x;
    }
    for(int j = 0; j < 4; ++j){
        derivative = derivative * f[j] + product * df[j];
        product *= f[j];
    }
    // The logarithmic derivative of the product is the sum of the reciprocals.
    return derivative / product;
}

// Use the original power-of-two grid when it supports an inverse NTT.
// Otherwise balance m log^2 p against sqrt(p/m) log p.
template<int MOD>
Modint<MOD> evaluate(int n){
    constexpr int weight = (std::bit_width(static_cast<unsigned>(MOD)) + 5) / 6;
    constexpr int grid = []{
        int m = 1;
        while(8LL * m * m * m <= MOD) m *= 2;
        if((MOD - 1) % m != 0){
            while(1LL * m * m * m * weight * weight > MOD) m /= 2;
        }
        return m;
    }();

    // Approximate n/p by j/m. The prefix costs O(m log^2 p) and the
    // correction costs O(sqrt(distance) log p). Compare their squared costs.
    long long best = n;
    int denominator = 1, index = 0, boundary = 0;
    auto consider = [&](int m, long long penalty){
        const int j = (1LL * n * m + MOD / 2) / MOD;
        const int end = 1LL * j * MOD / m;
        const long long score = penalty + std::abs(n - end);
        if(score < best){
            best = score;
            denominator = m;
            index = j;
            boundary = end;
        }
    };
    constexpr int cost = (MOD - 1) % grid == 0 ? 1 : weight;
    consider(grid, 1LL * grid * grid * cost * cost);
    for(int m = 2; m < grid; ++m){
        const long long penalty = 1LL * m * m * weight * weight;
        if(penalty >= best) break;
        consider(m, penalty);
    }

    if(denominator == 1) return interval_sum<MOD>(1, n);
    Modint<MOD> result;
    if(denominator == grid){
        static const auto prefix = bucket_prefix<MOD>(grid);
        result = prefix[index];
    }else{
        result = bucket_prefix<MOD>(denominator)[index];
    }
    if(n > boundary) result += interval_sum<MOD>(boundary + 1, n - boundary);
    if(n < boundary) result -= interval_sum<MOD>(n + 1, boundary - n);
    return result;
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
    return harmonic_number_mod_detail::evaluate<MOD>(static_cast<int>(n));
}

} // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MODULAR_HARMONIC_NUMBER_MOD_HPP_INCLUDED
