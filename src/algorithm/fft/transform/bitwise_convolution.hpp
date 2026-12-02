#ifndef CPPLIB_SRC_ALGORITHM_FFT_TRANSFORM_BITWISE_CONVOLUTION_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_FFT_TRANSFORM_BITWISE_CONVOLUTION_HPP_INCLUDED

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <vector>

namespace bitwise_convolution_internal{

inline bool is_power_of_two(std::size_t n){
    return n > 0 && (n & (n - 1)) == 0;
}

inline void assert_same_power_of_two(std::size_t n, std::size_t m, const char* name){
    if(n != m || !is_power_of_two(n))[[unlikely]]{
        throw std::runtime_error(name);
    }
}

template<class T, class Butterfly>
void transform_power_of_two(std::vector<T>& a, Butterfly butterfly){
    const std::size_t n = a.size();
    std::size_t bit = 1;
    if constexpr(!std::is_arithmetic_v<T>){
        for(; bit < n / 2; bit <<= 2){
            for(std::size_t block = 0; block < n; block += bit << 2){
                T* first = a.data() + block;
                T* second = first + bit;
                T* third = second + bit;
                T* fourth = third + bit;
                for(std::size_t i = 0; i < bit; ++i){
                    butterfly(first[i], second[i]);
                    butterfly(third[i], fourth[i]);
                    butterfly(first[i], third[i]);
                    butterfly(second[i], fourth[i]);
                }
            }
        }
    }
    for(; bit < n; bit <<= 1){
        for(std::size_t block = 0; block < n; block += bit << 1){
            for(std::size_t i = 0; i < bit; ++i){
                butterfly(a[block + i], a[block + bit + i]);
            }
        }
    }
}

template<bool ToSupersets, bool Inverse, class T>
void subset_transform(std::vector<T>& a, const char* invalid_size){
    if(!is_power_of_two(a.size()))[[unlikely]]{
        throw std::runtime_error(invalid_size);
    }
    transform_power_of_two(a, [](T& low, T& high){
        T& destination = ToSupersets ? high : low;
        T& source = ToSupersets ? low : high;
        if constexpr(Inverse) destination -= source;
        else destination += source;
    });
}

} // namespace bitwise_convolution_internal

template<class T>
void or_zeta_transform(std::vector<T>& a){
    bitwise_convolution_internal::subset_transform<true, false>(
        a, "library assertion fault: invalid size (or_zeta_transform).");
}

template<class T>
void or_mobius_transform(std::vector<T>& a){
    bitwise_convolution_internal::subset_transform<true, true>(
        a, "library assertion fault: invalid size (or_mobius_transform).");
}

template<class T>
void and_zeta_transform(std::vector<T>& a){
    bitwise_convolution_internal::subset_transform<false, false>(
        a, "library assertion fault: invalid size (and_zeta_transform).");
}

template<class T>
void and_mobius_transform(std::vector<T>& a){
    bitwise_convolution_internal::subset_transform<false, true>(
        a, "library assertion fault: invalid size (and_mobius_transform).");
}

template<class T>
void walsh_hadamard_transform(std::vector<T>& a, bool inverse = false){
    const std::size_t n = a.size();
    if(!bitwise_convolution_internal::is_power_of_two(n))[[unlikely]]{
        throw std::runtime_error("library assertion fault: invalid size (walsh_hadamard_transform).");
    }
    bitwise_convolution_internal::transform_power_of_two(a, [](T& low, T& high){
        const T x = low;
        const T y = high;
        low = x + y;
        high = x - y;
    });
    if(inverse){
        if constexpr(requires(const T& divisor, T& x){
            { divisor.inv() } -> std::same_as<T>;
            x *= divisor;
        }){
            const T scale = T(n).inv();
            for(T& x: a) x *= scale;
        }else{
            for(T& x: a) x /= T(n);
        }
    }
}

template<class T>
std::vector<T> or_convolution(std::vector<T> a, std::vector<T> b){
    bitwise_convolution_internal::assert_same_power_of_two(
        a.size(), b.size(), "library assertion fault: invalid size (or_convolution).");
    or_zeta_transform(a);
    or_zeta_transform(b);
    for(std::size_t i = 0; i < a.size(); i++){
        a[i] *= b[i];
    }
    or_mobius_transform(a);
    return a;
}

template<class T>
std::vector<T> and_convolution(std::vector<T> a, std::vector<T> b){
    bitwise_convolution_internal::assert_same_power_of_two(
        a.size(), b.size(), "library assertion fault: invalid size (and_convolution).");
    and_zeta_transform(a);
    and_zeta_transform(b);
    for(std::size_t i = 0; i < a.size(); i++){
        a[i] *= b[i];
    }
    and_mobius_transform(a);
    return a;
}

template<class T>
std::vector<T> xor_convolution(std::vector<T> a, std::vector<T> b){
    bitwise_convolution_internal::assert_same_power_of_two(
        a.size(), b.size(), "library assertion fault: invalid size (xor_convolution).");
    walsh_hadamard_transform(a);
    walsh_hadamard_transform(b);
    for(std::size_t i = 0; i < a.size(); i++){
        a[i] *= b[i];
    }
    walsh_hadamard_transform(a, true);
    return a;
}

template<class T>
std::vector<T> xnor_convolution(const std::vector<T>& a, const std::vector<T>& b){
    std::vector<T> x = xor_convolution(a, b);
    if constexpr(std::is_swappable_v<T>){
        std::reverse(x.begin(), x.end());
        return x;
    }else{
        std::vector<T> res(x.size());
        for(std::size_t i = 0; i < x.size(); ++i) res[i] = x[x.size() - 1 - i];
        return res;
    }
}

#endif  // CPPLIB_SRC_ALGORITHM_FFT_TRANSFORM_BITWISE_CONVOLUTION_HPP_INCLUDED
