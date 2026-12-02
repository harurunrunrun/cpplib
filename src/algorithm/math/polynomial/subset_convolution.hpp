#ifndef CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_SUBSET_CONVOLUTION_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_SUBSET_CONVOLUTION_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

template<int MOD>
struct Modint;

namespace subset_convolution_detail{

template<class T>
T rank_product(const T* left, const T* right, std::size_t rank, std::size_t maximum){
    T result{};
    for(std::size_t i = rank - maximum; i <= maximum; ++i){
        result += left[i] * right[rank - i];
    }
    return result;
}

template<int MOD>
Modint<MOD> rank_product(
    const Modint<MOD>* left,
    const Modint<MOD>* right,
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
        return Modint<MOD>::raw(static_cast<int>(accumulator));
    }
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
    const std::size_t rank_count = bit_count + 1;
    if(rank_count > std::numeric_limits<std::size_t>::max() / subset_count){
        throw std::length_error("subset_convolution input is too large");
    }

    std::vector<T> transformed_left(subset_count * rank_count);
    std::vector<T> transformed_right(subset_count * rank_count);
    std::vector<unsigned char> ranks;
    ranks.reserve(subset_count);
    ranks.push_back(0);
    transformed_left[0] = left[0];
    transformed_right[0] = right[0];
    for(std::size_t subset = 1; subset < subset_count; ++subset){
        const std::size_t rank = ranks[subset >> 1] + (subset & 1);
        ranks.push_back(static_cast<unsigned char>(rank));
        transformed_left[subset * rank_count + rank] = left[subset];
        transformed_right[subset * rank_count + rank] = right[subset];
    }

    for(std::size_t flag = 1; flag < subset_count; flag <<= 1){
        for(std::size_t block = 0; block < subset_count; block += flag << 1){
            for(std::size_t source = block; source < block + flag; ++source){
                const auto first = source * rank_count;
                const auto second = (source + flag) * rank_count;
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
        auto* a = transformed_left.data() + subset * rank_count;
        const auto* b = transformed_right.data() + subset * rank_count;
        for(std::size_t rank = subset_rank; rank <= rank_limit; ++rank){
            product[rank] = subset_convolution_detail::rank_product(a, b, rank, subset_rank);
        }
        std::copy_n(product.data() + subset_rank, rank_limit + 1 - subset_rank, a + subset_rank);
    }

    for(std::size_t flag = 1; flag < subset_count; flag <<= 1){
        for(std::size_t block = 0; block < subset_count; block += flag << 1){
            for(std::size_t source = block; source < block + flag; ++source){
                const std::size_t subset_rank = ranks[source];
                const std::size_t last = std::min(bit_count, 2 * subset_rank);
                auto* from = transformed_left.data() + source * rank_count;
                auto* to = from + flag * rank_count;
                // 上位集合で使う次数に限って逆変換する。
                for(std::size_t rank = subset_rank + 1; rank <= last; ++rank){
                    to[rank] -= from[rank];
                }
            }
        }
    }

    std::vector<T> result(subset_count);
    for(std::size_t subset = 0; subset < subset_count; ++subset){
        result[subset] = transformed_left[subset * rank_count + ranks[subset]];
    }
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_MATH_POLYNOMIAL_SUBSET_CONVOLUTION_HPP_INCLUDED
