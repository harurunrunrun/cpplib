#ifndef CPPLIB_SRC_ALGORITHM_MATH_COMBINATORICS_NUMBER_OF_SUBSEQUENCES_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_COMBINATORICS_NUMBER_OF_SUBSEQUENCES_HPP_INCLUDED

#include <cstdint>
#include <functional>
#include <stdexcept>
#include <unordered_map>
#include <vector>

template<class T, class Hash = std::hash<T>, class Equal = std::equal_to<T>>
std::uint32_t number_of_distinct_subsequences(
    const std::vector<T>& values, std::uint32_t modulus,
    const Hash& hash = Hash(), const Equal& equal = Equal()
){
    if(modulus == 0){
        throw std::invalid_argument(
            "number_of_distinct_subsequences requires modulus > 0"
        );
    }
    if(modulus == 1) return 0;
    std::unordered_map<T, std::uint32_t, Hash, Equal> previous(
        0, hash, equal
    );
    previous.reserve(values.size());
    std::uint32_t including_empty = 1;
    for(const T& value: values){
        const auto iterator = previous.find(value);
        std::uint32_t duplicated = 0;
        if(iterator == previous.end()){
            previous.emplace(value, including_empty);
        }else{
            duplicated = iterator->second;
            iterator->second = including_empty;
        }
        const std::uint64_t doubled =
            static_cast<std::uint64_t>(including_empty) * 2;
        const std::uint64_t reduced = doubled >= modulus ? doubled - modulus : doubled;
        const std::uint64_t adjusted = reduced < duplicated ? reduced + modulus : reduced;
        including_empty = static_cast<std::uint32_t>(adjusted - duplicated);
    }
    return including_empty == 0 ? modulus - 1 : including_empty - 1;
}

#endif  // CPPLIB_SRC_ALGORITHM_MATH_COMBINATORICS_NUMBER_OF_SUBSEQUENCES_HPP_INCLUDED
