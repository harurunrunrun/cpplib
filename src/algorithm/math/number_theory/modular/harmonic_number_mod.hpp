#ifndef CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MODULAR_HARMONIC_NUMBER_MOD_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MODULAR_HARMONIC_NUMBER_MOD_HPP_INCLUDED

#include <algorithm>
#include <array>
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

// For 32-bit primes p > 5, 240 divides p^4 - 1 and floor(cbrt(p)) <= 1290.
// For n >= 360 take 240, otherwise the largest divisor of 240 <= 2n/3
// is at least n/6 (consecutive divisors differ by a factor of at most 2).
constexpr std::pair<int, int> transform_size(int p){
    int n = 1;
    while(1LL * (n + 1) * (n + 1) * (n + 1) <= p) ++n;
    const int m = std::bit_floor(static_cast<unsigned>(n));
    if((p - 1) % m == 0) return {m, 1};

    unsigned __int128 order = p;
    for(int degree: {1, 2, 4}){
        const int factor = degree == 4 ? 6 : 4;
        for(int k = 2 * n / 3; k * factor >= n; --k){
            if((order - 1) % k != 0) continue;
            int rest = k;
            for(int r: {2, 3, 5, 7}) while(rest % r == 0) rest /= r;
            if(rest == 1) return {k, degree};
        }
        if(degree < 4) order *= order;
    }
    throw std::invalid_argument("harmonic_number_mod requires a prime modulus");
}

// Lift F_(p^D) to the same polynomial quotient over Z/(p^2).
template<int P, int D>
struct LiftedField{
    using Wide = unsigned __int128;
    using Element = std::array<std::uint64_t, D>;
    static constexpr std::uint64_t mod = std::uint64_t(P) * P;
    std::uint64_t constant = 0, quadratic = 0;

    constexpr LiftedField(){
        using convolution_mod_2_64_detail::power_mod;
        if constexpr(D >= 2){
            std::uint64_t a = 2;
            while(power_mod(a, (P - 1) / 2, P) != P - 1) ++a;
            constant = a; // T^2 = a
            if constexpr(D == 4){
                // T^2 = b + sqrt(a) is irreducible over F_(p^2)
                // when its right hand side has nonsquare norm b^2 - a.
                std::uint64_t b = 0;
                while(power_mod((b * b + P - a) % P, (P - 1) / 2, P) != P - 1) ++b;
                constant = (mod + a - b * b) % mod;
                quadratic = 2 * b; // T^4 = 2b T^2 + a - b^2
            }
        }
    }

    Element multiply(const Element& x, const Element& y) const{
        std::array<Wide, 2 * D - 1> c{};
        for(int i = 0; i < D; ++i){
            for(int j = 0; j < D; ++j) c[i + j] += Wide(x[i]) * y[j];
        }
        for(int i = 2 * D - 2; i >= D; --i){
            const Wide t = c[i] % mod;
            c[i - D] += t * constant;
            if constexpr(D == 4) c[i - 2] += t * quadratic;
        }
        Element result;
        for(int i = 0; i < D; ++i) result[i] = c[i] % mod;
        return result;
    }

    Element power(Element x, Wide n) const{
        Element y{1};
        for(; n; n >>= 1){
            if(n & 1) y = multiply(y, x);
            x = multiply(x, x);
        }
        return y;
    }

    Element root(int m) const{
        Wide order = 1;
        for(int i = 0; i < D; ++i) order *= P;
        for(Wide code = D == 1 ? 2 : P; code < order; ++code){
            Element seed;
            Wide t = code;
            for(auto& e: seed){
                e = t % P;
                t /= P;
            }
            const auto z = power(seed, (order - 1) / m);
            bool primitive = true;
            for(int r: {2, 3, 5, 7}){
                if(m % r != 0) continue;
                auto v = power(z, m / r);
                for(auto& e: v) e %= P;
                if(v == Element{1}) primitive = false;
            }
            // z^m = 1 mod p, so (z^p)^m = 1 mod p^2.
            if(primitive) return power(z, P);
        }
        throw std::logic_error("no root of unity");
    }

    // Positive-sign mixed-radix DFT, without normalization.
    void transform(const Element* in, Element* out, int stride, int n,
                   const std::vector<Element>& roots) const{
        if(n == 1){
            *out = *in;
            return;
        }
        int r = 2;
        while(n % r != 0) ++r;
        const int k = n / r;
        for(int j = 0; j < r; ++j){
            transform(in + j * stride, out + j * k, stride * r, k, roots);
        }
        for(int i = 0; i < k; ++i){
            std::array<Element, 7> tmp{};
            for(int h = 0; h < r; ++h){
                tmp[h] = out[i];
                for(int j = 1; j < r; ++j){
                    const auto& w = roots[((i + h * k) * j % n) * stride];
                    const auto term = multiply(out[i + j * k], w);
                    for(int d = 0; d < D; ++d) tmp[h][d] = (tmp[h][d] + term[d]) % mod;
                }
            }
            for(int h = 0; h < r; ++h) out[i + h * k] = tmp[h];
        }
    }

    Polynomial<P> prefix(int m) const{
        const auto z = root(m);
        std::vector<Element> roots(m), values(m), sums(m);
        roots[0] = Element{1};
        for(int i = 1; i < m; ++i) roots[i] = multiply(roots[i - 1], z);
        for(int i = 1; i <= m / 2; ++i){
            Element x = roots[i];
            for(int d = 0; d < D; ++d) x[d] = (mod + (d == 0) - x[d]) % mod;
            const auto y = power(x, P);
            const int j = 1LL * i * P % m;
            const auto& xp = roots[j];
            for(int d = 0; d < D; ++d){
                values[i][d] = (2 * mod + (d == 0) - xp[d] - y[d]) % mod / P;
            }
            // For odd p, L(1/x) = -L(x)/x^p.
            if(2 * i != m){
                const auto v = multiply(values[i], roots[m - j]);
                for(int d = 0; d < D; ++d) values[m - i][d] = (mod - v[d]) % P;
            }
        }
        // L(X) = (1 - X^p - (1-X)^p)/p = sum X^i/i mod p.
        // Frequency j*p selects i = -j*p mod m and supplies the factor m.
        transform(values.data(), sums.data(), 1, m, roots);
        Polynomial<P> result(m + 1);
        for(int j = 0; j < m; ++j){
            result[j + 1] = result[j] + Modint<P>(sums[1LL * j * P % m][0] % P);
        }
        return result;
    }
};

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

template<int MOD>
Modint<MOD> evaluate(int n){
    constexpr int weight = (std::bit_width(static_cast<unsigned>(MOD)) + 5) / 6;
    constexpr auto size = transform_size(MOD);
    constexpr int grid = size.first;
    constexpr int degree = size.second;

    // The grid costs O(grid log p). Only try other denominators while
    // their O(m log^2 p) prefix can beat the grid and its correction.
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
    consider(grid, 1LL * grid * grid);
    for(int m = 2; m < grid; ++m){
        const long long penalty = 1LL * m * m * weight * weight;
        if(penalty >= best) break;
        consider(m, penalty);
    }

    if(denominator == 1) return interval_sum<MOD>(1, n);
    Modint<MOD> result;
    if(denominator == grid){
        static const auto prefix = []{
            if constexpr(degree == 1 && std::has_single_bit(static_cast<unsigned>(grid))){
                return bucket_prefix<MOD>(grid);
            }else{
                constexpr LiftedField<MOD, degree> field;
                return field.prefix(grid);
            }
        }();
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
