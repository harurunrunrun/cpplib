#ifndef CPPLIB_SRC_ALGORITHM_FFT_TRANSFORM_DIVISOR_CONVOLUTION_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_FFT_TRANSFORM_DIVISOR_CONVOLUTION_HPP_INCLUDED

#include <cstddef>
#include <stdexcept>
#include <vector>

#include "../../math/number_theory/prime/segmented_sieve.hpp"

namespace divisor_convolution_internal{

template<bool Descending, class Update>
void traverse_prime_multiples(const std::vector<long long>& primes, std::size_t n, Update update){
    for(const std::size_t prime: primes){
        const std::size_t limit = n / prime;
        if constexpr(Descending){
            for(std::size_t divisor = limit; divisor > 0; --divisor){
                update(divisor - 1, divisor * prime - 1);
            }
        }else{
            for(std::size_t divisor = 1; divisor <= limit; ++divisor){
                update(divisor - 1, divisor * prime - 1);
            }
        }
    }
}

template<bool Gcd, class T>
std::vector<T> convolve(const std::vector<T>& a, const std::vector<T>& b, const char* size_error){
    if(a.size() != b.size())[[unlikely]]{
        throw std::runtime_error(size_error);
    }
    const std::size_t n = a.size();
    const auto primes = math::primes_in_range(0, static_cast<long long>(n) + 1);
    std::vector<T> left(n), right(n);
    for(std::size_t i = 0; i < n; ++i){
        left[i] += a[i];
        right[i] += b[i];
    }

    // 各素数のべきの鎖に沿って累積し、全ての約数（倍数）の和を得る。
    traverse_prime_multiples<Gcd>(primes, n, [&](std::size_t divisor, std::size_t multiple){
        const auto to = Gcd ? divisor : multiple;
        const auto from = Gcd ? multiple : divisor;
        left[to] += left[from];
        right[to] += right[from];
    });
    for(std::size_t i = 0; i < n; ++i) left[i] *= right[i];

    // 素数ごとの変換は可換なので、各鎖の走査方向を反転すると逆変換になる。
    traverse_prime_multiples<!Gcd>(primes, n, [&](std::size_t divisor, std::size_t multiple){
        const auto to = Gcd ? divisor : multiple;
        const auto from = Gcd ? multiple : divisor;
        left[to] -= left[from];
    });
    return left;
}

} // namespace divisor_convolution_internal

template<class T>
std::vector<T> gcd_convolution(const std::vector<T>& a, const std::vector<T>& b){
    return divisor_convolution_internal::convolve<true>(
        a, b, "library assertion fault: size violation (gcd_convolution).");
}

template<class T>
std::vector<T> lcm_convolution(const std::vector<T>& a, const std::vector<T>& b){
    return divisor_convolution_internal::convolve<false>(
        a, b, "library assertion fault: size violation (lcm_convolution).");
}

#endif  // CPPLIB_SRC_ALGORITHM_FFT_TRANSFORM_DIVISOR_CONVOLUTION_HPP_INCLUDED
