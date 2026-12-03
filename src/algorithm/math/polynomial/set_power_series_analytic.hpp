#ifndef CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_SET_POWER_SERIES_ANALYTIC_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_SET_POWER_SERIES_ANALYTIC_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

template<int MOD>
struct Modint;

namespace set_power_series_analytic_detail{

template<class T>
struct RankedSetPowerSeries{
    std::size_t bit_count = 0;
    std::size_t rank_count = 0;
    std::vector<unsigned char> ranks;
    std::vector<T> coefficients;
};

template<class T>
struct RankDivision{
    static constexpr bool has_inverse = requires(const T& value){
        { value.inv() } -> std::same_as<T>;
    };

    std::vector<T> values, reciprocals;

    explicit RankDivision(std::size_t degree): values(degree + 1){
        if constexpr(has_inverse) reciprocals.resize(degree + 1);
        for(std::size_t i = 1; i <= degree; ++i){
            values[i] = T{static_cast<long long>(i)};
            if constexpr(has_inverse) reciprocals[i] = values[i].inv();
        }
    }

    T divide(const T& value, std::size_t rank) const{
        if constexpr(has_inverse) return value * reciprocals[rank];
        else return value / values[rank];
    }
};

template<bool Subtract, class T>
void accumulate_rank_products(T& value, const T* forward, const T* backward, std::ptrdiff_t count){
    for(std::ptrdiff_t i = 0; i < count; ++i){
        if constexpr(Subtract) value -= forward[i] * backward[-i];
        else value += forward[i] * backward[-i];
    }
}

template<bool Subtract, int MOD>
void accumulate_rank_products(
    Modint<MOD>& value, const Modint<MOD>* forward, const Modint<MOD>* backward, std::ptrdiff_t count
){
    if constexpr(MOD != 1){
        constexpr std::uint64_t maximum = MOD - 1;
        constexpr std::uint64_t maximum_block = std::numeric_limits<std::uint64_t>::max() / (maximum * maximum);
        // The number of products is bounded by the number of bits in a subset.
        constexpr auto block_size = static_cast<std::ptrdiff_t>(
            std::min<std::uint64_t>(maximum_block, std::numeric_limits<std::size_t>::digits));
        const auto add_block = [&](std::ptrdiff_t size){
            std::uint64_t sum = 0;
            for(std::ptrdiff_t i = 0; i < size; ++i){
                sum += static_cast<std::uint64_t>(forward[i].val()) * backward[-i].val();
            }
            const auto reduced = Modint<MOD>::raw(static_cast<int>(sum % MOD));
            if constexpr(Subtract) value -= reduced;
            else value += reduced;
        };
        for(; count > block_size; count -= block_size){
            add_block(block_size);
            forward += block_size;
            backward -= block_size;
        }
        add_block(count);
    }
}

template<class T>
RankedSetPowerSeries<T> ranked_zeta_transform(
    const std::vector<T>& series
){
    if(series.empty() || !std::has_single_bit(series.size()))[[unlikely]]{
        throw std::invalid_argument(
            "set power series size must be a nonempty power of two"
        );
    }
    const std::size_t bit_count = std::bit_width(series.size()) - 1;
    const std::size_t rank_count = bit_count + 1;
    if(rank_count > std::numeric_limits<std::size_t>::max()
        / series.size())[[unlikely]]{
        throw std::length_error("set power series is too large");
    }
    RankedSetPowerSeries<T> result{
        bit_count,
        rank_count,
        {},
        std::vector<T>(series.size() * rank_count),
    };
    result.ranks.reserve(series.size());
    result.ranks.push_back(0);
    result.coefficients[0] = series[0];
    for(std::size_t subset = 1; subset < series.size(); ++subset){
        const auto rank = result.ranks[subset >> 1] + (subset & 1);
        result.ranks.push_back(static_cast<unsigned char>(rank));
        result.coefficients[subset * rank_count + rank] = series[subset];
    }
    for(std::size_t flag = 1; flag < series.size(); flag <<= 1){
        for(std::size_t block = 0; block < series.size(); block += flag << 1){
            for(std::size_t source = block; source < block + flag; ++source){
                const auto* from = result.coefficients.data() + source * rank_count;
                auto* to = result.coefficients.data() + (source + flag) * rank_count;
                const std::size_t source_rank = result.ranks[source];
                for(std::size_t rank = 0; rank <= source_rank; ++rank) to[rank] += from[rank];
            }
        }
    }
    return result;
}

template<class T>
std::vector<T> ranked_mobius_extract(
    RankedSetPowerSeries<T> transformed
){
    const std::size_t subset_count = transformed.ranks.size();
    const std::size_t rank_count = transformed.rank_count;
    for(std::size_t flag = 1; flag < subset_count; flag <<= 1){
        for(std::size_t block = 0; block < subset_count; block += flag << 1){
            for(std::size_t source = block; source < block + flag; ++source){
                const auto* from = transformed.coefficients.data() + source * rank_count;
                auto* to = transformed.coefficients.data() + (source + flag) * rank_count;
                // この集合の上位集合へ伝わるので、集合のサイズ未満の次数は不要。
                const std::size_t first_rank = transformed.ranks[source] + 1;
                for(std::size_t rank = first_rank; rank < rank_count; ++rank) to[rank] -= from[rank];
            }
        }
    }
    std::vector<T> result(subset_count);
    for(std::size_t subset = 0; subset < subset_count; ++subset){
        result[subset] = transformed.coefficients[
            subset * rank_count + transformed.ranks[subset]
        ];
    }
    return result;
}

}  // namespace set_power_series_analytic_detail

template<class T>
std::vector<T> set_power_series_exponential(const std::vector<T>& series){
    using namespace set_power_series_analytic_detail;
    if(series.empty() || !(series[0] == T{}))[[unlikely]]{
        throw std::domain_error(
            "set power series exponential requires zero empty coefficient"
        );
    }
    RankedSetPowerSeries<T> transformed = ranked_zeta_transform(series);
    const RankDivision<T> ranks(transformed.bit_count);
    std::vector<T> derivative(transformed.rank_count);
    for(std::size_t subset = 0; subset < series.size(); ++subset){
        const std::size_t subset_rank = transformed.ranks[subset];
        auto* coefficients = transformed.coefficients.data() + subset * transformed.rank_count;
        for(std::size_t source = 1; source <= subset_rank; ++source){
            derivative[source] = ranks.values[source] * coefficients[source];
        }
        coefficients[0] = T{1};
        for(std::size_t current = 1; current <= transformed.bit_count; ++current){
            T value{};
            const std::size_t last = std::min(current, subset_rank);
            accumulate_rank_products<false>(value, derivative.data() + 1,
                coefficients + current - 1, static_cast<std::ptrdiff_t>(last));
            coefficients[current] = ranks.divide(value, current);
        }
    }
    return ranked_mobius_extract(std::move(transformed));
}

template<class T>
std::vector<T> set_power_series_logarithm(const std::vector<T>& series){
    using namespace set_power_series_analytic_detail;
    if(series.empty() || !(series[0] == T{1}))[[unlikely]]{
        throw std::domain_error(
            "set power series logarithm requires unit empty coefficient"
        );
    }
    RankedSetPowerSeries<T> transformed = ranked_zeta_transform(series);
    const RankDivision<T> ranks(transformed.bit_count);
    std::vector<T> polynomial(transformed.rank_count);
    std::vector<T> derivative(transformed.rank_count);
    for(std::size_t subset = 0; subset < series.size(); ++subset){
        const std::size_t subset_rank = transformed.ranks[subset];
        auto* coefficients = transformed.coefficients.data() + subset * transformed.rank_count;
        std::copy_n(coefficients + 1, subset_rank, polynomial.begin() + 1);
        coefficients[0] = T{};
        for(std::size_t current = 1; current <= transformed.bit_count; ++current){
            T value = ranks.values[current] * coefficients[current];
            const std::size_t first = current - std::min(current - 1, subset_rank);
            accumulate_rank_products<true>(value, derivative.data() + first,
                polynomial.data() + current - first, static_cast<std::ptrdiff_t>(current - first));
            coefficients[current] = ranks.divide(value, current);
            if constexpr(RankDivision<T>::has_inverse) derivative[current] = value;
            else derivative[current] = ranks.values[current] * coefficients[current];
        }
    }
    return ranked_mobius_extract(std::move(transformed));
}

#endif  // CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_SET_POWER_SERIES_ANALYTIC_HPP_INCLUDED
