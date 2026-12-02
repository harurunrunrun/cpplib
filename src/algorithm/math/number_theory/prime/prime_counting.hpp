#ifndef CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_PRIME_PRIME_COUNTING_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_PRIME_PRIME_COUNTING_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace math{

// Counts the primes not greater than n without enumerating all integers up to n.
// The implementation stores values only for the distinct quotients floor(n / i).
inline long long prime_count(long long n){
    if(n < 0)[[unlikely]]{
        throw std::runtime_error("library assertion fault: invalid argument (prime_count).");
    }
    if(n < 2) return 0;

    long long root = static_cast<long long>(std::sqrt(static_cast<long double>(n)));
    while((__int128)(root + 1) * (root + 1) <= n) ++root;
    while((__int128)root * root > n) --root;

    // Count surviving odd integers above one. The prime 2 is added at the end.
    const auto odd_index = [](long long value){
        return static_cast<std::size_t>((value - 1) / 2);
    };
    const std::size_t last_odd = odd_index(root);
    std::vector<int> small(last_odd + 1);
    std::iota(small.begin(), small.end(), 0);
    const long long large_count = n / (root + 1);
    std::vector<long long> large(static_cast<std::size_t>(large_count) + 1);
    for(long long i = 1; i <= large_count; ++i){
        large[i] = (n / i - 1) / 2;
    }

    for(long long prime = 3; prime <= root; prime += 2){
        const std::size_t prime_index = odd_index(prime);
        const int primes_before = small[prime_index - 1];
        if(small[prime_index] == primes_before) continue;
        const long long square = prime * prime;
        const long long limit = std::min(large_count, n / square);
        const long long last_large_source = std::min(limit, large_count / prime);
        // floor(floor(n / i) / prime) = floor(n / (i * prime)).
        for(long long i = 1; i <= last_large_source; ++i){
            large[i] -= large[i * prime] - primes_before;
        }
        const long long divided = n / prime;
        const long long direct_limit = std::min(
            limit, 2 * static_cast<long long>(std::sqrt(static_cast<double>(divided)))
        );
        long long i = last_large_source + 1;
        for(; i <= direct_limit; ++i){
            large[i] -= small[odd_index(divided / i)] - primes_before;
        }
        // Beyond the direct loop, many consecutive denominators use the same odd bound.
        while(i <= limit){
            const std::size_t source = odd_index(divided / i);
            const long long source_odd = 2 * static_cast<long long>(source) + 1;
            const long long end = std::min(limit, divided / source_odd);
            const int decrease = small[source] - primes_before;
            for(; i <= end; ++i) large[i] -= decrease;
        }

        const std::size_t square_index = odd_index(square);
        std::size_t j = last_odd;
        while(j >= square_index){
            const long long odd = 2 * static_cast<long long>(j) + 1;
            const std::size_t source = odd_index(odd / prime);
            const long long source_odd = 2 * static_cast<long long>(source) + 1;
            const std::size_t begin = std::max(square_index, odd_index(source_odd * prime));
            const int decrease = small[source] - primes_before;
            for(; j >= begin; --j) small[j] -= decrease;
        }
    }
    return large[1] + 1;
}

inline long long count_primes(long long n){
    return prime_count(n);
}

template<int MAX_N = -1>
struct PrimeCounting{
    static_assert(MAX_N >= 0);

private:
    int _n = 0;
    std::array<bool, MAX_N + 1> is_prime_data{};
    std::array<int, MAX_N + 1> prefix_count{};

public:
    explicit PrimeCounting(int n = MAX_N){
        build(n);
    }

    void build(int n){
        if(n < 0 || MAX_N < n)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (build).");
        }
        _n = n;
        is_prime_data.fill(true);
        if(_n >= 0) is_prime_data[0] = false;
        if(_n >= 1) is_prime_data[1] = false;
        for(int p = 2; (long long)p * p <= _n; p++){
            if(!is_prime_data[p]) continue;
            for(long long q = (long long)p * p; q <= _n; q += p){
                is_prime_data[static_cast<int>(q)] = false;
            }
        }
        prefix_count[0] = 0;
        for(int i = 1; i <= _n; i++){
            prefix_count[i] = prefix_count[i - 1] + (is_prime_data[i] ? 1 : 0);
        }
    }

    int size() const{ return _n; }

    bool is_prime(int n) const{
        if(n < 0 || _n < n)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (is_prime).");
        }
        return is_prime_data[n];
    }

    int count_primes(int n) const{
        if(n < 0 || _n < n)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (count_primes).");
        }
        return prefix_count[n];
    }

    int count_primes_less(int n) const{
        if(n <= 0) return 0;
        if(_n < n - 1)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (count_primes_less).");
        }
        return prefix_count[n - 1];
    }
};

template<>
struct PrimeCounting<-1>{

private:
    int _n = 0;
    std::vector<unsigned char> is_prime_data{};
    std::vector<int> prefix_count{};

public:
    explicit PrimeCounting(int n = 0){
        build(n);
    }

    void build(int n){
        if(n < 0)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (build).");
        }
        _n = n;
        is_prime_data.assign(static_cast<std::size_t>(n) + 1, true);
        prefix_count.assign(static_cast<std::size_t>(n) + 1, 0);
        if(_n >= 0) is_prime_data[0] = false;
        if(_n >= 1) is_prime_data[1] = false;
        for(int p = 2; (long long)p * p <= _n; p++){
            if(!is_prime_data[p]) continue;
            for(long long q = (long long)p * p; q <= _n; q += p){
                is_prime_data[static_cast<int>(q)] = false;
            }
        }
        prefix_count[0] = 0;
        for(int i = 1; i <= _n; i++){
            prefix_count[i] = prefix_count[i - 1] + (is_prime_data[i] ? 1 : 0);
        }
    }

    int size() const{ return _n; }

    bool is_prime(int n) const{
        if(n < 0 || _n < n)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (is_prime).");
        }
        return is_prime_data[n];
    }

    int count_primes(int n) const{
        if(n < 0 || _n < n)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (count_primes).");
        }
        return prefix_count[n];
    }

    int count_primes_less(int n) const{
        if(n <= 0) return 0;
        if(_n < n - 1)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (count_primes_less).");
        }
        return prefix_count[n - 1];
    }
};

} // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_PRIME_PRIME_COUNTING_HPP_INCLUDED
