#ifndef CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MULTIPLICATIVE_SUM_OF_MULTIPLICATIVE_FUNCTION_LARGE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MULTIPLICATIVE_SUM_OF_MULTIPLICATIVE_FUNCTION_LARGE_HPP_INCLUDED

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "../../../../structure/modint/modint.hpp"

namespace math{

inline constexpr std::uint64_t sum_multiplicative_function_large_max_n =
    10'000'000'000'000ULL;

template<int MOD>
struct LargePrimePrefixComponents{
    using mint = Modint<MOD>;

    std::vector<mint> prime_count;
    std::vector<mint> prime_sum;
};

template<int MOD>
struct LinearPrimePowerMultiplicativeFunction{
    using mint = Modint<MOD>;

    mint exponent_coefficient;
    mint prime_coefficient;

    mint operator()(std::uint64_t prime, std::uint32_t exponent) const{
        return exponent_coefficient * mint(static_cast<long long>(exponent)) +
            prime_coefficient *
            mint(static_cast<long long>(prime % static_cast<std::uint64_t>(MOD)));
    }
};

namespace sum_multiplicative_function_large_internal{

inline std::uint64_t integer_square_root(std::uint64_t value){
    if(value == 0) return 0;
    std::uint64_t low = 1;
    std::uint64_t high = std::min<std::uint64_t>(value, 4'000'000) + 1;
    while(low + 1 < high){
        const std::uint64_t middle = low + (high - low) / 2;
        if(middle <= value / middle) low = middle;
        else high = middle;
    }
    return low;
}

inline std::vector<std::uint32_t> enumerate_primes(std::uint64_t limit){
    std::vector<bool> composite(static_cast<std::size_t>(limit + 1), false);
    std::vector<std::uint32_t> primes;
    for(std::uint64_t value = 2; value <= limit; ++value){
        if(composite[static_cast<std::size_t>(value)]) continue;
        primes.push_back(static_cast<std::uint32_t>(value));
        if(value <= limit / value){
            for(std::uint64_t multiple = value * value;
                multiple <= limit;
                multiple += value){
                composite[static_cast<std::size_t>(multiple)] = true;
            }
        }
    }
    return primes;
}

} // namespace sum_multiplicative_function_large_internal

template<int MOD>
class LargeMultiplicativeFunctionSummatory{
public:
    using mint = Modint<MOD>;
    using Components = LargePrimePrefixComponents<MOD>;

private:
    struct PrimePrefixPair{
        mint count;
        mint sum;

        void subtract(const PrimePrefixPair& other){
            count -= other.count;
            sum -= other.sum;
        }
    };

    std::uint64_t n_ = 0;
    std::uint64_t square_root_ = 0;
    std::size_t high_length_ = 0;
    std::size_t table_size_ = 0;
    std::vector<std::uint32_t> primes_;

    std::size_t quotient_index(std::uint64_t quotient, std::uint64_t divisor) const{
        if(quotient <= square_root_){
            return table_size_ - static_cast<std::size_t>(quotient);
        }
        // sqrt(n) を超える商は除数が一意なので、n / quotient を計算し直さない。
        return static_cast<std::size_t>(divisor);
    }

    template<class PrimePowerFunction>
    class Runner{
        static constexpr bool linear_function = std::is_same_v<
            PrimePowerFunction, LinearPrimePowerMultiplicativeFunction<MOD>
        >;
        struct PrimeData{
            mint prefix_before, first_power, second_power;
        };
        const LargeMultiplicativeFunctionSummatory& owner_;
        const std::vector<mint>& prime_prefix_;
        PrimePowerFunction function_;
        mint answer_;
        std::vector<PrimeData> prime_data_;

        mint prime_power(std::size_t index, std::uint32_t exponent){
            if constexpr(linear_function){
                if(exponent == 1) return prime_data_[index].first_power;
                if(exponent == 2) return prime_data_[index].second_power;
            }
            const std::uint64_t prime = owner_.primes_[index];
            return function_(prime, exponent);
        }

        template<class Word>
        mint leaf_sum(std::size_t first, Word limit, std::uint64_t product){
            constexpr auto block_size = []{
                if constexpr(MOD == 1) return std::uint64_t{256};
                else{
                    constexpr std::uint64_t maximum = MOD - 1;
                    return std::min<std::uint64_t>(256,
                        (std::numeric_limits<std::uint64_t>::max() - maximum) / (maximum * (maximum + 1)));
                }
            }();
            std::uint64_t accumulator = 0, count = 0;
            for(std::size_t next = first; next < owner_.primes_.size(); ++next){
                const auto p = owner_.primes_[next];
                if(static_cast<std::uint64_t>(p) * p > limit) break;
                const auto index = owner_.quotient_index(limit / p, product * p);
                const auto second = prime_power(next, 2);
                const auto first_power = prime_power(next, 1);
                const auto difference = prime_prefix_[index] - prime_data_[next].prefix_before;
                // 各項は (MOD-1)*MOD 以下。安全な項数ずつ加えて剰余を取る。
                accumulator += second.val()
                    + static_cast<std::uint64_t>(first_power.val()) * difference.val();
                if(++count == block_size){
                    accumulator %= MOD;
                    count = 0;
                }
            }
            return mint::raw(static_cast<int>(accumulator % MOD));
        }

        void dfs(
            std::size_t prime_index,
            std::uint32_t exponent,
            std::uint64_t product,
            mint current
        ){
            const std::uint64_t prime = owner_.primes_[prime_index];
            answer_ += current * prime_power(prime_index, exponent + 1);

            const std::uint64_t limit = owner_.n_ / product;
            const std::uint64_t prime_square = prime * prime;
            if(prime_square <= limit){
                dfs(
                    prime_index,
                    exponent + 1,
                    product * prime,
                    current
                );
            }

            current *= prime_power(prime_index, exponent);
            answer_ += current * (
                prime_prefix_[owner_.quotient_index(limit, product)] -
                prime_data_[prime_index].prefix_before
            );

            std::size_t next = prime_index + 1;
            for(; next < owner_.primes_.size(); ++next){
                const std::uint64_t next_prime = owner_.primes_[next];
                // (2^21)^3 は対応する n の上限より大きい。
                if(next_prime >= (1ULL << 21) ||
                    next_prime * next_prime * next_prime > limit) break;
                dfs(next, 1, product * next_prime, current);
            }
            if(next < owner_.primes_.size()
                && static_cast<std::uint64_t>(owner_.primes_[next]) * owner_.primes_[next] <= limit){
                const mint contribution = limit <= std::numeric_limits<std::uint32_t>::max()
                    ? leaf_sum(next, static_cast<std::uint32_t>(limit), product)
                    : leaf_sum(next, limit, product);
                answer_ += current * contribution;
            }
        }

    public:
        Runner(
            const LargeMultiplicativeFunctionSummatory& owner,
            const std::vector<mint>& prime_prefix,
            PrimePowerFunction function
        ):
            owner_(owner),
            prime_prefix_(prime_prefix),
            function_(std::move(function))
        {
            prime_data_.reserve(owner_.primes_.size());
            for(auto prime: owner_.primes_){
                PrimeData data{prime_prefix_[owner_.table_size_ - prime], {}, {}};
                if constexpr(linear_function){
                    data.first_power = function_(prime, 1);
                    data.second_power = function_(prime, 2);
                }
                prime_data_.push_back(data);
            }
        }

        mint run(){
            if(owner_.n_ == 0) return mint(0);
            answer_ = prime_prefix_[1] + mint(1);
            for(std::size_t index = 0; index < owner_.primes_.size(); ++index){
                dfs(index, 1, owner_.primes_[index], mint(1));
            }
            return answer_;
        }
    };

public:
    explicit LargeMultiplicativeFunctionSummatory(std::uint64_t n):
        n_(n)
    {
        static_assert(MOD >= 1);
        if(n_ > sum_multiplicative_function_large_max_n)[[unlikely]]{
            throw std::invalid_argument(
                "LargeMultiplicativeFunctionSummatory supports n <= 10^13"
            );
        }
        if(n_ == 0) return;

        square_root_ =
            sum_multiplicative_function_large_internal::integer_square_root(n_);
        high_length_ = static_cast<std::size_t>(n_ / square_root_);
        if(high_length_ != 1 &&
            n_ / (high_length_ - 1) == square_root_){
            --high_length_;
        }
        table_size_ = high_length_ + static_cast<std::size_t>(square_root_);
        primes_ =
            sum_multiplicative_function_large_internal::enumerate_primes(
                square_root_
            );
    }

    std::uint64_t limit() const{ return n_; }
    std::size_t quotient_table_size() const{ return table_size_; }

    std::vector<std::uint64_t> quotient_values() const{
        std::vector<std::uint64_t> result(table_size_);
        for(std::size_t index = 1; index < high_length_; ++index){
            result[index] = n_ / index;
        }
        for(std::uint64_t value = square_root_ + 1; value-- > 1;){
            result[table_size_ - static_cast<std::size_t>(value)] = value;
        }
        return result;
    }

    Components prime_prefix_components() const{
        if(n_ == 0) return {};

        const auto odd_index = [](std::uint64_t value){
            return static_cast<std::size_t>((value - 1) / 2);
        };
        const auto initial_odd_prefix = [](std::size_t index){
            const mint terms(static_cast<long long>(index + 1));
            return PrimePrefixPair{
                mint(static_cast<long long>(index)), terms * terms - mint(1)
            };
        };

        std::vector<PrimePrefixPair> high(high_length_);
        for(std::size_t index = 1; index < high_length_; ++index){
            high[index] = initial_odd_prefix(odd_index(n_ / index));
        }

        std::vector<PrimePrefixPair> low(odd_index(square_root_) + 1);
        for(std::size_t index = 0; index < low.size(); ++index){
            low[index] = initial_odd_prefix(index);
        }

        // 奇数だけを篩い、素数 2 は結果を復元するときに加える。
        for(std::size_t prime_index = 1;
            prime_index < primes_.size();
            ++prime_index){
            const std::uint64_t prime = primes_[prime_index];
            const std::uint64_t square = prime * prime;
            const PrimePrefixPair before = low[odd_index(prime - 1)];
            const mint prime_value(static_cast<long long>(prime));
            const auto removed = [&](const PrimePrefixPair& source){
                return PrimePrefixPair{
                    source.count - before.count,
                    (source.sum - before.sum) * prime_value
                };
            };

            const std::uint64_t high_end = std::min<std::uint64_t>(
                high_length_ - 1, n_ / square
            );
            const std::uint64_t last_high_source = std::min<std::uint64_t>(
                high_end, (high_length_ - 1) / prime
            );
            std::uint64_t index = 1;
            for(; index <= last_high_source; ++index){
                high[index].subtract(removed(high[index * prime]));
            }
            const std::uint64_t divided = n_ / prime;
            const std::uint64_t direct_end = std::min(high_end,
                2 * static_cast<std::uint64_t>(std::sqrt(static_cast<double>(divided)))
            );
            for(; index <= direct_end; ++index){
                high[index].subtract(removed(low[odd_index(divided / index)]));
            }
            // 同じ奇数上限を参照する連続区間で、除算と減算量の計算を共有する。
            while(index <= high_end){
                const std::size_t source = odd_index(divided / index);
                const std::uint64_t last = std::min(high_end, divided / (2 * source + 1));
                const PrimePrefixPair decrease = removed(low[source]);
                for(; index <= last; ++index) high[index].subtract(decrease);
            }

            const std::size_t square_index = odd_index(square);
            std::size_t low_index = low.size() - 1;
            while(low_index >= square_index){
                const std::size_t source = odd_index((2 * low_index + 1) / prime);
                const std::size_t first = std::max(square_index,
                    odd_index((2 * source + 1) * prime));
                const PrimePrefixPair decrease = removed(low[source]);
                for(; low_index >= first; --low_index) low[low_index].subtract(decrease);
            }
        }

        Components result;
        result.prime_count.reserve(table_size_);
        result.prime_sum.reserve(table_size_);
        result.prime_count.emplace_back(0);
        result.prime_sum.emplace_back(0);
        const auto append_with_two = [&](const PrimePrefixPair& prefix){
            result.prime_count.push_back(prefix.count + mint(1));
            result.prime_sum.push_back(prefix.sum + mint(2));
        };
        for(std::size_t index = 1; index < high.size(); ++index){
            append_with_two(high[index]);
        }
        for(std::uint64_t value = square_root_; value >= 2; --value){
            append_with_two(low[odd_index(value)]);
        }
        result.prime_count.emplace_back(0);
        result.prime_sum.emplace_back(0);
        return result;
    }

    template<class PrimePowerFunction>
    mint sum(
        PrimePowerFunction function,
        const std::vector<mint>& prime_prefix
    ) const{
        if(n_ == 0){
            if(!prime_prefix.empty())[[unlikely]]{
                throw std::invalid_argument(
                    "prime prefix table must be empty for n = 0"
                );
            }
            return mint(0);
        }
        if(prime_prefix.size() != table_size_)[[unlikely]]{
            throw std::invalid_argument("prime prefix table size mismatch");
        }
        return Runner<PrimePowerFunction>(
            *this, prime_prefix, std::move(function)
        ).run();
    }
};

template<int MOD = 469762049>
Modint<MOD> sum_of_multiplicative_function_large(
    std::uint64_t n,
    Modint<MOD> exponent_coefficient,
    Modint<MOD> prime_coefficient
){
    if(n == 0) return Modint<MOD>(0);
    if(n <= sum_multiplicative_function_large_max_n &&
       exponent_coefficient == Modint<MOD>(0) && prime_coefficient == Modint<MOD>(0)){
        return Modint<MOD>(1);
    }
    LargeMultiplicativeFunctionSummatory<MOD> summatory(n);

    auto components = summatory.prime_prefix_components();
    for(std::size_t index = 0;
        index < components.prime_count.size();
        ++index){
        components.prime_count[index] =
            components.prime_count[index] * exponent_coefficient +
            components.prime_sum[index] * prime_coefficient;
    }
    std::vector<Modint<MOD>>().swap(components.prime_sum);

    const LinearPrimePowerMultiplicativeFunction<MOD> function{
        exponent_coefficient,
        prime_coefficient
    };
    return summatory.sum(function, components.prime_count);
}

} // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MULTIPLICATIVE_SUM_OF_MULTIPLICATIVE_FUNCTION_LARGE_HPP_INCLUDED
