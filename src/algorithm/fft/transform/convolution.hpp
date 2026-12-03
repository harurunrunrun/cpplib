#ifndef CPPLIB_SRC_ALGORITHM_FFT_TRANSFORM_CONVOLUTION_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_FFT_TRANSFORM_CONVOLUTION_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../../structure/modint/modint.hpp"

namespace montgomery_ntt_internal{

template<int MOD>
class Residue{
    static_assert(MOD>=3 && MOD<(1<<30) && MOD%2==1);
    static consteval std::uint32_t negative_inverse(){
        std::uint32_t inverse=MOD;
        for(int i=0;i<5;++i) inverse*=2U-MOD*inverse;
        return 0U-inverse;
    }
    static constexpr std::uint32_t inverse_=negative_inverse();
    static constexpr std::uint32_t square_=static_cast<std::uint32_t>(
        (std::uint64_t{0}-MOD)%MOD);
    std::uint32_t value_=0;
    static std::uint32_t reduce(std::uint64_t value){
        return static_cast<std::uint32_t>((value+static_cast<std::uint64_t>(
            static_cast<std::uint32_t>(value)*inverse_)*MOD)>>32);
    }
public:
    Residue()=default;
    explicit Residue(std::uint64_t value):value_(reduce(value%MOD*square_)){}
    std::uint32_t value() const{
        const auto value=reduce(value_);
        return value>=MOD?value-MOD:value;
    }
    // The scale is a canonical residue. One reduction scales and decodes.
    std::uint32_t scaled_value(std::uint32_t scale) const{
        const auto value = reduce(static_cast<std::uint64_t>(value_) * scale);
        return value >= MOD ? value - MOD : value;
    }
    Residue& operator+=(Residue other){
        value_+=other.value_;
        if(value_>=2U*MOD) value_-=2U*MOD;
        return *this;
    }
    Residue& operator-=(Residue other){
        if(value_<other.value_) value_+=2U*MOD;
        value_-=other.value_;return *this;
    }
    Residue& operator*=(Residue other){
        value_=reduce(static_cast<std::uint64_t>(value_)*other.value_);return *this;
    }
    friend Residue operator+(Residue a,Residue b){return a+=b;}
    friend Residue operator-(Residue a,Residue b){return a-=b;}
    friend Residue operator*(Residue a,Residue b){return a*=b;}
    Residue pow(std::uint64_t exponent) const{
        Residue result(1),base=*this;
        while(exponent){if(exponent%2) result*=base;base*=base;exponent/=2;}
        return result;
    }
    Residue inv() const { return pow(MOD - 2); }
};

} // namespace montgomery_ntt_internal

namespace convolution_internal{

inline constexpr std::size_t direct_convolution_threshold = 32;

template<int MOD>
inline constexpr bool native_ntt_modulus =
    MOD == 167772161 || MOD == 469762049 || MOD == 754974721 || MOD == 998244353;

template<int MOD>
std::vector<Modint<MOD>> direct_convolution(
    const std::vector<Modint<MOD>>& a,
    const std::vector<Modint<MOD>>& b
){
    std::vector<Modint<MOD>> result(a.size() + b.size() - 1);
    for(std::size_t i = 0; i < a.size(); ++i){
        for(std::size_t j = 0; j < b.size(); ++j){
            result[i + j] += a[i] * b[j];
        }
    }
    return result;
}

inline bool is_power_of_two(std::size_t n){
    return n > 0 && (n & (n - 1)) == 0;
}

inline long long pow_mod_long(long long x, long long n, int mod){
    long long res = 1 % mod;
    while(n > 0){
        if(n & 1){
            res = static_cast<long long>(
                static_cast<__int128>(res) * x % mod
            );
        }
        x = static_cast<long long>(
            static_cast<__int128>(x) * x % mod
        );
        n >>= 1;
    }
    return res;
}

inline int primitive_root(int mod){
    if(mod == 2){
        return 1;
    }
    if(mod == 167772161){
        return 3;
    }
    if(mod == 469762049){
        return 3;
    }
    if(mod == 754974721){
        return 11;
    }
    if(mod == 998244353){
        return 3;
    }

    int x = mod - 1;
    std::vector<int> factors;
    for(int p = 2; static_cast<long long>(p) * p <= x; ++p){
        if(x % p == 0){
            factors.push_back((int)p);
            while(x % p == 0){
                x /= p;
            }
        }
    }
    if(x > 1){
        factors.push_back(x);
    }

    for(int g = 2; ; g++){
        bool ok = true;
        for(int p: factors){
            if(pow_mod_long(g, (mod - 1) / p, mod) == 1){
                ok = false;
                break;
            }
        }
        if(ok){
            return g;
        }
    }
}

template<int MOD>
int primitive_root(){
    static const int g = primitive_root(MOD);
    return g;
}

template<class T>
void bit_reverse_permute(std::vector<T>& a){
    const int n = (int)a.size();
    for(int i = 1, j = 0; i < n; i++){
        int bit = n >> 1;
        for(; j & bit; bit >>= 1){
            j ^= bit;
        }
        j ^= bit;
        if(i < j){
            std::swap(a[i], a[j]);
        }
    }
}

template<int MOD, class Ring, bool Inverse>
const auto& transform_roots(){
    static const auto table = []{
        constexpr unsigned levels = std::countr_zero(static_cast<unsigned>(MOD - 1));
        std::array<Ring, std::numeric_limits<unsigned>::digits> roots{};
        roots[levels] = Ring(primitive_root<MOD>()).pow((MOD - 1) >> levels);
        if constexpr(Inverse) roots[levels] = roots[levels].inv();
        for(unsigned i = levels; i > 0; --i){
            roots[i - 1] = roots[i] * roots[i];
        }
        return roots;
    }();
    return table;
}

template<int MOD, bool Normalize = true, class Ring>
void radix_four_from_bit_reversed(std::vector<Ring>& values, bool inverse){
    const std::size_t size = values.size();
    if(size <= 1) return;
    const unsigned levels = std::countr_zero(size);
    std::size_t half = 2;
    if(levels % 2 != 0){
        for(std::size_t block = 0; block < size; block += 2){
            const Ring odd = values[block + 1];
            values[block + 1] = values[block] - odd;
            values[block] += odd;
        }
        half = 4;
    }
    if(half < size){
        const auto& roots = inverse ? transform_roots<MOD, Ring, true>()
                                    : transform_roots<MOD, Ring, false>();
        const Ring imaginary = roots[2];
        struct Twiddles{
            Ring first;
            Ring squared;
            Ring imaginary;
        };
        constexpr std::size_t cache_limit = 4096;
        std::vector<Twiddles> cache;
        if(size >= 32) cache.reserve(std::min(size / 16, cache_limit));
        for(; half < size; half *= 4){
            const std::size_t length = half * 2;
            const std::size_t quarter = half / 2;
            const Ring root = roots[std::countr_zero(length)];
            const bool cached = length < size && quarter > 1 && quarter <= cache_limit;
            if(cached){
                cache.clear();
                Ring factor = root;
                for(std::size_t j = 1; j < quarter; ++j){
                    cache.push_back({factor, factor * factor, factor * imaginary});
                    factor *= root;
                }
            }
            const auto store = [quarter, half](Ring* group, const Ring& low_sum,
                const Ring& low_difference, const Ring& high_sum, const Ring& high_difference){
                group[0] = low_sum + high_sum;
                group[half] = low_sum - high_sum;
                group[quarter] = low_difference + high_difference;
                group[half + quarter] = low_difference - high_difference;
            };
            for(std::size_t block = 0; block < size; block += length){
                Ring* const group = values.data() + block;
                const Ring a = group[0], b = group[quarter];
                const Ring c = group[half], d = group[half + quarter];
                store(group, a + b, a - b, c + d, (c - d) * imaginary);
                Ring factor = root;
                for(std::size_t j = 1; j < quarter; ++j){
                    Twiddles weight;
                    if(cached){
                        weight = cache[j - 1];
                    }else{
                        weight = {factor, factor * factor, factor * imaginary};
                        factor *= root;
                    }
                    const Ring a = group[j];
                    const Ring b = group[quarter + j] * weight.squared;
                    const Ring c = group[half + j];
                    const Ring d = group[half + quarter + j] * weight.squared;
                    store(group + j, a + b, a - b,
                          (c + d) * weight.first, (c - d) * weight.imaginary);
                }
            }
        }
    }
    if(Normalize && inverse){
        static const Ring inverse_two = Ring(2).inv();
        const Ring scale = inverse_two.pow(levels);
        for(auto& value: values) value *= scale;
    }
}

template<int MOD, class Ring>
void radix_four_transform(std::vector<Ring>& values, bool inverse){
    bit_reverse_permute(values);
    radix_four_from_bit_reversed<MOD>(values, inverse);
}

} // namespace convolution_internal

template<int MOD>
void number_theoretic_transform(std::vector<Modint<MOD>>& a, bool inverse = false){
    static_assert(MOD >= 2);
    const std::size_t n = a.size();
    if(!convolution_internal::is_power_of_two(a.size()))[[unlikely]]{
        throw std::runtime_error("library assertion fault: invalid size (number_theoretic_transform).");
    }
    if((MOD - 1) % n != 0)[[unlikely]]{
        throw std::runtime_error("library assertion fault: transform size is too large (number_theoretic_transform).");
    }

    convolution_internal::radix_four_transform<MOD>(a, inverse);
}

template<int MOD>
std::vector<Modint<MOD>> convolution_ntt(std::vector<Modint<MOD>> a, std::vector<Modint<MOD>> b){
    static_assert(MOD >= 2);
    if(a.empty() || b.empty()){
        return {};
    }
    const std::size_t need = a.size() + b.size() - 1;
    const std::size_t n = need <= static_cast<std::size_t>(MOD - 1) ? std::bit_ceil(need) : 0;
    if(n == 0 || (MOD - 1) % n != 0)[[unlikely]]{
        throw std::runtime_error("library assertion fault: transform size is too large (convolution_ntt).");
    }
    if(std::min(a.size(), b.size()) <= convolution_internal::direct_convolution_threshold){
        return convolution_internal::direct_convolution(a, b);
    }

    a.resize(n);
    b.resize(n);
    number_theoretic_transform(a);
    number_theoretic_transform(b);
    for(std::size_t i = 0; i < n; i++){
        a[i] *= b[i];
    }
    number_theoretic_transform(a, true);
    a.resize(need);
    return a;
}

template<int MOD>
std::vector<Modint<MOD>> arbitrary_mod_convolution(const std::vector<Modint<MOD>>& a, const std::vector<Modint<MOD>>& b){
    if(a.empty() || b.empty()){
        return {};
    }

    if constexpr(convolution_internal::native_ntt_modulus<MOD>){
        return convolution_ntt<MOD>(a, b);
    }else{
        constexpr int M1 = 754974721;
        constexpr int M2 = 167772161;
        constexpr int M3 = 469762049;
        constexpr std::size_t max_transform_length =
            std::size_t{1} << std::countr_zero(static_cast<unsigned>(M2 - 1));
        if(std::min(a.size(), b.size()) <= convolution_internal::direct_convolution_threshold &&
           a.size() + b.size() - 1 <= max_transform_length){
            return convolution_internal::direct_convolution(a, b);
        }

        using Mint = Modint<MOD>;
        const std::size_t need = a.size() + b.size() - 1;
        const std::size_t length = need <= static_cast<std::size_t>(M1 - 1) ? std::bit_ceil(need) : 0;
        if(length == 0 || (M1 - 1) % length != 0)[[unlikely]]{
            throw std::runtime_error("library assertion fault: transform size is too large (convolution_ntt).");
        }
        const auto maximum = [](const std::vector<Mint>& coefficients){
            int largest = 0;
            for(const auto& coefficient: coefficients) largest = std::max(largest, coefficient.val());
            return largest;
        };
        const auto bound = static_cast<__uint128_t>(maximum(a)) * maximum(b) *
            std::min(a.size(), b.size());
        if(bound == 0) return std::vector<Mint>(need);

        const auto convolution_in_prime = [&]<int Prime>(){
            using Ring = montgomery_ntt_internal::Residue<Prime>;
            const auto convert = [&](const std::vector<Mint>& source){
                std::vector<Ring> result(length);
                for(std::size_t i = 0; i < source.size(); ++i) result[i] = Ring(source[i].val());
                convolution_internal::radix_four_transform<Prime>(result, false);
                return result;
            };
            auto left = convert(a);
            if(&a == &b){
                for(auto& value: left) value *= value;
            }else{
                const auto right = convert(b);
                for(std::size_t i = 0; i < length; ++i) left[i] *= right[i];
            }
            convolution_internal::radix_four_transform<Prime>(left, true);
            return left;
        };

        const auto c1 = convolution_in_prime.template operator()<M1>();
        if(bound < M1){
            std::vector<Mint> result(need);
            for(std::size_t i = 0; i < need; ++i) result[i] = Mint::raw(c1[i].value() % MOD);
            return result;
        }

        const auto c2 = convolution_in_prime.template operator()<M2>();
        static const std::uint64_t inv_m1_mod_m2 = Modint<M2>(M1).inv().val();
        constexpr std::uint64_t shift_m2 = ((M1 + M2 - 1) / M2) * M2;
        constexpr std::uint64_t m1_mod_target = M1 % MOD;
        const auto second_digit = [&](std::size_t i, std::uint64_t x1){
            return (c2[i].value() + shift_m2 - x1) * inv_m1_mod_m2 % M2;
        };
        if(bound < std::uint64_t(M1) * M2){
            std::vector<Mint> result(need);
            for(std::size_t i = 0; i < need; ++i){
                const std::uint64_t x1 = c1[i].value();
                result[i] = Mint::raw((x1 + m1_mod_target * second_digit(i, x1)) % MOD);
            }
            return result;
        }

        const auto c3 = convolution_in_prime.template operator()<M3>();
        static const std::uint64_t inv_m1m2_mod_m3 =
            (Modint<M3>(M1) * Modint<M3>(M2)).inv().val();
        constexpr std::uint64_t m1_mod_m3 = M1 % M3;
        constexpr std::uint64_t m1m2_mod_target = (std::uint64_t(M1) * M2) % MOD;
        std::vector<Mint> result(need);
        for(std::size_t i = 0; i < need; ++i){
            const std::uint64_t x1 = c1[i].value();
            const auto t2 = second_digit(i, x1);
            const auto x12_mod_m3 = (x1 + m1_mod_m3 * t2) % M3;
            const auto t3 =
                (c3[i].value() + std::uint64_t(M3) - x12_mod_m3) * inv_m1m2_mod_m3 % M3;
            const auto value = x1 + m1_mod_target * t2 + m1m2_mod_target * t3;
            result[i] = Mint::raw(value % MOD);
        }
        return result;
    }
}

#endif  // CPPLIB_SRC_ALGORITHM_FFT_TRANSFORM_CONVOLUTION_HPP_INCLUDED
