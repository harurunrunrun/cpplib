#ifndef CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MULTIPLICATIVE_DIRICHLET_PREFIX_CONVOLUTION_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MULTIPLICATIVE_DIRICHLET_PREFIX_CONVOLUTION_HPP_INCLUDED

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

template<int MOD>
struct Modint;

namespace math{
namespace dirichlet_prefix_detail{

inline std::uint64_t floor_square_root(std::uint64_t value){
    std::uint64_t root = static_cast<std::uint64_t>(
        std::sqrt(static_cast<long double>(value))
    );
    while(root < value / (root + 1)) ++root;
    while(root > value / root) --root;
    return root;
}

class QuotientIndex{
    std::uint64_t maximum_;
    std::uint64_t square_root_;
    std::size_t size_;

public:
    explicit QuotientIndex(std::uint64_t maximum)
        : maximum_(maximum),
          square_root_(floor_square_root(maximum)),
          size_(static_cast<std::size_t>(
              2 * square_root_ - (maximum_ / square_root_ == square_root_)
          )) {}

    std::uint64_t square_root() const{
        return square_root_;
    }

    std::size_t size() const{
        return size_;
    }

    std::size_t ordinal(std::uint64_t value) const{
        if(value <= square_root_){
            return static_cast<std::size_t>(value);
        }
        return size_ - static_cast<std::size_t>(maximum_ / value) + 1;
    }
};

template<class T>
struct CrossSum{
    static constexpr bool telescope_lower_bounds = false;
    T value{};

    void add(const T& a, const T& b, const T& c, const T& d){ value += a * b + c * d; }
    T finish() const{ return value; }
};

template<int MOD>
struct CrossSum<Modint<MOD>>{
    static constexpr bool telescope_lower_bounds = true;
    std::uint64_t accumulator = 0;
    unsigned terms = 0;

    using Mint = Modint<MOD>;

    static std::uint64_t sum_of_products(const Mint& a, const Mint& b, const Mint& c, const Mint& d){
        return static_cast<std::uint64_t>(a.val()) * b.val()
            + static_cast<std::uint64_t>(c.val()) * d.val();
    }

    static Mint reduce_products(const Mint& a, const Mint& b, const Mint& c, const Mint& d){
        return Mint::raw(static_cast<int>(sum_of_products(a, b, c, d) % MOD));
    }

    void add(const Mint& a, const Mint& b, const Mint& c, const Mint& d){
        if constexpr(MOD > 1){
            constexpr std::uint64_t maximum = MOD - 1;
            constexpr auto block = std::min<std::uint64_t>(256,
                (std::numeric_limits<std::uint64_t>::max() - maximum) / (2 * maximum * maximum));
            accumulator += sum_of_products(a, b, c, d);
            if(++terms == block){
                accumulator %= MOD;
                terms = 0;
            }
        }
    }

    Mint finish() const{ return Mint::raw(static_cast<int>(accumulator % MOD)); }
};

template<bool Reverse, class T, class Callback>
void accumulate_cross_terms(
    std::uint64_t maximum,
    const QuotientIndex& index,
    std::vector<T>& result,
    const std::vector<T>& first,
    const std::vector<T>& second,
    Callback&& finalize
){
    const std::size_t count = index.size();
    const std::size_t root = static_cast<std::size_t>(index.square_root());
    struct Coefficients{
        T first;
        T second;
    };
    std::vector<Coefficients> small_terms(root + 1);
    constexpr bool telescope_lower_bounds = CrossSum<T>::telescope_lower_bounds;
    // Modular division supplies the negated divisor once for all cross terms.
    constexpr bool negate_second = Reverse && !telescope_lower_bounds;
    std::vector<T> lower_cross;
    if constexpr(telescope_lower_bounds) lower_cross.resize(root + 1);

    const auto coefficients = [&](std::size_t begin, std::size_t end){
        return Coefficients{
            first[end] - first[begin - 1],
            negate_second ? second[begin - 1] - second[end] : second[end] - second[begin - 1]
        };
    };
    const auto cross = [](const Coefficients& x, const Coefficients& y){
        if constexpr(telescope_lower_bounds){
            return CrossSum<T>::reduce_products(x.first, y.second, y.first, x.second);
        }else{
            return x.first * y.second + y.first * x.second;
        }
    };
    const auto prefix = [&](std::size_t end){
        return Coefficients{first[end], negate_second ? T{} - second[end] : second[end]};
    };
    const auto add_interval = [&](std::size_t begin, std::size_t end, const T& contribution){
        result[begin] += contribution;
        if(end < count) result[end + 1] -= contribution;
    };

    for(std::size_t order = 2; order <= count; ++order){
        if(order > root){
            const std::size_t denominator = count - order + 1;
            const std::uint64_t quotient = maximum / denominator;
            if(quotient / 2 > std::max<std::size_t>(2, denominator)){
                const std::uint64_t last_large = quotient / (static_cast<std::uint64_t>(root) + 1);
                const auto sum_terms = [&](auto value){
                    CrossSum<T> contribution;
                    const auto add = [&](std::size_t x, std::size_t y_last){
                        const auto& term = small_terms[x];
                        const auto interval = [&]{
                            if constexpr(telescope_lower_bounds) return prefix(y_last);
                            else return coefficients(std::max(x, denominator) + 1, y_last);
                        }();
                        contribution.add(term.first, interval.second, interval.first, term.second);
                    };
                    using Quotient = decltype(value);
                    Quotient x = 2;
                    // Quotients above sqrt(N) have ordinals spaced by denominator.
                    std::size_t y_last = count + 1 - 2 * denominator;
                    for(; x <= last_large; ++x, y_last -= denominator){
                        add(x, y_last);
                    }
                    if(x <= denominator){
                        const auto fixed_small = std::min(static_cast<Quotient>(denominator),
                            value / (static_cast<Quotient>(denominator) + 1));
                        for(; x <= fixed_small; ++x){
                            add(x, static_cast<std::size_t>(value / x));
                        }
                    }
                    if(x > denominator){
                        for(;; ++x){
                            y_last = static_cast<std::size_t>(value / x);
                            if(y_last <= x) break;
                            add(x, y_last);
                        }
                    }
                    if constexpr(telescope_lower_bounds){
                        // The lower ordinal is constant up to denominator and equals x after it.
                        const auto last_x = static_cast<std::size_t>(x) - 1;
                        const std::size_t fixed = std::min(denominator, last_x);
                        return contribution.finish() - cross(coefficients(2, fixed), prefix(denominator))
                            - (lower_cross[last_x] - lower_cross[fixed]);
                    }
                    return contribution.finish();
                };
                add_interval(order, order, quotient <= std::numeric_limits<std::uint32_t>::max()
                    ? sum_terms(static_cast<std::uint32_t>(quotient)) : sum_terms(quotient));
            }
        }

        result[order] = finalize(order);

        if(order <= root){
            const std::size_t x = order;
            const Coefficients current = coefficients(x, x);
            // 除算時は、この位置までの結果が確定したところで係数を保存する。
            small_terms[x] = current;
            if constexpr(telescope_lower_bounds){
                lower_cross[x] = lower_cross[x - 1] + cross(current, prefix(x));
            }
            const std::uint64_t quotient = maximum / x;
            const std::size_t last = count - x + 1;
            const std::size_t last_y = std::min<std::uint64_t>(x - 1, quotient / x);
            if constexpr(telescope_lower_bounds){
                if(last_y >= 2){
                    const std::size_t last_small_y = std::min(last_y, root / x);
                    for(std::size_t y = 2; y <= last_small_y; ++y){
                        result[x * y] += cross(current, small_terms[y]);
                    }
                    const auto scatter_large = [&](auto value){
                        using Quotient = decltype(value);
                        for(std::size_t y = std::max<std::size_t>(2, last_small_y + 1); y <= last_y; ++y){
                            const std::size_t begin = count - value / static_cast<Quotient>(y) + 1;
                            result[begin] += cross(current, small_terms[y]);
                        }
                    };
                    if(quotient <= std::numeric_limits<std::uint32_t>::max()){
                        scatter_large(static_cast<std::uint32_t>(quotient));
                    }else{
                        scatter_large(quotient);
                    }
                }
            }else{
                for(std::size_t y = 2; y <= last_y; ++y){
                    const std::uint64_t product = static_cast<std::uint64_t>(x) * y;
                    const std::size_t begin = product <= root
                        ? static_cast<std::size_t>(product) : count - quotient / y + 1;
                    result[begin] += cross(current, small_terms[y]);
                }
            }
            if(last_y >= 2){
                // All these intervals end at last, so their coefficients telescope.
                result[last + 1] -= cross(current, coefficients(2, last_y));
            }
            add_interval(index.ordinal(static_cast<std::uint64_t>(x) * x), count,
                         current.first * current.second);
        }
    }
}

template<class T>
std::vector<T> add_sentinel(
    const std::vector<T>& values,
    std::size_t expected_size
){
    if(values.size() != expected_size){
        throw std::invalid_argument(
            "Dirichlet prefix table has an invalid size"
        );
    }
    std::vector<T> result(expected_size + 1);
    std::copy(values.begin(), values.end(), result.begin() + 1);
    return result;
}

template<class T>
std::vector<T> remove_sentinel(std::vector<T>&& values){
    return std::vector<T>(values.begin() + 1, values.end());
}

} // namespace dirichlet_prefix_detail

template<class T>
std::vector<T> dirichlet_prefix_convolution(
    std::uint64_t maximum,
    const std::vector<T>& first_prefix,
    const std::vector<T>& second_prefix
){
    if(maximum == 0){
        throw std::invalid_argument(
            "Dirichlet prefix convolution requires a positive maximum"
        );
    }
    const dirichlet_prefix_detail::QuotientIndex index(maximum);
    const std::size_t count = index.size();
    const std::vector<T> first =
        dirichlet_prefix_detail::add_sentinel(first_prefix, count);
    const std::vector<T> second =
        dirichlet_prefix_detail::add_sentinel(second_prefix, count);
    std::vector<T> result(count + 1);
    result[1] = first[1] * second[1];
    dirichlet_prefix_detail::accumulate_cross_terms<false>(
        maximum,
        index,
        result,
        first,
        second,
        [&](std::size_t order){
            return result[order]
                + (first[order] - first[order - 1]) * second[1]
                + (second[order] - second[order - 1]) * first[1];
        }
    );
    for(std::size_t order = 1; order <= count; ++order){
        result[order] += result[order - 1];
    }
    return dirichlet_prefix_detail::remove_sentinel(std::move(result));
}

template<class T>
std::vector<T> dirichlet_prefix_division(
    std::uint64_t maximum,
    const std::vector<T>& dividend_prefix,
    const std::vector<T>& divisor_prefix
){
    if(maximum == 0){
        throw std::invalid_argument(
            "Dirichlet prefix division requires a positive maximum"
        );
    }
    const dirichlet_prefix_detail::QuotientIndex index(maximum);
    const std::size_t count = index.size();
    std::vector<T> result =
        dirichlet_prefix_detail::add_sentinel(dividend_prefix, count);
    std::vector<T> divisor_values =
        dirichlet_prefix_detail::add_sentinel(divisor_prefix, count);
    const auto& divisor = divisor_values;
    const T unit_inverse = T{1} / divisor[1];
    constexpr bool negate_divisor = dirichlet_prefix_detail::CrossSum<T>::telescope_lower_bounds;
    if constexpr(negate_divisor){
        for(auto& value: divisor_values) value = -value;
    }
    for(std::size_t order = count; order >= 2; --order){
        result[order] -= result[order - 1];
    }
    result[0] = T{};
    result[1] *= unit_inverse;
    dirichlet_prefix_detail::accumulate_cross_terms<true>(
        maximum,
        index,
        result,
        result,
        divisor,
        [&](std::size_t order){
            if constexpr(negate_divisor){
                return unit_inverse * (
                    result[order] + (divisor[order] - divisor[order - 1]) * result[1]
                ) + result[order - 1];
            }else{
                return unit_inverse * (
                    result[order] - (divisor[order] - divisor[order - 1]) * result[1]
                ) + result[order - 1];
            }
        }
    );
    return dirichlet_prefix_detail::remove_sentinel(std::move(result));
}

template<class T>
std::vector<T> dirichlet_prefix_inverse(
    std::uint64_t maximum,
    const std::vector<T>& prefix
){
    if(maximum == 0){
        throw std::invalid_argument(
            "Dirichlet prefix inverse requires a positive maximum"
        );
    }
    const dirichlet_prefix_detail::QuotientIndex index(maximum);
    return dirichlet_prefix_division(
        maximum,
        std::vector<T>(index.size(), T{1}),
        prefix
    );
}

} // namespace math

#endif  // CPPLIB_SRC_ALGORITHM_MATH_NUMBER_THEORY_MULTIPLICATIVE_DIRICHLET_PREFIX_CONVOLUTION_HPP_INCLUDED
