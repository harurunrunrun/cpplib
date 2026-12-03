#ifndef CPPLIB_SRC_ALGORITHM_FFT_TRANSFORM_MULTIVARIATE_CONVOLUTION_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_FFT_TRANSFORM_MULTIVARIATE_CONVOLUTION_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <vector>
#include "montgomery_ntt.hpp"
#include "../../math/number_theory/prime/prime_factorization.hpp"

namespace multivariate_convolution_internal{
inline std::size_t shape_size(const std::vector<int>& shape){
    std::size_t result=1;
    for(int size:shape){
        if(size<2 || result>std::numeric_limits<std::size_t>::max()/size)
            throw std::invalid_argument("multivariate convolution: invalid shape");
        result*=size;
    }
    return result;
}
inline std::uint32_t power(std::uint32_t a,std::uint64_t e,std::uint32_t p){
    std::uint64_t result=1;
    for(;e;e>>=1,a=std::uint64_t(a)*a%p)if(e&1)result=result*a%p;
    return static_cast<std::uint32_t>(result);
}

template<class Transform>
void transform_lines(std::vector<std::uint32_t>& data, std::size_t stride,
    std::size_t length, Transform transform
){
    if(stride == 1){
        for(std::size_t i = 0; i < data.size(); i += length){
            transform(std::span<std::uint32_t>(data.data() + i, length));
        }
        return;
    }
    std::vector<std::uint32_t> scratch(length);
    for(std::size_t block = 0; block < data.size(); block += stride * length){
        for(std::size_t offset = 0; offset < stride; ++offset){
            auto* line = data.data() + block + offset;
            for(std::size_t i = 0; i < length; ++i) scratch[i] = line[stride * i];
            transform(std::span<std::uint32_t>(scratch));
            for(std::size_t i = 0; i < length; ++i) line[stride * i] = scratch[i];
        }
    }
}

inline void axis_radix_two(std::vector<std::uint32_t>& data, std::size_t stride,
    int length, std::uint32_t modulus, std::uint32_t root, std::uint32_t scale
){
    std::vector<int> reversed(length);
    for(int i = 1; i < length; ++i) reversed[i] = (reversed[i / 2] >> 1) + (i & 1) * (length / 2);
    std::vector<std::uint32_t> weights(length);
    for(int half = 1; half < length; half *= 2){
        const auto step = power(root, length / (2 * half), modulus);
        weights[half] = 1;
        for(int j = 1; j < half; ++j) weights[half + j] = std::uint64_t(weights[half + j - 1]) * step % modulus;
    }
    transform_lines(data, stride, length, [&](std::span<std::uint32_t> line){
        for(int i = 1; i < length; ++i){
            if(i < reversed[i]) std::swap(line[i], line[reversed[i]]);
        }
        for(int half = 1; half < length; half *= 2){
            for(int i = 0; i < length; i += 2 * half){
                const auto butterfly = [&](int first, int second, std::uint32_t right){
                    const auto left = line[first], sum = left + right;
                    line[first] = sum >= modulus ? sum - modulus : sum;
                    line[second] = left >= right ? left - right : left + modulus - right;
                };
                butterfly(i, i + half, line[i + half]);
                for(int j = 1; j < half; ++j){
                    butterfly(i + j, i + j + half,
                        std::uint64_t(line[i + j + half]) * weights[half + j] % modulus);
                }
            }
        }
        if(scale != 1){
            for(auto& coefficient: line) coefficient = std::uint64_t(coefficient) * scale % modulus;
        }
    });
}

inline void axis_direct(std::vector<std::uint32_t>& data, std::size_t stride,
    int length, std::uint32_t modulus, std::uint32_t root, std::uint32_t scale
){
    std::vector<std::uint32_t> weights(std::size_t(length) * length), output(length);
    std::uint64_t row_root = 1;
    for(int i = 0; i < length; ++i){
        std::uint64_t value = 1;
        for(int j = 0; j < length; ++j){
            weights[std::size_t(i) * length + j] = value;
            value = value * row_root % modulus;
        }
        row_root = row_root * root % modulus;
    }
    const std::uint64_t maximum = modulus - 1;
    const auto limit = (std::numeric_limits<std::uint64_t>::max() - maximum) / (maximum * maximum);
    const int batch = static_cast<int>(std::min<std::uint64_t>(length, limit));
    transform_lines(data, stride, length, [&](std::span<std::uint32_t> line){
        for(int i = 0; i < length; ++i){
            const auto* row = weights.data() + std::size_t(i) * length;
            std::uint64_t sum = 0;
            for(int j = 0; j < length;){
                const int end = j + std::min(batch, length - j);
                for(; j < end; ++j) sum += std::uint64_t(line[j]) * row[j];
                sum %= modulus;
            }
            output[i] = scale == 1 ? sum : sum * scale % modulus;
        }
        std::copy(output.begin(), output.end(), line.begin());
    });
}

template<int MOD>
class ChirpConvolution{
    using Ring = montgomery_ntt_internal::Residue<MOD>;
    std::vector<Ring> kernel, work;

public:
    ChirpConvolution(const std::vector<std::uint32_t>& chirp, std::size_t transform_size):
        kernel(transform_size), work(transform_size){
        for(std::size_t i = 0; i < chirp.size(); ++i) kernel[i] = Ring(chirp[i]);
        montgomery_ntt_internal::transform<MOD>(kernel);
    }

    void multiply(const std::vector<std::uint32_t>& input, std::vector<std::uint32_t>& output){
        for(std::size_t i = 0; i < input.size(); ++i) work[i] = Ring(input[i]);
        std::fill(work.begin() + input.size(), work.end(), Ring{});
        montgomery_ntt_internal::transform<MOD>(work);
        for(std::size_t i = 0; i < work.size(); ++i) work[i] *= kernel[i];
        montgomery_ntt_internal::transform<MOD>(work, true);
        // 折り返しは input.size()-1 未満に限られるので、中央部分は正確に残る。
        const auto start = input.size() - 1;
        for(std::size_t i = 0; i < output.size(); ++i) output[i] = work[start + i].value();
    }
};

inline void axis_bluestein(std::vector<std::uint32_t>& data, std::size_t stride,
    int length, std::uint32_t modulus, std::uint32_t root, std::uint32_t scale
){
    std::vector<std::uint32_t> chirp(2 * std::size_t(length) - 1), inverse_chirp(length);
    const auto fill_chirp = [&](std::vector<std::uint32_t>& output, std::uint32_t multiplier){
        std::uint64_t value = 1, step = 1;
        for(auto& coefficient: output){
            coefficient = value;
            value = value * step % modulus;
            step = step * multiplier % modulus;
        }
    };
    fill_chirp(chirp, root);
    fill_chirp(inverse_chirp, power(root, modulus - 2, modulus));
    const auto transform_size = std::bit_ceil(chirp.size());
    std::vector<std::uint32_t> input(length), output(length);
    const auto apply = [&](auto multiply){
        transform_lines(data, stride, length, [&](std::span<std::uint32_t> line){
            for(int j = 0; j < length; ++j){
                input[length - 1 - j] = std::uint64_t(line[j]) * inverse_chirp[j] % modulus;
            }
            multiply();
            for(int j = 0; j < length; ++j){
                line[j] = std::uint64_t(output[j]) * inverse_chirp[j] % modulus * scale % modulus;
            }
        });
    };

    const auto native = [&]<int MOD>(){
        ChirpConvolution<MOD> plan(chirp, transform_size);
        apply([&]{ plan.multiply(input, output); });
    };
    if(modulus == 998244353 && (modulus - 1) % transform_size == 0) return native.template operator()<998244353>();
    if(modulus == 754974721 && (modulus - 1) % transform_size == 0) return native.template operator()<754974721>();
    if(modulus == 167772161 && (modulus - 1) % transform_size == 0) return native.template operator()<167772161>();
    if(modulus == 469762049 && (modulus - 1) % transform_size == 0) return native.template operator()<469762049>();

    constexpr long long p1 = 754974721, p2 = 167772161, p3 = 469762049;
    ChirpConvolution<p1> first(chirp, transform_size);
    ChirpConvolution<p2> second(chirp, transform_size);
    ChirpConvolution<p3> third(chirp, transform_size);
    std::vector<std::uint32_t> residue2(length), residue3(length);
    static const long long inv1 = Modint<p2>(p1).inv().val();
    static const long long inv12 = (Modint<p3>(p1) * Modint<p3>(p2)).inv().val();
    const std::uint64_t p12 = std::uint64_t(p1) * p2 % modulus;
    apply([&]{
        first.multiply(input, output);
        second.multiply(input, residue2);
        third.multiply(input, residue3);
        for(int i = 0; i < length; ++i){
            const long long x = output[i];
            const long long y = ((residue2[i] - x) % p2 + p2) * inv1 % p2;
            const long long xy = (x + (p1 % p3) * y) % p3;
            const long long z = ((residue3[i] - xy) % p3 + p3) * inv12 % p3;
            output[i] = (x + std::uint64_t(p1 % modulus) * y + p12 * z) % modulus;
        }
    });
}

inline void axis_dft(std::vector<std::uint32_t>& data, std::size_t stride,
    int length, std::uint32_t modulus, std::uint32_t root, bool inverse
){
    if(inverse) root = power(root, modulus - 2, modulus);
    const auto scale = inverse ? power(length, modulus - 2, modulus) : 1U;
    if(std::has_single_bit(static_cast<unsigned>(length))){
        axis_radix_two(data, stride, length, modulus, root, scale);
    }else if(length <= 128){
        axis_direct(data, stride, length, modulus, root, scale);
    }else axis_bluestein(data, stride, length, modulus, root, scale);
}
}  // namespace multivariate_convolution_internal

template<int MOD = 998244353>
std::vector<Modint<MOD>> multivariate_truncated_convolution(
    const std::vector<int>& shape,
    const std::vector<Modint<MOD>>& a,
    const std::vector<Modint<MOD>>& b
){
    static_assert(MOD >= 2);
    using Mint = Modint<MOD>;
    constexpr bool montgomery = convolution_internal::native_ntt_modulus<MOD>;
    using Ring = std::conditional_t<montgomery, montgomery_ntt_internal::Residue<MOD>, Mint>;

    const auto size = multivariate_convolution_internal::shape_size(shape);
    const auto dimensions = shape.size();
    if(a.size() != size || b.size() != size){
        throw std::invalid_argument("multivariate_truncated_convolution: shape mismatch");
    }
    if(dimensions == 0) return {a[0] * b[0]};
    const auto length = std::bit_ceil(size + (size - 1));
    if((MOD - 1) % length != 0){
        throw std::runtime_error("library assertion fault: transform size is too large (number_theoretic_transform).");
    }
    if(dimensions == 1){
        auto result = [&]{
            if constexpr(montgomery) return fast_convolution_ntt<MOD>(a, b);
            else return convolution_ntt<MOD>(a, b);
        }();
        result.resize(size);
        return result;
    }
    const auto value = [](const Ring& coefficient){
        if constexpr(montgomery) return coefficient.value();
        else return static_cast<std::uint32_t>(coefficient.val());
    };
    const bool square = &a == &b;
    std::vector<std::vector<Ring>> left(dimensions, std::vector<Ring>(length)), right;
    if(!square) right = left;
    std::vector<unsigned char> color(size);
    std::vector<int> digit(dimensions);
    std::size_t current_color = 0;
    for(std::size_t i = 0; i < size; ++i){
        color[i] = static_cast<unsigned char>(current_color);
        left[current_color][i] = Ring(a[i].val());
        if(!square) right[current_color][i] = Ring(b[i].val());
        // 色の変化は、混合基数で添字を増やしたときの桁上がりの数。
        for(std::size_t axis = 0; axis < dimensions; ++axis){
            if(++digit[axis] < shape[axis]) break;
            digit[axis] = 0;
            if(++current_color == dimensions) current_color = 0;
        }
    }
    for(std::size_t row = 0; row < dimensions; ++row){
        convolution_internal::radix_four_transform<MOD>(left[row], false);
        if(!square) convolution_internal::radix_four_transform<MOD>(right[row], false);
    }

    constexpr std::uint64_t maximum = MOD - 1;
    constexpr auto block = (std::numeric_limits<std::uint64_t>::max() - maximum) / (maximum * maximum);
    constexpr std::size_t tile = 32;
    std::vector<std::array<std::uint32_t, tile>> left_values(dimensions), right_values(dimensions);
    std::vector<std::array<std::uint64_t, tile>> temporary(dimensions);
    for(std::size_t start = 0; start < length; start += tile){
        const std::size_t count = std::min(tile, length - start);
        for(std::size_t row = 0; row < dimensions; ++row){
            const auto& other = square ? left[row] : right[row];
            for(std::size_t i = 0; i < count; ++i){
                left_values[row][i] = value(left[row][start + i]);
                right_values[row][i] = value(other[start + i]);
                temporary[row][i] = 0;
            }
        }
        std::uint64_t pending = 0;
        for(std::size_t x = 0; x < dimensions; ++x){
            const auto& scale = left_values[x];
            std::size_t destination = x;
            for(std::size_t y = 0; y < dimensions; ++y){
                auto& sums = temporary[destination];
                const auto& coefficients = right_values[y];
                for(std::size_t i = 0; i < count; ++i){
                    sums[i] += std::uint64_t(scale[i]) * coefficients[i];
                }
                if(++destination == dimensions) destination = 0;
            }
            if(++pending == block){
                for(auto& sums: temporary){
                    for(std::size_t i = 0; i < count; ++i) sums[i] %= MOD;
                }
                pending = 0;
            }
        }
        for(std::size_t row = 0; row < dimensions; ++row){
            for(std::size_t i = 0; i < count; ++i){
                left[row][start + i] = Ring(temporary[row][i] % MOD);
            }
        }
    }
    for(auto& row: left) convolution_internal::radix_four_transform<MOD>(row, true);
    std::vector<Mint> result(size);
    for(std::size_t i = 0; i < size; ++i){
        result[i] = Mint::raw(static_cast<int>(value(left[color[i]][i])));
    }
    return result;
}

inline std::vector<std::uint32_t> multivariate_cyclic_convolution(
    const std::vector<int>& shape,const std::vector<std::uint32_t>& a,
    const std::vector<std::uint32_t>& b,std::uint32_t prime
){
    using namespace multivariate_convolution_internal;
    if(prime>1000000000 || !math::is_prime_miller_rabin(prime))
        throw std::invalid_argument("multivariate_cyclic_convolution: invalid prime");
    const std::size_t size=shape_size(shape);
    if(a.size()!=size || b.size()!=size)throw std::invalid_argument("multivariate_cyclic_convolution: shape mismatch");
    for(int n:shape)if((prime-1)%n)throw std::invalid_argument("multivariate_cyclic_convolution: dimension must divide prime minus one");
    auto left=a,right=b;for(auto& v:left)v%=prime;for(auto& v:right)v%=prime;
    const auto primitive=convolution_internal::primitive_root(prime);
    std::size_t stride=1;
    for(int n:shape){
        const auto root=power(primitive,(prime-1)/n,prime);
        axis_dft(left,stride,n,prime,root,false);axis_dft(right,stride,n,prime,root,false);stride*=n;
    }
    for(std::size_t i=0;i<size;++i)left[i]=std::uint64_t(left[i])*right[i]%prime;
    stride=1;
    for(int n:shape){axis_dft(left,stride,n,prime,power(primitive,(prime-1)/n,prime),true);stride*=n;}
    return left;
}

inline std::vector<std::uint32_t> multivariate_twisted_cyclic_convolution(
    const std::vector<int>& shape,const std::vector<std::uint32_t>& a,
    const std::vector<std::uint32_t>& b,std::uint32_t prime,
    const std::vector<std::uint32_t>& twists
){
    using namespace multivariate_convolution_internal;
    if(twists.size()!=shape.size() || a.size()!=shape_size(shape) || b.size()!=a.size())
        throw std::invalid_argument("multivariate_twisted_cyclic_convolution: shape mismatch");
    if(prime>1000000000 || !math::is_prime_miller_rabin(prime))
        throw std::invalid_argument("multivariate_twisted_cyclic_convolution: invalid prime");
    std::vector<std::uint32_t> multiplier(a.size(),1),inverse(a.size(),1);
    std::size_t stride=1;
    for(std::size_t axis=0;axis<shape.size();++axis){
        const auto twist=twists[axis]%prime;
        if(!twist)throw std::invalid_argument("multivariate_twisted_cyclic_convolution: zero twist");
        const auto inverse_twist=power(twist,prime-2,prime);
        std::vector<std::uint32_t> powers(shape[axis],1),inverse_powers(shape[axis],1);
        for(int i=1;i<shape[axis];++i){powers[i]=std::uint64_t(powers[i-1])*twist%prime;inverse_powers[i]=std::uint64_t(inverse_powers[i-1])*inverse_twist%prime;}
        for(std::size_t i=0;i<a.size();++i){
            const std::size_t digit=i/stride%shape[axis];
            multiplier[i]=std::uint64_t(multiplier[i])*powers[digit]%prime;
            inverse[i]=std::uint64_t(inverse[i])*inverse_powers[digit]%prime;
        }
        stride*=shape[axis];
    }
    auto left=a,right=b;
    for(std::size_t i=0;i<a.size();++i){left[i]=std::uint64_t(a[i]%prime)*multiplier[i]%prime;right[i]=std::uint64_t(b[i]%prime)*multiplier[i]%prime;}
    auto result=multivariate_cyclic_convolution(shape,left,right,prime);
    for(std::size_t i=0;i<result.size();++i)result[i]=std::uint64_t(result[i])*inverse[i]%prime;
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_FFT_TRANSFORM_MULTIVARIATE_CONVOLUTION_HPP_INCLUDED
