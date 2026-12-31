#ifndef CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MODULAR_HARMONIC_NUMBER_MOD_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MODULAR_HARMONIC_NUMBER_MOD_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../../fft/transform/convolution_mod_2_64.hpp"
#include "../../polynomial/polynomial_geometric_sequence.hpp"
#include "../arithmetic/basic_number_theory.hpp"

namespace math{
namespace harmonic_number_mod_detail{

// Compute z^k modulo X^m - sign, z = X + X^(-1) - 2, k = (p-1)/2.
// Powers of z are symmetric, so each square needs only half the coefficients.
template<int P, int sign>
std::vector<std::uint64_t> symmetric_power(int m){
    using Wide = unsigned __int128;
    constexpr std::uint64_t mod = std::uint64_t(P) * P;
    constexpr int k = (P - 1) / 2;
    const auto wrap = [](std::uint64_t x){ return sign == 1 || x == 0 ? x : mod - x; };
    const int h = m / 2;
    std::vector<std::uint64_t> buf(m + h), tmp(h + 3);
    auto* a = buf.data() + h;
    auto* b = tmp.data() + 1;
    a[0] = mod - 2;
    a[-1] = a[1] = 1 + (m == 2);
    a[m - 1] = wrap(a[1]);
    for(unsigned bit = std::bit_floor(static_cast<unsigned>(k)) >> 1; bit; bit >>= 1){
        for(int r = 0; r <= h; ++r){
            const int j = r / 2, s = r % 2;
            // Pair i and r-i, using a[-i] = a[i] and a[m-i] = sign*a[i].
            Wide sum = 0, high = 0;
            for(int t = 1 - s; 2 * t + s < m; ++t){
                const Wide product = Wide(a[j - t]) * a[j + s + t];
                if constexpr(P > (1 << 30)){
                    sum += std::uint64_t(product);
                    high += product >> 64;
                }else{
                    sum += product;
                }
            }
            if constexpr(P > (1 << 30)){
                // At most 128 products: accumulate their halves separately.
                constexpr Wide base = (Wide(1) << 64) % mod;
                sum += std::uint64_t(high) * base + (high >> 64) * (base * base % mod);
            }
            sum *= 2;
            if(s == 0) sum += Wide(a[j]) * a[j];
            if(m % 2 == s) sum += Wide(a[j + h + s]) * wrap(a[j + h + s]);
            b[r] = sum % mod;
        }
        b[-1] = b[1];
        b[h + 1] = wrap(b[m - h - 1]);
        for(int i = 0; i <= h; ++i){
            a[i] = (k & bit) ? (b[i - 1] + b[i + 1] + 2 * mod - 2 * b[i]) % mod : b[i];
            if(i){
                a[-i] = a[i];
                a[m - i] = wrap(a[i]);
            }
        }
    }
    std::copy(a, a + m, buf.begin());
    buf.resize(m);
    return buf;
}

// (1-X)^p = X^k (1-X) z^k. For even m split X^m-1 into X^(m/2) +/- 1.
template<int P>
std::vector<std::uint64_t> binomial_power(int m){
    constexpr std::uint64_t mod = std::uint64_t(P) * P;
    const bool split = m >= 48 && m % 2 == 0;
    auto a = symmetric_power<P, 1>(split ? m / 2 : m);
    if(split){
        const auto b = symmetric_power<P, -1>(m / 2);
        const auto half = [](std::uint64_t v){ return (v + (v % 2) * mod) / 2 % mod; };
        a.resize(m);
        for(int i = 0; i < m / 2; ++i){
            a[i + m / 2] = half(a[i] + mod - b[i]);
            a[i] = half(a[i] + b[i]);
        }
    }
    std::vector<std::uint64_t> result(m);
    for(int i = 0, j = ((P - 1) / 2) % m; i < m; ++i){
        result[j] = (a[i] + mod - (i ? a[i - 1] : a.back())) % mod;
        if(++j == m) j = 0;
    }
    return result;
}

// Reduce (1 - X^p - (1 - X)^p) / p modulo X^m - 1 to group 1/i by i mod m.
template<int P>
Polynomial<P> bucket_prefix(int m){
    using Mint = Modint<P>;
    // H_((p-1)/2) = -2 q_p(2) mod p.
    if(m == 2) return {0, (2 - pow_mod(2, P, 1LL * P * P)) / P, 0};
    Polynomial<P> sums(m);
    if(std::has_single_bit(static_cast<unsigned>(m)) && (P - 1) % m == 0){
        constexpr long long mod = 1LL * P * P;
        const Mint root = Mint(convolution_internal::primitive_root<P>()).pow((P - 1) / m);
        // Lift the root once so that x^p = x mod p^2 at every point.
        const long long step = pow_mod(root.val(), P, mod);
        const Mint inv = root.inv();
        Mint inverse = 1;
        long long x = 1;
        for(int i = 1; i <= m / 2; ++i){
            x = static_cast<__int128>(x) * step % mod;
            inverse *= inv;
            sums[i] = (1 - x - pow_mod(1 - x, P, mod)) / P;
            if(2 * i != m) sums[m - i] = -inverse * sums[i];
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
        // L(x^p) = L(x)^p over the residue field. Evaluate just once per
        // orbit, then apply Frobenius using the images of the basis vectors.
        std::array<Element, D> basis{};
        basis[0][0] = 1;
        if constexpr(D > 1){
            basis[1] = power(Element{0, 1}, P);
            for(int i = 2; i < D; ++i) basis[i] = multiply(basis[i - 1], basis[1]);
            for(auto& v: basis) for(auto& e: v) e %= P;
        }
        std::vector<bool> done(m);
        for(int i = 1; i <= m / 2; ++i){
            if(done[i]) continue;
            Element one_minus = roots[i];
            for(int d = 0; d < D; ++d) one_minus[d] = (mod + (d == 0) - one_minus[d]) % mod;
            const int j = 1LL * i * P % m;
            const auto& xp = roots[j];
            Element y;
            if(j == m - i){
                // For u^p = 1/u, z = u + 1/u - 2 is scalar. Use
                // (1-u)^p = (1-u) u^k z^k instead of an extension power.
                constexpr int k = (P - 1) / 2;
                const auto scale = pow_mod(static_cast<long long>(roots[i][0] + xp[0]) - 2, k, mod);
                y = multiply(one_minus, roots[1LL * i * k % m]);
                for(auto& e: y) e = Wide(e) * scale % mod;
            }else{
                y = power(one_minus, P);
            }
            for(int d = 0; d < D; ++d){
                values[i][d] = (2 * mod + (d == 0) - xp[d] - y[d]) % mod / P;
            }
            int t = i;
            while(true){
                const int next = 1LL * t * P % m;
                // For odd p, L(1/u) = -L(u)/u^p.
                if(2 * t != m){
                    const auto v = multiply(values[t], roots[m - next]);
                    for(int d = 0; d < D; ++d) values[m - t][d] = (mod - v[d]) % P;
                }
                done[t] = done[m - t] = true;
                if(done[next]) break;
                for(int d = 0; d < D; ++d){
                    // At most four products of 31-bit residues.
                    std::uint64_t sum = 0;
                    for(int r = 0; r < D; ++r) sum += values[t][r] * basis[r][d];
                    values[next][d] = sum % P;
                }
                t = next;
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
std::pair<Polynomial<P>, Polynomial<P>> block_samples(int first, int block, int count){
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
    return {std::move(f), std::move(df)};
}

template<int P>
Modint<P> interval_sum(int first, int length){
    using Mint = Modint<P>;
    Mint product = 1, derivative = 0;
    constexpr int direct_limit = convolution_internal::native_ntt_modulus<P> ? 262144 : 1048576;
    if(length >= direct_limit){
        int block = 1;
        while(4 * block * block < length) block *= 2;
        const int count = length / block;

        auto [f, df] = block_samples<P>(first, block, count);
        for(int i = 0; i < count; ++i){
            derivative = derivative * f[i] + product * df[i];
            product *= f[i];
        }
        first += count * block;
        length %= block;
    }
    // Pair a = first+i and b = last-i. Their reciprocal sum is
    // (first+last)/(a*b), and successive products differ by length-2-2*i.
    const int last = first + length - 1;
    std::uint64_t f[2]{1, 1}, df[2]{};
    std::uint64_t x = std::uint64_t(first) * last;
    int i = 0;
    for(; i + 4 <= length / 2; i += 4){
        // Combine two consecutive products a,b as (a+b)/(a*b).
        // a,b < P + 1024 * 2^20, so df*(a*b mod P) + f*(a+b) fits in 64 bits.
        if((i & 1023) == 0) x %= P;
        for(int j = 0; j < 2; ++j){
            const auto a = x + 2 * j * (length - 1 - 2 * i - 2 * j);
            const auto b = a + (length - 2 - 2 * i - 4 * j);
            const auto y = a * b % P;
            df[j] = (df[j] * y + f[j] * (a + b)) % P;
            f[j] = f[j] * y % P;
        }
        x += 4 * (length - 5 - 2 * i);
    }
    for(; i < length / 2; ++i){
        x %= P;
        df[0] = (df[0] * x + f[0]) % P;
        f[0] = f[0] * x % P;
        x += length - 2 - 2 * i;
    }
    const Mint sum = Mint(first) + Mint(last);
    for(int j = 0; j < 2; ++j){
        derivative = derivative * Mint::raw(f[j]) + product * Mint::raw(df[j]) * sum;
        product *= Mint::raw(f[j]);
    }
    if(length % 2){
        const Mint middle = Mint::raw(first + length / 2);
        derivative = derivative * middle + product;
        product *= middle;
    }
    // The logarithmic derivative of the product is the sum of the reciprocals.
    return derivative / product;
}

// Reuse the same F_B and F'_B samples in every interval. A shift by
// left/B gives all complete blocks starting at left+1, left+1+B, ...
template<int P>
Polynomial<P> shifted_prefix(const std::pair<Polynomial<P>, Polynomial<P>>& samples,
                             int left, int block, int count, Modint<P> initial){
    using Mint = Modint<P>;
    const Mint start = Mint(left) / Mint(block);
    const auto f = polynomial_shift_samples<P>(samples.first, start, count);
    const auto df = polynomial_shift_samples<P>(samples.second, start, count);
    const auto inv = polynomial_internal::batch_inverse<P>(f);
    Polynomial<P> table(count + 1);
    table[0] = initial;
    for(int i = 0; i < count; ++i) table[i + 1] = table[i] + df[i] * inv[i];
    return table;
}

template<int P, int Block>
Polynomial<P> refine(int left, int right, Modint<P> initial){
    static const auto samples = block_samples<P>(1, Block, Block + 1);
    return shifted_prefix<P>(samples, left, Block, (right - left) / Block, initial);
}

template<int P>
Modint<P> correct(Modint<P> result, int boundary, int n){
    if(n > boundary) result += interval_sum<P>(boundary + 1, n - boundary);
    if(n < boundary) result -= interval_sum<P>(n + 1, boundary - n);
    return result;
}

template<int MOD>
Modint<MOD> evaluate(int n){
    constexpr auto size = transform_size(MOD);
    constexpr int grid = size.first;
    constexpr int degree = size.second;
    // Each coarse interval contains at most 2*block complete blocks.
    constexpr int block = []{
        int b = 1;
        while(2LL * b * b * grid < MOD) b *= 2;
        return b;
    }();
    using Mint = Modint<MOD>;
    constexpr int bits = std::bit_width(static_cast<unsigned>(MOD));
    constexpr int small = std::min(block, 1 << ((bits + 3) / 4));
    if(n <= small) return interval_sum<MOD>(1, n);

    // Bound the work of a single symmetric square and the total size
    // of the small denominator tables by O(grid).
    constexpr int limit = []{
        int m = 1;
        while(m < std::min(grid - 1, 512) && (m + 1) * (m + 1) <= 400 * grid) ++m;
        return m;
    }();
    static thread_local std::array<Polynomial<MOD>, limit + 1> cached;
    static thread_local Polynomial<MOD> prefix;

    auto coarse = [](int index){
        if(prefix.empty()){
            if constexpr(degree == 1 && std::has_single_bit(static_cast<unsigned>(grid))){
                prefix = bucket_prefix<MOD>(grid);
            }else{
                constexpr LiftedField<MOD, degree> field;
                prefix = field.prefix(grid);
            }
        }
        return prefix[index];
    };

    // Region j covers floor(j*p/grid) <= n < floor((j+1)*p/grid).
    // Keep a bounded number of answers until its finer table pays off.
    struct Subregion{
        int visits = 0;
        Polynomial<MOD> table;
    };
    struct Region{
        std::vector<std::pair<int, Mint>> points;
        Polynomial<MOD> table;
        std::vector<Subregion> parts;
    };
    static thread_local std::map<int, Region> regions;
    const int region = (1LL * (n + 1) * grid - 1) / MOD;
    auto& local = regions[region];
    const int left = 1LL * region * MOD / grid;
    auto lookup = [&](const Polynomial<MOD>& table, int start, int step){
        const int last = static_cast<int>(table.size()) - 1;
        const int k = std::min((n - start + step / 2) / step, last);
        return correct<MOD>(table[k], start + k * step, n);
    };
    if(!local.table.empty()){
        if constexpr(small < block){
            // A subregion consists of small consecutive blocks. Its finer
            // table has at most block+1 entries, preserving the single-call bound.
            constexpr int span = small * block;
            constexpr int threshold = 64 << (std::bit_width(static_cast<unsigned>(block)) / 2);
            const int part = (n - left) / span;
            const int start = left + part * span;
            auto& sub = local.parts[part];
            if(sub.table.empty() && ++sub.visits >= threshold){
                const int right = 1LL * (region + 1) * MOD / grid;
                sub.table = refine<MOD, small>(start, std::min(right, start + span),
                                              local.table[part * small]);
            }
            if(!sub.table.empty()) return lookup(sub.table, start, small);
        }
        return lookup(local.table, left, block);
    }

    // Approximate n/P by j/m. A cached prefix only costs the correction.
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
    Mint result = 0;
    for(const auto& [point, value]: local.points){
        const int distance = std::abs(n - point);
        if(distance < best){
            best = distance;
            boundary = point;
            result = value;
        }
    }
    if(best <= small) return correct<MOD>(result, boundary, n);

    // Prefer cheaper small denominators until the tables start to see reuse.
    static thread_local int searches = 0;
    const int weight = searches < 16 ? (bits + 11) / 12 : (searches < 256 ? 2 : 1);
    if(searches < 256) ++searches;
    consider(grid, prefix.empty() ? 1LL * grid * grid : 0);
    // Smaller denominators would round n*m/p to zero.
    const int first = (MOD + 2LL * n - 1) / (2LL * n);
    for(int m = first; m <= limit; ++m){
        // Larger powers are only available via the even-length split.
        if(m > 256 && m % 2) continue;
        const int cost = m >= 48 && m % 2 == 0 ? 2 : 3;
        const long long penalty = cached[m].empty() ? 1LL * m * m * weight * weight * cost / 3 : 0;
        if(penalty < best) consider(m, penalty);
    }

    if(local.points.size() == 64){
        const int right = 1LL * (region + 1) * MOD / grid;
        if constexpr(small < block){
            constexpr int span = small * block;
            local.parts.resize((right - left + span - 1) / span);
        }
        local.table = refine<MOD, block>(left, right, coarse(region));
        local.points.clear();
        return lookup(local.table, left, block);
    }

    if(denominator == grid && grid > 1){
        result = coarse(index);
    }else if(denominator > 1){
        auto& table = cached[denominator];
        if(table.empty()) table = bucket_prefix<MOD>(denominator);
        result = table[index];
    }
    result = correct<MOD>(result, boundary, n);
    local.points.emplace_back(n, result);
    return result;
}

template<int MOD>
int normalize(long long n){
    static_assert(MOD >= 2);
    if(n < 0 || n >= MOD){
        throw std::out_of_range("harmonic_number_mod requires 0 <= n < MOD");
    }
    if constexpr(MOD != 2) n = std::min(n, MOD - 1 - n);
    return static_cast<int>(n);
}

} // namespace harmonic_number_mod_detail

// QCFium, https://codeforces.com/blog/entry/160387
template<int MOD>
Modint<MOD> harmonic_number_mod(long long n){
    const int x = harmonic_number_mod_detail::normalize<MOD>(n);
    if(x <= 1) return Modint<MOD>(x);
    return harmonic_number_mod_detail::evaluate<MOD>(x);
}

// Shift block products and derivatives to cover the requested range once.
template<int MOD>
std::vector<Modint<MOD>> harmonic_numbers_mod(const std::vector<long long>& queries){
    static_assert(MOD >= 2);
    using Mint = Modint<MOD>;
    using namespace harmonic_number_mod_detail;
    const std::size_t q = queries.size();
    if(q == 0) return {};
    std::vector<Mint> result(q);
    int first = MOD, last = 0;
    for(std::size_t i = 0; i < q; ++i){
        const int n = normalize<MOD>(queries[i]);
        first = std::min(first, n);
        last = std::max(last, n);
        result[i] = Mint::raw(n);
    }

    // For short batches the scalar algorithm avoids building a global table.
    constexpr int bits = std::bit_width(static_cast<unsigned>(MOD));
    constexpr int cutoff = (convolution_internal::native_ntt_modulus<MOD> ? 8 : 32)
        << ((bits + 5) / 6);
    const int width = last - first;
    if(q <= cutoff && q < static_cast<std::size_t>(width / 8)){
        for(auto& value: result) value = harmonic_number_mod<MOD>(value.val());
        return result;
    }
    Mint initial = harmonic_number_mod<MOD>(first);
    if(q >= static_cast<std::size_t>(width / 8)){
        Polynomial<MOD> factors(width + 1);
        for(int i = 1; i <= width; ++i) factors[i] = Mint::raw(first + i);
        auto sums = polynomial_internal::batch_inverse<MOD>(factors);
        sums[0] = initial;
        for(int i = 1; i <= width; ++i) sums[i] += sums[i - 1];
        for(auto& value: result) value = sums[value.val() - first];
        return result;
    }

    // Balance width / block against q * sqrt(block), with block <= sqrt(width).
    const long long ratio = width / q;
    int block = 1;
    while(4LL * block * block <= width && 1LL * block * block * block < 8 * ratio * ratio){
        block *= 2;
    }
    const int count = width / block, chunk = 6 * block;
    const auto samples = block_samples<MOD>(1, block, block + 1);

    // Group queries by chunk so only one chunk of prefix sums is live.
    std::vector<std::size_t> head(count / chunk + 1, q), next(q);
    auto nearest = [&](int n){ return std::min(count, (n - first + block / 2) / block); };
    for(std::size_t i = 0; i < q; ++i){
        const int group = nearest(result[i].val()) / chunk;
        next[i] = head[group];
        head[group] = i;
    }
    for(int i = 0; i <= count; i += chunk){
        const int left = first + i * block;
        const int length = std::min(chunk, count - i);
        const auto table = shifted_prefix<MOD>(samples, left, block, length, initial);
        for(auto j = head[i / chunk]; j != q; j = next[j]){
            const int n = result[j].val(), k = nearest(n) - i;
            result[j] = correct<MOD>(table[k], left + k * block, n);
        }
        initial = table.back();
    }
    return result;
}

} // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MODULAR_HARMONIC_NUMBER_MOD_HPP_INCLUDED
