#ifndef CPPLIB_SRC_ALGORITHM_OTHER_SEQUENCE_INVERSION_COUNT_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_SEQUENCE_INVERSION_COUNT_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <numeric>
#include <type_traits>
#include <vector>

namespace inversion_count_detail{

inline std::uint64_t pairs(std::uint64_t length){
    if(length < 2) return 0;
    return (length & 1U) ? length * ((length - 1) / 2) : (length / 2) * (length - 1);
}

template<class Element, class Compare>
std::uint64_t merge_count(
    std::vector<Element>& order, std::vector<Element>& buffer, Compare& less
){
    const std::size_t n = order.size();
    std::uint64_t result = 0;
    for(std::size_t width = 1; width < n; width *= 2){
        if(width >= n - width){
            // The last merge only needs the inversion count.
            std::size_t left = 0, right = width;
            while(left < width && right < n){
                if(less(order[right], order[left])){
                    result += width - left;
                    ++right;
                }else{
                    ++left;
                }
            }
            break;
        }

        for(std::size_t left = 0; left < n;){
            const std::size_t middle = left + std::min(width, n - left);
            const std::size_t right = middle + std::min(width, n - middle);
            if(middle == right || !less(order[middle], order[middle - 1])){
                std::copy(order.begin() + left, order.begin() + right, buffer.begin() + left);
                left = right;
                continue;
            }
            std::size_t first = left, second = middle, destination = left;
            while(first < middle && second < right){
                if(less(order[second], order[first])){
                    buffer[destination++] = order[second++];
                    result += static_cast<std::uint64_t>(middle - first);
                }else{
                    buffer[destination++] = order[first++];
                }
            }
            std::copy(order.begin() + first, order.begin() + middle, buffer.begin() + destination);
            destination += middle - first;
            std::copy(order.begin() + second, order.begin() + right, buffer.begin() + destination);
            left = right;
        }
        order.swap(buffer);
    }
    return result;
}

} // namespace inversion_count_detail

template<class T, class Compare = std::less<T>>
std::uint64_t inversion_count(
    const std::vector<T>& values,
    Compare compare = Compare{}
){
    const std::size_t n = values.size();
    if(n < 2) return 0;
    if constexpr(std::is_arithmetic_v<T> && !std::is_same_v<T, bool> && sizeof(T) <= sizeof(std::size_t)){
        const auto less = [&](const T& left, const T& right){ return compare(left, right); };
        if(std::is_sorted(values.begin(), values.end(), less)) return 0;

        std::uint64_t equal_pairs = 0;
        std::size_t run_begin = 0, i = 1;
        for(; i < n; ++i){
            if(less(values[i - 1], values[i])) break;
            if(less(values[i], values[i - 1])){
                equal_pairs += inversion_count_detail::pairs(i - run_begin);
                run_begin = i;
            }
        }
        if(i == n){
            equal_pairs += inversion_count_detail::pairs(n - run_begin);
            return inversion_count_detail::pairs(n) - equal_pairs;
        }

        std::vector<T> order = values, buffer(n);
        return inversion_count_detail::merge_count(order, buffer, less);
    }else{
        std::vector<std::size_t> order(n), buffer(n);
        std::iota(order.begin(), order.end(), std::size_t{0});
        const auto less = [&](std::size_t left, std::size_t right){
            return compare(values[left], values[right]);
        };
        return inversion_count_detail::merge_count(order, buffer, less);
    }
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_SEQUENCE_INVERSION_COUNT_HPP_INCLUDED
