#ifndef CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_WHOLE_STRING_REPETITION_COUNT_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_WHOLE_STRING_REPETITION_COUNT_HPP_INCLUDED

#include <cstddef>
#include <string>
#include <string_view>
#include <type_traits>

#include "../automata/prefix_function.hpp"

template<class Sequence>
int whole_string_repetition_count(const Sequence& sequence){
    const int size = static_cast<int>(sequence.size());
    if(size <= 1) return size;
    // The shortest repeating block divides every other repeating block.
    // Reduce the current length by each prime factor as often as possible.
    int length = size;
    const auto repeats = [&](int step){
        const auto shift = static_cast<std::size_t>(step);
        const auto count = static_cast<std::size_t>(length - step);
        if constexpr(std::is_same_v<Sequence, std::string> ||
                     std::is_same_v<Sequence, std::string_view>){
            return std::char_traits<char>::compare(
                sequence.data() + shift, sequence.data(), count
            ) == 0;
        }else{
            for(std::size_t i = 0; i < count; ++i){
                if(!(sequence[i + shift] == sequence[i])) return false;
            }
            return true;
        }
    };

    // remaining tracks untested factors, even when length cannot shrink.
    // Successful reductions compare length - step elements, telescoping to < size.
    int remaining = size;
    int failures = 0;
    const auto reduce = [&](int p){
        while(remaining % p == 0){
            remaining /= p;
            const int step = length / p;
            if(!repeats(step)){
                // If p cannot be removed now, removing other factors cannot help.
                while(remaining % p == 0) remaining /= p;
                ++failures;
                break;
            }
            length = step;
        }
    };
    reduce(2);
    // A positive 32-bit int has at most nine distinct prime factors.
    // Bound failed scans on platforms with wider ints as well.
    for(int p = 3; remaining > 1 && failures < 9; p += 2){
        // Once p exceeds sqrt(remaining), the remaining factor is prime.
        reduce(p > remaining / p ? remaining : p);
    }
    if(remaining == 1) return size / length;

    const std::vector<int> failure = prefix_function(sequence);
    const int period = size - failure.back();
    return size % period == 0 ? size / period : 1;
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_WHOLE_STRING_REPETITION_COUNT_HPP_INCLUDED
