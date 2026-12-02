#ifndef CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MULTIPLICATIVE_ASSOCIATIVE_SIEVE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MULTIPLICATIVE_ASSOCIATIVE_SIEVE_HPP_INCLUDED

#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../polynomial/multipoint_evaluation.hpp"
#include "../../polynomial/polynomial_interpolation.hpp"

namespace math{

inline constexpr std::uint64_t associative_sieve_max_n = 10'000'000'000ULL;
inline constexpr std::uint32_t associative_sieve_max_exponent = 1000;

using AssociativeSieveOperation =
    std::array<std::array<std::uint8_t, 4>, 4>;
using AssociativeSieveValue = std::array<Modint998244353, 4>;

namespace associative_sieve_internal{

using mint = Modint998244353;
using Value = AssociativeSieveValue;

inline std::uint64_t integer_square_root(std::uint64_t value){
    std::uint64_t low = 0;
    std::uint64_t high = 100'001;
    while(low + 1 < high){
        const std::uint64_t middle = low + (high - low) / 2;
        if(middle <= value / middle) low = middle;
        else high = middle;
    }
    return low;
}

class QuotientTable{
    std::uint64_t n_;
    std::uint64_t square_root_;
    std::size_t high_length_;
    std::size_t table_size_;
    std::vector<std::uint64_t> values_;

public:
    explicit QuotientTable(std::uint64_t n):
        n_(n),
        square_root_(integer_square_root(n)),
        high_length_(static_cast<std::size_t>(n / square_root_))
    {
        if(high_length_ != 1 &&
            n_ / (high_length_ - 1) == square_root_){
            --high_length_;
        }
        table_size_ = high_length_ + static_cast<std::size_t>(square_root_);
        values_.assign(table_size_, 0);
        for(std::size_t index = 1; index < high_length_; ++index){
            values_[index] = n_ / index;
        }
        for(std::uint64_t value = square_root_ + 1; value-- > 1;){
            values_[table_size_ - static_cast<std::size_t>(value)] = value;
        }
    }

    std::uint64_t square_root() const{ return square_root_; }
    std::size_t size() const{ return table_size_; }
    std::size_t first_small_index() const{ return high_length_; }
    std::uint64_t value(std::size_t index) const{ return values_[index]; }

    std::size_t divided_index(std::size_t index, std::uint64_t divisor) const{
        // floor(floor(n / index) / divisor) equals floor(n / (index * divisor)).
        const auto high_source = index * divisor;
        if(high_source < high_length_) return static_cast<std::size_t>(high_source);
        return table_size_ - static_cast<std::size_t>(values_[index] / divisor);
    }

    std::size_t index_of(std::uint64_t value) const{
        if(value == 0 || value > n_)[[unlikely]]{
            throw std::logic_error("invalid associative-sieve quotient lookup");
        }
        if(value <= square_root_){
            return table_size_ - static_cast<std::size_t>(value);
        }
        return static_cast<std::size_t>(n_ / value);
    }
};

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

inline void validate_operation(const AssociativeSieveOperation& operation){
    for(std::size_t left = 0; left < 4; ++left){
        for(std::size_t right = 0; right < 4; ++right){
            if(operation[left][right] >= 4)[[unlikely]]{
                throw std::invalid_argument("associative-sieve operation is out of range");
            }
            if(operation[left][right] != operation[right][left])[[unlikely]]{
                throw std::invalid_argument("associative-sieve operation is not commutative");
            }
        }
        if(operation[0][left] != left)[[unlikely]]{
            throw std::invalid_argument("zero is not the associative-sieve identity");
        }
    }
    for(std::size_t first = 0; first < 4; ++first){
        for(std::size_t second = 0; second < 4; ++second){
            for(std::size_t third = 0; third < 4; ++third){
                if(operation[operation[first][second]][third] !=
                    operation[first][operation[second][third]])[[unlikely]]{
                    throw std::invalid_argument("associative-sieve operation is not associative");
                }
            }
        }
    }
}

inline Polynomial<998244353> residue_power_prefix_polynomial(
    std::uint32_t exponent,
    std::uint32_t residue
){
    constexpr std::size_t capacity = associative_sieve_max_exponent + 2;
    using Interpolation = PolynomialInterpolation<mint, capacity>;
    typename Interpolation::ValueArray points{};
    typename Interpolation::ValueArray values{};
    const std::size_t sample_count = static_cast<std::size_t>(exponent) + 2;
    for(std::size_t count = 0; count < sample_count; ++count){
        points[count] = mint(static_cast<long long>(count));
        if(count == 0) continue;
        const std::uint64_t term =
            4 * static_cast<std::uint64_t>(count - 1) + residue;
        values[count] = values[count - 1] +
            mint(static_cast<long long>(term)).pow(exponent);
    }
    const Interpolation interpolation;
    const auto coefficients = interpolation.interpolate_coefficients(
        points, values, sample_count
    );
    return Polynomial<998244353>(
        coefficients.begin(),
        coefficients.begin() + static_cast<std::ptrdiff_t>(sample_count)
    );
}

inline std::vector<mint> residue_power_prefixes(
    const QuotientTable& table,
    std::uint32_t exponent,
    std::uint32_t residue
){
    std::vector<mint> result(table.size());
    const auto residue_count = [residue](std::uint64_t value){
        return value < residue ? 0 : (value - residue) / 4 + 1;
    };
    if(exponent <= 1){
        for(std::size_t index = 1; index < table.size(); ++index){
            const mint count(residue_count(table.value(index)));
            result[index] = exponent == 0
                ? count : count * (mint(2) * (count - mint(1)) + mint(residue));
        }
        return result;
    }

    // The small quotients are consecutive and can be swept directly.
    mint sum{};
    for(std::uint64_t value = 1; value <= table.square_root(); ++value){
        if(value % 4 == residue) sum += mint(value).pow(exponent);
        result[table.size() - value] = sum;
    }

    const auto high_end = table.first_small_index();
    if(high_end < 2) return result;
    std::vector<mint> points;
    points.reserve(high_end - 1);
    std::vector<std::size_t> position(high_end);
    std::uint64_t previous_count = 0;
    for(std::size_t index = 1; index < high_end; ++index){
        const auto count = residue_count(table.value(index));
        if(points.empty() || count != previous_count){
            points.emplace_back(count);
            previous_count = count;
        }
        position[index] = points.size() - 1;
    }
    const auto evaluated = multipoint_evaluation<998244353>(
        residue_power_prefix_polynomial(exponent, residue), points
    );
    for(std::size_t index = 1; index < high_end; ++index) result[index] = evaluated[position[index]];
    return result;
}

inline std::vector<Value> prime_prefix_table(
    const QuotientTable& table,
    const std::vector<std::uint32_t>& primes,
    const std::vector<mint>& prime_weights,
    std::uint32_t exponent
){
    std::vector<Value> result(table.size());
    const std::vector<mint> residue_one =
        residue_power_prefixes(table, exponent, 1);
    const std::vector<mint> residue_three =
        residue_power_prefixes(table, exponent, 3);
    for(std::size_t index = 1; index < table.size(); ++index){
        result[index][1] = residue_one[index] - mint(1);
        result[index][3] = residue_three[index];
    }

    Value primes_before{};
    for(std::size_t prime_index = 1;
        prime_index < primes.size();
        ++prime_index){
        const std::uint64_t prime = primes[prime_index];
        const std::uint64_t square = prime * prime;
        const mint weight = prime_weights[prime_index];
        const std::size_t residue = prime % 4;
        for(std::size_t index = 1; index < table.size() && table.value(index) >= square; ++index){
            const auto& source = result[table.divided_index(index, prime)];
            result[index][residue] -= weight * (source[1] - primes_before[1]);
            result[index][residue ^ 2] -= weight * (source[3] - primes_before[3]);
        }
        primes_before[residue] += weight;
    }

    const mint two_weight = mint(2).pow(exponent);
    for(std::size_t index = 1; index < table.size(); ++index){
        if(table.value(index) >= 2) result[index][2] = two_weight;
    }
    return result;
}

} // namespace associative_sieve_internal

inline std::vector<AssociativeSieveValue> associative_sieve_summatory_quotients(
    std::uint64_t n,
    std::uint32_t exponent,
    const AssociativeSieveOperation& operation
){
    using namespace associative_sieve_internal;
    if(n == 0 || n > associative_sieve_max_n)[[unlikely]]{
        throw std::invalid_argument("associative sieve requires 1 <= n <= 10^10");
    }
    if(exponent > associative_sieve_max_exponent)[[unlikely]]{
        throw std::invalid_argument("associative sieve requires exponent <= 1000");
    }
    validate_operation(operation);

    const QuotientTable table(n);
    const std::vector<std::uint32_t> primes =
        enumerate_primes(table.square_root());
    std::vector<mint> prime_weights;
    prime_weights.reserve(primes.size());
    for(const std::uint32_t prime: primes){
        prime_weights.push_back(mint(prime).pow(exponent));
    }
    const std::vector<Value> prime_prefix =
        prime_prefix_table(table, primes, prime_weights, exponent);
    std::vector<Value> result = prime_prefix;

    struct PrimePower{
        std::uint64_t value, next_value;
        mint weight, next_weight;
        std::size_t state, next_state;
    };
    std::vector<PrimePower> powers;
    for(std::size_t reversed = primes.size(); reversed > 0; --reversed){
        const std::size_t prime_index = reversed - 1;
        const std::uint64_t prime = primes[prime_index];
        const mint prime_weight = prime_weights[prime_index];
        const Value& primes_through_current = prime_prefix[table.index_of(prime)];
        powers.clear();
        std::uint64_t value = prime;
        mint weight = prime_weight;
        std::size_t state = prime % 4;
        const auto upper = n / prime;
        while(value <= upper){
            const auto next_value = value * prime;
            const auto next_weight = weight * prime_weight;
            const std::size_t next_state = (state + prime) % 4;
            powers.push_back({value, next_value, weight, next_weight, state, next_state});
            value = next_value;
            weight = next_weight;
            state = next_state;
        }

        for(std::size_t index = 1; index < table.size() && table.value(index) >= prime * prime; ++index){
            const auto limit = table.value(index);
            auto& destination = result[index];
            for(const auto& power: powers){
                if(power.next_value > limit) break;
                const auto& source = result[table.divided_index(index, power.value)];
                const auto& transition = operation[power.state];
                for(std::size_t residue = 0; residue < 4; ++residue){
                    destination[transition[residue]] += power.weight
                        * (source[residue] - primes_through_current[residue]);
                }
                destination[power.next_state] += power.next_weight;
            }
        }
    }

    std::vector<AssociativeSieveValue> answers;
    answers.reserve(static_cast<std::size_t>(table.square_root()));
    for(std::size_t index = 1;
        index <= static_cast<std::size_t>(table.square_root());
        ++index){
        result[index][0] += mint(1);
        answers.push_back(result[index]);
    }
    return answers;
}

} // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MULTIPLICATIVE_ASSOCIATIVE_SIEVE_HPP_INCLUDED
