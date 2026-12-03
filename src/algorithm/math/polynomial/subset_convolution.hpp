#ifndef CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_SUBSET_CONVOLUTION_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_SUBSET_CONVOLUTION_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

template<int MOD>
struct Modint;
template<int MOD>
struct FastModint;

namespace subset_convolution_detail{

template<class T>
T rank_product(const T* left, const T* right, std::size_t rank, std::size_t maximum){
    T result{};
    for(std::size_t i = rank - maximum; i <= maximum; ++i){
        result += left[i] * right[rank - i];
    }
    return result;
}

template<int MOD, class Mint>
Mint modular_rank_product(
    const Mint* left,
    const Mint* right,
    std::size_t rank,
    std::size_t maximum
){
    if constexpr(MOD == 1) return {};
    else{
        constexpr std::uint64_t max_residue = MOD - 1;
        constexpr std::uint64_t max_product = max_residue * max_residue;
        constexpr std::uint64_t block =
            (std::numeric_limits<std::uint64_t>::max() - max_residue) / max_product;
        std::uint64_t accumulator = 0;
        for(std::size_t i = rank - maximum; i <= maximum;){
            const auto last = i + std::min<std::uint64_t>(block, maximum + 1 - i);
            for(; i < last; ++i){
                accumulator += static_cast<std::uint64_t>(left[i].val()) * right[rank - i].val();
            }
            accumulator %= MOD;
        }
        return Mint::raw(static_cast<int>(accumulator));
    }
}

template<class T>
void rank_products(
    T* product, const T* left, const T* right,
    std::size_t maximum, std::size_t limit
){
    for(std::size_t rank = maximum; rank <= limit; ++rank){
        product[rank - maximum] = rank_product(left, right, rank, maximum);
    }
}

template<int MOD, class Mint>
void modular_rank_products(
    Mint* product, const Mint* left, const Mint* right,
    std::size_t maximum, std::size_t limit
){
    if constexpr(MOD == 1) std::fill_n(product, limit - maximum + 1, Mint{});
    else{
        constexpr std::uint64_t max_residue = MOD - 1;
        constexpr std::uint64_t block =
            (std::numeric_limits<std::uint64_t>::max() - max_residue) / (max_residue * max_residue);
        if(maximum < block){
            std::array<std::uint64_t, std::numeric_limits<std::size_t>::digits> sums;
            std::fill_n(sums.begin(), limit - maximum + 1, std::uint64_t{});
            for(std::size_t i = 0; i <= maximum; ++i){
                const auto coefficient = static_cast<std::uint64_t>(left[i].val());
                const auto end = std::min(maximum, limit - i);
                for(std::size_t j = maximum - i; j <= end; ++j){
                    sums[i + j - maximum] += coefficient * right[j].val();
                }
            }
            for(std::size_t rank = maximum; rank <= limit; ++rank){
                product[rank - maximum] = Mint::raw(static_cast<int>(sums[rank - maximum] % MOD));
            }
        }else{
            for(std::size_t rank = maximum; rank <= limit; ++rank){
                product[rank - maximum] = modular_rank_product<MOD>(left, right, rank, maximum);
            }
        }
    }
}

template<int MOD>
void rank_products(
    Modint<MOD>* product, const Modint<MOD>* left, const Modint<MOD>* right,
    std::size_t maximum, std::size_t limit
){
    modular_rank_products<MOD>(product, left, right, maximum, limit);
}

template<int MOD>
void rank_products(
    FastModint<MOD>* product, const FastModint<MOD>* left, const FastModint<MOD>* right,
    std::size_t maximum, std::size_t limit
){
    modular_rank_products<MOD>(product, left, right, maximum, limit);
}

template<class Offset, class T>
std::vector<T> convolve_with_offsets(
    const std::vector<T>& left,
    const std::vector<T>& right,
    std::size_t bit_count
){
    const std::size_t subset_count = left.size();
    const std::size_t rank_count = bit_count + 1;
    std::vector<unsigned char> ranks(subset_count);
    std::vector<Offset> offsets(subset_count + 1);
    offsets[1] = 1;
    for(std::size_t subset = 1; subset < subset_count; ++subset){
        ranks[subset] = static_cast<unsigned char>(ranks[subset >> 1] + (subset & 1));
        offsets[subset + 1] = static_cast<Offset>(offsets[subset] + ranks[subset] + 1);
    }
    std::vector<T> transformed_left(offsets.back());
    {
        std::vector<T> transformed_right(offsets.back());
        for(std::size_t subset = 0; subset < subset_count; ++subset){
            const auto index = offsets[subset] + ranks[subset];
            transformed_left[index] = left[subset];
            transformed_right[index] = right[subset];
        }
        for(std::size_t flag = 1; flag < subset_count; flag <<= 1){
            for(std::size_t block = 0; block < subset_count; block += flag << 1){
                for(std::size_t source = block; source < block + flag; ++source){
                    const auto first = offsets[source];
                    const auto second = offsets[source + flag];
                    for(std::size_t rank = 0; rank <= ranks[source]; ++rank){
                        transformed_left[second + rank] += transformed_left[first + rank];
                        transformed_right[second + rank] += transformed_right[first + rank];
                    }
                }
            }
        }

        std::vector<T> product(rank_count);
        for(std::size_t subset = 0; subset < subset_count; ++subset){
            const std::size_t subset_rank = ranks[subset];
            const std::size_t rank_limit = std::min(bit_count, 2 * subset_rank);
            auto* a = transformed_left.data() + offsets[subset];
            const auto* b = transformed_right.data() + offsets[subset];
            rank_products(product.data(), a, b, subset_rank, rank_limit);
            // 積の有効な次数は subset_rank から始まり、同じ行に収まる。
            std::copy_n(product.data(), rank_limit + 1 - subset_rank, a);
        }
    }

    for(std::size_t flag = 1; flag < subset_count; flag <<= 1){
        for(std::size_t block = 0; block < subset_count; block += flag << 1){
            for(std::size_t source = block; source < block + flag; ++source){
                const std::size_t subset_rank = ranks[source];
                const std::size_t last = std::min(bit_count - subset_rank, subset_rank);
                const auto* from = transformed_left.data() + offsets[source];
                auto* to = transformed_left.data() + offsets[source + flag];
                // 上位集合では最小の次数が 1 大きい。
                for(std::size_t index = 1; index <= last; ++index){
                    to[index - 1] -= from[index];
                }
            }
        }
    }

    std::vector<T> result(subset_count);
    for(std::size_t subset = 0; subset < subset_count; ++subset){
        result[subset] = transformed_left[offsets[subset]];
    }
    return result;
}

}  // namespace subset_convolution_detail

template<class T>
std::vector<T> subset_convolution(
    const std::vector<T>& left,
    const std::vector<T>& right
){
    if(left.size() != right.size() || left.empty() ||
       !std::has_single_bit(left.size()))[[unlikely]]{
        throw std::invalid_argument(
            "subset_convolution requires equally sized nonempty power-of-two arrays"
        );
    }
    const std::size_t subset_count = left.size();
    const std::size_t bit_count = std::bit_width(subset_count) - 1;
    if(bit_count + 1 > std::numeric_limits<std::size_t>::max() / subset_count){
        throw std::length_error("subset_convolution input is too large");
    }
    if(bit_count + 1 <= std::numeric_limits<std::uint32_t>::max() / subset_count){
        return subset_convolution_detail::convolve_with_offsets<std::uint32_t>(left, right, bit_count);
    }
    return subset_convolution_detail::convolve_with_offsets<std::size_t>(left, right, bit_count);
}

#endif  // CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_SUBSET_CONVOLUTION_HPP_INCLUDED
