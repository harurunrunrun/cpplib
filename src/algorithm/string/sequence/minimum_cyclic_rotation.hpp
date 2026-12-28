#ifndef CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_MINIMUM_CYCLIC_ROTATION_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_MINIMUM_CYCLIC_ROTATION_HPP_INCLUDED

#include <concepts>
#include <cstddef>
#include <functional>
#include <iterator>
#include <stdexcept>
#include <string_view>

template<std::random_access_iterator Iterator, class Compare = std::less<>>
std::size_t minimum_cyclic_rotation_index(
    Iterator first,
    Iterator last,
    Compare compare = Compare{}
){
    const auto difference = last - first;
    if(difference < 0)[[unlikely]]{
        throw std::invalid_argument(
            "library assertion fault: invalid range "
            "(minimum_cyclic_rotation_index)."
        );
    }

    const std::size_t size = static_cast<std::size_t>(difference);
    if(size == 0) return 0;

    // Both offsets are below size, so a comparison wraps at most once.
    const auto wrapped = [size](std::size_t start, std::size_t offset){
        const std::size_t remaining = size - start;
        return offset < remaining ? start + offset : offset - remaining;
    };
    std::size_t left = 0;
    std::size_t right = 1;
    std::size_t matched = 0;
    while(left < size && right < size && matched < size){
        const auto& left_value = first[static_cast<decltype(difference)>(
            wrapped(left, matched)
        )];
        const auto& right_value = first[static_cast<decltype(difference)>(
            wrapped(right, matched)
        )];

        if(compare(left_value, right_value)){
            right += matched + 1;
            if(right == left) ++right;
            matched = 0;
        }else if(compare(right_value, left_value)){
            left += matched + 1;
            if(left == right) ++left;
            matched = 0;
        }else{
            ++matched;
        }
    }
    return left < right ? left : right;
}

inline std::size_t minimum_cyclic_rotation_index(std::string_view text){
    return minimum_cyclic_rotation_index(text.begin(), text.end());
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_MINIMUM_CYCLIC_ROTATION_HPP_INCLUDED
