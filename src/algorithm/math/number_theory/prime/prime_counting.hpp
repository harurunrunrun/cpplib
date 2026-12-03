#ifndef CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_PRIME_PRIME_COUNTING_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_PRIME_PRIME_COUNTING_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <stdexcept>
#include <vector>

#include "../../../../structure/array/static_or_vector.hpp"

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
    static_assert(MAX_N >= -1);

private:
    static constexpr int dense_limit = 131072;
    static constexpr std::ptrdiff_t word_capacity = MAX_N < 0 ? -1 : MAX_N / 128 + 1;
    static constexpr std::ptrdiff_t rank_capacity = MAX_N < 0 || MAX_N > dense_limit
        ? word_capacity : static_cast<std::ptrdiff_t>(MAX_N) + 1;
    int _n = 0;
    cpplib_detail::StaticOrVector<std::uint64_t, word_capacity> odd_primes;
    cpplib_detail::StaticOrVector<int, rank_capacity> prefix_count;

    static bool dense_ranks(int n){
        return (MAX_N < 0 ? n : MAX_N) <= dense_limit;
    }

    bool odd_prime(int n) const{
        const std::size_t index = static_cast<std::size_t>(n / 2);
        return (odd_primes[index / 64] >> (index % 64) & 1U) != 0;
    }

    int count_through(int n) const{
        if(dense_ranks(_n)) return prefix_count[n];
        if(n < 2) return 0;
        const std::size_t index = static_cast<std::size_t>((n - 1) / 2);
        const std::size_t word = index / 64;
        const auto mask = ~std::uint64_t{0} >> (63 - index % 64);
        return 1 + prefix_count[word] + std::popcount(odd_primes[word] & mask);
    }

public:
    explicit PrimeCounting(int n = MAX_N < 0 ? 0 : MAX_N){
        build(n);
    }

    void build(int n){
        if(n < 0 || (MAX_N >= 0 && MAX_N < n))[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (build).");
        }
        const std::size_t odd_count = (static_cast<std::size_t>(n) + 1) / 2;
        const std::size_t words = (odd_count + 63) / 64;
        odd_primes.resize(static_cast<std::size_t>(n) / 128 + 1);
        const bool dense = dense_ranks(n);
        prefix_count.resize(dense ? static_cast<std::size_t>(n) + 1 : words);
        if(n % 128 == 0) odd_primes[words] = 0;
        if(dense) prefix_count[0] = 0;
        if(odd_count == 0){
            _n = n;
            return;
        }
        const auto strike = [&](std::size_t next, std::size_t end, int step){
            for(; next < end; next += step){
                odd_primes[next / 64] &= ~(std::uint64_t{1} << (next % 64));
            }
            return next;
        };
        constexpr std::size_t block_size = 32768;
        constexpr auto all = ~std::uint64_t{0};
        const std::size_t first_end = std::min(odd_count, block_size);
        std::fill_n(odd_primes.begin(), (first_end + 63) / 64, all);
        odd_primes[0] &= ~std::uint64_t{1};
        struct Progression{
            std::size_t next;
            int step;
        };
        std::vector<Progression> progressions;
        // For every int endpoint, all primes up to its square root lie in the first block.
        for(int p = 3; static_cast<long long>(p) * p <= n; p += 2){
            if(!odd_prime(p)) continue;
            const std::size_t square = (static_cast<std::size_t>(p) * p - 1) / 2;
            const std::size_t next = strike(square, first_end, p);
            if(next < odd_count) progressions.push_back({next, p});
        }
        for(std::size_t begin = block_size; begin < odd_count; begin += block_size){
            const std::size_t end = std::min(odd_count, begin + block_size);
            std::fill_n(odd_primes.begin() + begin / 64, (end - begin + 63) / 64, all);
            for(auto& progression: progressions){
                progression.next = strike(progression.next, end, progression.step);
            }
        }
        if(odd_count % 64 != 0) odd_primes[words - 1] &= all >> (64 - odd_count % 64);
        int prefix = 0;
        if(dense){
            for(int value = 1; value <= n; ++value){
                const bool odd = (value & 1) != 0;
                prefix += (value == 2) | (odd & odd_prime(value));
                prefix_count[value] = prefix;
            }
        }else{
            for(std::size_t word = 0; word < words; ++word){
                prefix_count[word] = prefix;
                prefix += std::popcount(odd_primes[word]);
            }
        }
        _n = n;
    }

    int size() const{ return _n; }

    bool is_prime(int n) const{
        if(n < 0 || _n < n)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (is_prime).");
        }
        if(dense_ranks(_n)) return n != 0 && prefix_count[n] != prefix_count[n - 1];
        const bool odd = (n & 1) != 0;
        return (n == 2) | (odd & odd_prime(n));
    }

    int count_primes(int n) const{
        if(n < 0 || _n < n)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (count_primes).");
        }
        return count_through(n);
    }

    int count_primes_less(int n) const{
        if(n <= 0) return 0;
        if(_n < n - 1)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (count_primes_less).");
        }
        return count_through(n - 1);
    }
};

} // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_PRIME_PRIME_COUNTING_HPP_INCLUDED
