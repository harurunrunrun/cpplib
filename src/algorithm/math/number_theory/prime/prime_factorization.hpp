#ifndef CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_PRIME_PRIME_FACTORIZATION_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_PRIME_PRIME_FACTORIZATION_HPP_INCLUDED

#include <algorithm>
#include <numeric>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

namespace math{

using u64 = unsigned long long;
using u128 = __uint128_t;

inline u64 mul_mod_u64(u64 a, u64 b, u64 mod){
    return (u64)((u128)a * b % mod);
}

namespace prime_factorization_internal{

inline u64 pollard_step(u64 value, u64 constant, u64 modulus){
    return static_cast<u64>(
        (static_cast<u128>(mul_mod_u64(value, value, modulus)) + constant)
        % modulus
    );
}

class Montgomery64{
    u64 modulus_;
    u64 negative_inverse_;
    u64 one_;

public:
    explicit Montgomery64(u64 modulus): modulus_(modulus), one_(encode(1)){
        u64 inverse = 1;
        for(int i = 0; i < 6; ++i) inverse *= 2 - modulus * inverse;
        negative_inverse_ = 0 - inverse;
    }

    u64 modulus() const{ return modulus_; }
    u64 one() const{ return one_; }
    u64 encode(u64 value) const{
        return static_cast<u64>((static_cast<u128>(value) << 64) % modulus_);
    }
    u64 add(u64 a, u64 b) const{
        const u64 sum = a + b;
        const bool subtract = (sum < a) | (sum >= modulus_);
        return subtract ? sum - modulus_ : sum;
    }
    u64 multiply(u64 a, u64 b) const{
        const u128 product = static_cast<u128>(a) * b;
        const u64 low = static_cast<u64>(product);
        const u64 multiplier = low * negative_inverse_;
        const u128 correction = static_cast<u128>(multiplier) * modulus_;
        // The low words cancel. Their sum carries exactly when low is nonzero.
        const u128 sum = (product >> 64) + (correction >> 64) + (low != 0);
        const u64 value = static_cast<u64>(sum);
        const bool subtract = ((sum >> 64) != 0) | (value >= modulus_);
        return subtract ? value - modulus_ : value;
    }
    u64 pow(u64 value, u64 exponent) const{
        u64 result = one_;
        while(exponent != 0){
            if(exponent & 1) result = multiply(result, value);
            value = multiply(value, value);
            exponent >>= 1;
        }
        return result;
    }
};

inline bool miller_rabin_encoded(const Montgomery64& ring, u64 base, u64 d, int s){
    u64 x = ring.pow(base, d);
    const u64 minus_one = ring.modulus() - ring.one();
    if(x == ring.one() || x == minus_one) return true;
    for(int i = 1; i < s; ++i){
        x = ring.multiply(x, x);
        if(x == minus_one) return true;
    }
    return false;
}

} // namespace prime_factorization_internal

inline u64 pow_mod_u64(u64 x, u64 n, u64 mod){
    u64 res = 1 % mod;
    while(n > 0){
        if(n & 1){
            res = mul_mod_u64(res, x, mod);
        }
        x = mul_mod_u64(x, x, mod);
        n >>= 1;
    }
    return res;
}

inline bool miller_rabin_test(u64 n, u64 a, u64 d, int s){
    u64 x = pow_mod_u64(a % n, d, n);
    if(x == 1 || x == n - 1){
        return true;
    }
    for(int i = 1; i < s; i++){
        x = mul_mod_u64(x, x, n);
        if(x == n - 1){
            return true;
        }
    }
    return false;
}

inline bool is_prime_miller_rabin(u64 n){
    if(n < 2){
        return false;
    }
    for(u64 p: {2ULL, 3ULL, 5ULL, 7ULL, 11ULL, 13ULL, 17ULL, 19ULL, 23ULL, 29ULL, 31ULL, 37ULL}){
        if(n % p == 0){
            return n == p;
        }
    }

    u64 d = n - 1;
    const int s = __builtin_ctzll(d);
    d >>= s;

    const prime_factorization_internal::Montgomery64 ring(n);
    for(u64 a: {2ULL, 325ULL, 9375ULL, 28178ULL, 450775ULL, 9780504ULL, 1795265022ULL}){
        const u64 base = ring.encode(a);
        if(base == 0){
            continue;
        }
        if(!prime_factorization_internal::miller_rabin_encoded(ring, base, d, s)){
            return false;
        }
    }
    return true;
}

template<class URBG>
bool is_prime_miller_rabin_random(u64 n, int rounds, URBG& rng){
    if(rounds < 0)[[unlikely]]{
        throw std::runtime_error("library assertion fault: invalid argument (is_prime_miller_rabin_random).");
    }
    if(n < 2){
        return false;
    }
    for(u64 p: {2ULL, 3ULL, 5ULL, 7ULL, 11ULL, 13ULL, 17ULL, 19ULL, 23ULL, 29ULL, 31ULL, 37ULL}){
        if(n % p == 0){
            return n == p;
        }
    }

    u64 d = n - 1;
    const int s = __builtin_ctzll(d);
    d >>= s;

    const prime_factorization_internal::Montgomery64 ring(n);
    std::uniform_int_distribution<u64> dist(2, n - 2);
    for(int i = 0; i < rounds; i++){
        const u64 base = ring.encode(dist(rng));
        if(!prime_factorization_internal::miller_rabin_encoded(ring, base, d, s)){
            return false;
        }
    }
    return true;
}

namespace prime_factorization_internal{

inline u64 pollard_rho_impl(u64 n, bool check_prime){
    if(n <= 1)[[unlikely]]{
        throw std::runtime_error("library assertion fault: invalid argument (pollard_rho).");
    }
    if(n % 2 == 0){
        return 2;
    }
    if(n % 3 == 0){
        return 3;
    }
    if(check_prime && is_prime_miller_rabin(n)){
        return n;
    }

    const Montgomery64 ring(n);
    std::mt19937_64 rng(0x9e3779b97f4a7c15ULL ^ n);
    std::uniform_int_distribution<u64> dist(2, n - 2);

    while(true){
        const u64 c = ring.encode(dist(rng));
        u64 y = ring.encode(dist(rng));
        u64 r = 1;
        u64 q = ring.one();
        u64 g = 1;
        u64 x = 0;
        u64 ys = 0;

        auto f = [&](u64 v){
            return ring.add(ring.multiply(v, v), c);
        };

        constexpr u64 m = 128;
        while(g == 1){
            x = y;
            for(u64 i = 0; i < r; i++){
                y = f(y);
            }
            for(u64 k = 0; k < r && g == 1; k += m){
                ys = y;
                const u64 lim = std::min(m, r - k);
                for(u64 i = 0; i < lim; i++){
                    y = f(y);
                    const u64 diff = x > y ? x - y : y - x;
                    // Multiplication by the Montgomery radix preserves gcd with n.
                    q = ring.multiply(q, diff);
                }
                g = std::gcd(q, n);
            }
            r <<= 1;
        }
        if(g == n){
            do{
                ys = f(ys);
                const u64 diff = x > ys ? x - ys : ys - x;
                g = std::gcd(diff, n);
            }while(g == 1);
        }
        if(g != n){
            return g;
        }
    }
}

} // namespace prime_factorization_internal

inline u64 pollard_rho(u64 n){
    return prime_factorization_internal::pollard_rho_impl(n, true);
}

inline void factorize_pollard_rho_rec(u64 n, std::vector<u64>& factors){
    if(n == 1){
        return;
    }
    if(is_prime_miller_rabin(n)){
        factors.push_back(n);
        return;
    }
    const u64 d = prime_factorization_internal::pollard_rho_impl(n, false);
    factorize_pollard_rho_rec(d, factors);
    factorize_pollard_rho_rec(n / d, factors);
}

inline std::vector<std::pair<u64,int>> factorize_pollard_rho(u64 n){
    if(n == 0)[[unlikely]]{
        throw std::runtime_error("library assertion fault: invalid argument (factorize_pollard_rho).");
    }
    std::vector<u64> factors;
    factorize_pollard_rho_rec(n, factors);
    std::sort(factors.begin(), factors.end());

    std::vector<std::pair<u64,int>> res;
    for(u64 p: factors){
        if(res.empty() || res.back().first != p){
            res.push_back({p, 1});
        }else{
            res.back().second++;
        }
    }
    return res;
}

inline u64 euler_phi(u64 n){
    if(n == 0)[[unlikely]]{
        throw std::runtime_error("library assertion fault: invalid argument (euler_phi).");
    }
    u64 res = n;
    for(auto [p, e]: factorize_pollard_rho(n)){
        (void)e;
        res = res / p * (p - 1);
    }
    return res;
}

} // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_PRIME_PRIME_FACTORIZATION_HPP_INCLUDED
