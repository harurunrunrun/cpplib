#ifndef CPPLIB_SRC_ALGORITHM_MATH_COMBINATORICS_SUBSET_SUM_COUNTS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_COMBINATORICS_SUBSET_SUM_COUNTS_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>
#include "../../fft/formal_power_series/formal_power_series.hpp"

namespace subset_sum_counts_internal{

template<int MOD>
std::vector<Modint<MOD>> reciprocals(int limit){
    using Mint = Modint<MOD>;
    std::vector<Mint> inverse(limit + 1);
    if(limit > 0) inverse[1] = Mint(1);
    for(int k = 2; k <= limit; ++k) inverse[k] = -Mint(MOD / k) * inverse[MOD % k];
    return inverse;
}

template<int MOD, bool Alternating>
std::vector<Modint<MOD>> expand(const std::vector<Modint<MOD>>& frequency, int first){
    using Mint = Modint<MOD>;
    const int limit = static_cast<int>(frequency.size()) - 1;
    const auto inverse = reciprocals<MOD>(limit / first);
    std::vector<Mint> logarithm(frequency.size());
    for(int step = first; step <= limit; ++step){
        if(frequency[step] == Mint(0)) continue;
        for(int k = 1; k <= limit / step; ++k){
            const Mint term = frequency[step] * inverse[k];
            if constexpr(Alternating){
                if((k & 1) == 0){
                    logarithm[k * step] -= term;
                    continue;
                }
            }
            logarithm[k * step] += term;
        }
    }
    return fps_exp<MOD>(logarithm, limit + 1);
}

template<int MOD>
std::vector<Modint<MOD>> scatter(
    std::vector<Modint<MOD>> coefficients, int stride, int maximum, Modint<MOD> scale
){
    using Mint = Modint<MOD>;
    if(stride == 1){
        if(scale != Mint(1)) for(auto& value: coefficients) value *= scale;
        coefficients.resize(maximum + 1);
        return coefficients;
    }
    std::vector<Mint> result(maximum + 1);
    for(std::size_t i = 0; i < coefficients.size(); ++i) result[i * stride] = coefficients[i] * scale;
    return result;
}

} // namespace subset_sum_counts_internal

template<int MOD = 998244353>
std::vector<Modint<MOD>> subset_sum_counts(const std::vector<int>& weights, int maximum){
    if(maximum < 0 || maximum >= MOD) throw std::invalid_argument("subset_sum_counts: invalid maximum");
    using Mint = Modint<MOD>;
    Mint scale(1);
    int stride = 0, degree = 0, minimum = maximum + 1;
    std::size_t count = 0;
    bool homogeneous = true;
    for(int weight: weights){
        if(weight < 0) throw std::invalid_argument("subset_sum_counts: negative weight");
        if(weight == 0){
            scale += scale;
        }else if(weight <= maximum){
            homogeneous = homogeneous && (count == 0 || weight == minimum);
            minimum = std::min(minimum, weight);
            if(stride != 1) stride = std::gcd(stride, weight);
            degree += std::min(weight, maximum - degree);
            ++count;
        }
    }
    if(stride == 0){
        std::vector<Mint> result(maximum + 1);
        result[0] = scale;
        return result;
    }
    if(homogeneous){
        std::vector<Mint> result(maximum + 1);
        const int limit = static_cast<int>(std::min(count, static_cast<std::size_t>(degree / stride)));
        const auto inverse = subset_sum_counts_internal::reciprocals<MOD>(limit);
        const Mint multiplicity(static_cast<long long>(count % MOD));
        Mint coefficient = scale;
        for(int i = 0; i < limit; ++i){
            result[i * stride] = coefficient;
            coefficient *= (multiplicity - Mint(i)) * inverse[i + 1];
        }
        result[limit * stride] = coefficient;
        return result;
    }

    std::vector<Mint> frequency(degree / stride + 1);
    for(int weight: weights){
        if(weight > 0 && weight <= maximum) frequency[weight / stride] += Mint(1);
    }
    return subset_sum_counts_internal::scatter<MOD>(
        subset_sum_counts_internal::expand<MOD, true>(frequency, minimum / stride), stride, maximum, scale);
}

template<int MOD = 998244353>
std::vector<Modint<MOD>> bounded_partition_counts(
    const std::vector<std::pair<int, std::uint64_t>>& types, int maximum
){
    if(maximum < 0 || maximum >= MOD) throw std::invalid_argument("bounded_partition_counts: invalid maximum");
    using Mint = Modint<MOD>;
    int stride = 0, degree = 0, minimum = maximum + 1;
    std::size_t eligible = 0;
    for(const auto& [weight, count]: types){
        if(weight <= 0) throw std::invalid_argument("bounded_partition_counts: nonpositive weight");
        if(weight > maximum || count == 0) continue;
        ++eligible;
        minimum = std::min(minimum, weight);
        if(stride != 1) stride = std::gcd(stride, weight);
        if(degree < maximum){
            const auto part_degree = static_cast<__uint128_t>(count) * weight;
            degree += static_cast<int>(std::min<__uint128_t>(part_degree, maximum - degree));
        }
    }
    if(eligible <= 1){
        std::vector<Mint> result(maximum + 1);
        result[0] = Mint(1);
        if(eligible == 1){
            for(int i = 1; i <= degree / stride; ++i) result[i * stride] = Mint(1);
        }
        return result;
    }

    const int limit = degree / stride;
    std::vector<Mint> multiplicity(limit + 1);
    for(const auto& [weight, count]: types){
        if(weight > maximum || count == 0) continue;
        const int step = weight / stride;
        multiplicity[step] += Mint(1);
        const auto cutoff = (static_cast<__uint128_t>(count) + 1) * step;
        if(cutoff <= static_cast<unsigned int>(limit)) multiplicity[static_cast<std::size_t>(cutoff)] -= Mint(1);
    }
    return subset_sum_counts_internal::scatter<MOD>(
        subset_sum_counts_internal::expand<MOD, false>(multiplicity, minimum / stride), stride, maximum, Mint(1));
}

#endif  // CPPLIB_SRC_ALGORITHM_MATH_COMBINATORICS_SUBSET_SUM_COUNTS_HPP_INCLUDED
