#ifndef CPPLIB_SRC_ALGORITHM_FFT_TRANSFORM_LARGE_CONVOLUTION_NTT_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_FFT_TRANSFORM_LARGE_CONVOLUTION_NTT_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

#include "montgomery_ntt.hpp"

namespace large_convolution_ntt_internal{

template<class Residue>
std::array<Residue, 3> square_linear(const Residue& a, const Residue& b){
    const Residue cross = a * b;
    return {a * a, cross + cross, b * b};
}

template<int MOD>
std::vector<Modint<MOD>> overlap_add(
    const std::vector<Modint<MOD>>& longer,
    const std::vector<Modint<MOD>>& shorter,
    std::size_t transform_size
){
    using Residue = montgomery_ntt_internal::Residue<MOD>;
    const std::size_t block_size = transform_size - shorter.size() + 1;
    std::vector<Residue> kernel(transform_size), block(transform_size);
    const auto scale = montgomery_ntt_internal::inverse_transform_scale<MOD>(transform_size);
    for(std::size_t i = 0; i < shorter.size(); ++i) kernel[i] = Residue(shorter[i].val());
    montgomery_ntt_internal::forward_bit_reversed<MOD>(kernel);
    std::vector<Modint<MOD>> result(longer.size() + shorter.size() - 1);
    for(std::size_t offset = 0; offset < longer.size(); offset += block_size){
        const std::size_t length = std::min(block_size, longer.size() - offset);
        const std::size_t product_size = length + shorter.size() - 1;
        if(product_size <= transform_size / 2){
            const std::vector<Modint<MOD>> tail(longer.begin() + offset, longer.end());
            const auto product = fast_convolution_ntt<MOD>(shorter, tail);
            for(std::size_t i = 0; i < product.size(); ++i) result[offset + i] += product[i];
            break;
        }
        for(std::size_t i = 0; i < length; ++i) block[i] = Residue(longer[offset + i].val());
        std::fill(block.begin() + length, block.end(), Residue{});
        montgomery_ntt_internal::forward_bit_reversed<MOD>(block);
        for(std::size_t i = 0; i < transform_size; ++i) block[i] *= kernel[i];
        montgomery_ntt_internal::inverse_bit_reversed<MOD, false>(block);
        for(std::size_t i = 0; i < product_size; ++i){
            result[offset + i] += Modint<MOD>::raw(block[i].scaled_value(scale));
        }
    }
    return result;
}

template<int MOD, std::size_t Stride>
std::vector<Modint<MOD>> strided_convolution(
    const std::vector<Modint<MOD>>& a,
    const std::vector<Modint<MOD>>& b,
    std::size_t transform_size
){
    using Residue = montgomery_ntt_internal::Residue<MOD>;
    using Spectrum = std::array<std::vector<Residue>, Stride>;
    const auto prepare = [transform_size](const std::vector<Modint<MOD>>& input){
        Spectrum spectrum;
        for(auto& group: spectrum) group.resize(transform_size);
        for(std::size_t i = 0; i < input.size(); ++i){
            spectrum[i % Stride][i / Stride] = Residue(input[i].val());
        }
        for(auto& group: spectrum) montgomery_ntt_internal::forward_bit_reversed<MOD>(group);
        return spectrum;
    };

    Spectrum left = prepare(a);
    const auto combine = [&]<bool Square>(const Spectrum& right){
        const auto& roots = convolution_internal::transform_roots<MOD, Residue, false>();
        const unsigned levels = std::countr_zero(transform_size);
        std::array<Residue, std::numeric_limits<std::size_t>::digits> frequency_steps;
        for(unsigned bit = 0; bit < levels; ++bit){
            const Residue root = roots[bit + 1];
            frequency_steps[bit] = root * root * root;
        }
        frequency_steps[levels] = Residue(1);
        Residue power(1);
        for(std::size_t i = 0; i < transform_size; ++i){
            std::array<Residue, Stride> first;
            for(std::size_t j = 0; j < Stride; ++j) first[j] = left[j][i];
            // Terms of degree at least Stride wrap once with a factor of root^i.
            if constexpr(Square && Stride == 4){
                const auto low = square_linear(first[0], first[1]);
                const auto high = square_linear(first[2], first[3]);
                auto middle = square_linear(first[0] + first[2], first[1] + first[3]);
                for(std::size_t j = 0; j < middle.size(); ++j) middle[j] -= low[j] + high[j];
                left[0][i] = low[0] + (middle[2] + high[0]) * power;
                left[1][i] = low[1] + high[1] * power;
                left[2][i] = low[2] + middle[0] + high[2] * power;
                left[3][i] = middle[1];
            }else{
                std::array<Residue, Stride> second;
                for(std::size_t j = 0; j < Stride; ++j) second[j] = right[j][i];
                for(std::size_t j = 0; j < Stride; ++j){
                    Residue same, wrapped;
                    for(std::size_t k = 0; k <= j; ++k) same += first[k] * second[j - k];
                    for(std::size_t k = j + 1; k < Stride; ++k){
                        wrapped += first[k] * second[j + Stride - k];
                    }
                    left[j][i] = j + 1 == Stride ? same : same + wrapped * power;
                }
            }
            // Flipping the low bits of i advances the bit-reversed frequency
            // by three times the weight of the last bit flipped, modulo the length.
            power *= frequency_steps[std::countr_zero(i + 1)];
        }
    };
    if(&a == &b){
        combine.template operator()<true>(left);
    }else{
        combine.template operator()<false>(prepare(b));
    }
    for(auto& group: left) montgomery_ntt_internal::inverse_bit_reversed<MOD, false>(group);
    const auto scale = montgomery_ntt_internal::inverse_transform_scale<MOD>(transform_size);
    std::vector<Modint<MOD>> result(a.size() + b.size() - 1);
    for(std::size_t i = 0; i < result.size(); ++i){
        result[i] = Modint<MOD>::raw(left[i % Stride][i / Stride].scaled_value(scale));
    }
    return result;
}

}  // namespace large_convolution_ntt_internal

// Block convolution exceeding the largest root-of-unity order in the field.
// maximum_transform_size may be reduced to trade transform size against blocks.
template<int MOD>
std::vector<Modint<MOD>> large_convolution_ntt(
    const std::vector<Modint<MOD>>& a,const std::vector<Modint<MOD>>& b,
    std::size_t maximum_transform_size=std::size_t{1}<<std::countr_zero(static_cast<unsigned>(MOD-1))
){
    if(!std::has_single_bit(maximum_transform_size) || (MOD-1)%maximum_transform_size!=0){
        throw std::invalid_argument("invalid large convolution transform limit");
    }
    if(a.empty() || b.empty()) return {};
    const std::size_t result_size = a.size() + b.size() - 1;
    if(result_size <= maximum_transform_size) return fast_convolution_ntt<MOD>(a, b);
    const auto& shorter = a.size() <= b.size() ? a : b;
    const auto& longer = a.size() <= b.size() ? b : a;
    if(shorter.size() <= convolution_internal::direct_convolution_threshold){
        return fast_convolution_ntt<MOD>(shorter, longer);
    }
    if(shorter.size() <= maximum_transform_size / 2){
        return large_convolution_ntt_internal::overlap_add<MOD>(
            longer, shorter, maximum_transform_size
        );
    }
    using residue=montgomery_ntt_internal::Residue<MOD>;
    const std::size_t block_size=std::max<std::size_t>(1,maximum_transform_size/2);
    const std::size_t left_count=(a.size()+block_size-1)/block_size;
    const std::size_t right_count=(b.size()+block_size-1)/block_size;
    if(result_size <= 2 * maximum_transform_size){
        return large_convolution_ntt_internal::strided_convolution<MOD, 2>(
            a, b, maximum_transform_size
        );
    }
    if(result_size <= 4 * maximum_transform_size && left_count + right_count >= 7){
        return large_convolution_ntt_internal::strided_convolution<MOD, 4>(
            a, b, maximum_transform_size
        );
    }
    const bool square = &a == &b;
    std::vector<std::vector<residue>> left(left_count), right(square ? 0 : right_count);
    auto prepare=[&](const auto& source,auto& blocks){
        for(std::size_t block=0;block<blocks.size();++block){
            auto& transformed=blocks[block];transformed.resize(maximum_transform_size);
            const std::size_t offset=block*block_size;
            for(std::size_t i=0;i<std::min(block_size,source.size()-offset);++i)
                transformed[i]=residue(source[offset+i].val());
            montgomery_ntt_internal::forward_bit_reversed<MOD>(transformed);
        }
    };
    prepare(a,left);
    if(!square) prepare(b,right);
    const auto& right_blocks = square ? left : right;
    std::vector<Modint<MOD>> result(result_size);
    std::vector<residue> diagonal(maximum_transform_size);
    const auto scale = montgomery_ntt_internal::inverse_transform_scale<MOD>(maximum_transform_size);
    for(std::size_t sum=0;sum<left_count+right_count-1;++sum){
        const std::size_t first=sum>=right_count?sum-right_count+1:0;
        const std::size_t last = square ? sum / 2 + 1 : std::min(sum+1,left_count);
        const auto& first_left = left[first];
        const auto& first_right = right_blocks[sum - first];
        const bool double_first = square && first != sum - first;
        for(std::size_t j = 0; j < maximum_transform_size; ++j){
            const residue value = first_left[j] * first_right[j];
            diagonal[j] = double_first ? value + value : value;
        }
        for(std::size_t i=first+1;i<last;++i){
            const auto& x = left[i];
            const auto& y = right_blocks[sum-i];
            const bool double_pair = square && i != sum - i;
            for(std::size_t j = 0; j < maximum_transform_size; ++j){
                const residue value = x[j] * y[j];
                diagonal[j] += double_pair ? value + value : value;
            }
        }
        montgomery_ntt_internal::inverse_bit_reversed<MOD, false>(diagonal);
        const std::size_t offset=sum*block_size;
        for(std::size_t j=0;j<std::min(maximum_transform_size,result.size()-offset);++j)
            result[offset+j]+=Modint<MOD>::raw(diagonal[j].scaled_value(scale));
    }
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_FFT_TRANSFORM_LARGE_CONVOLUTION_NTT_HPP_INCLUDED
