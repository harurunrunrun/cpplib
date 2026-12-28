#ifndef CPPLIB_SRC_ALGORITHM_STRING_AUTOMATA_PERIODIC_PREFIXES_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_AUTOMATA_PERIODIC_PREFIXES_HPP_INCLUDED

#include <algorithm>
#include <utility>
#include <vector>

#include "prefix_function.hpp"

template<class Sequence>
std::vector<std::pair<int, int>> periodic_prefixes(const Sequence& sequence){
    const int size = static_cast<int>(sequence.size());
    if(size < 2) return {};
    const std::vector<int> failure = prefix_function(sequence);
    std::vector<std::pair<int, int>> result;
    // Both the initial constant run and the multiples of the full
    // sequence's period give lower bounds on the number of results.
    const int period = size - failure.back();
    int run = 1;
    while(run < size && failure[run] == run) ++run;
    const int blocks = period <= size / 2 ? size / period : 1;
    result.reserve(std::max(run, blocks) - 1);
    for(int i = 1; i < run; ++i) result.emplace_back(i + 1, i + 1);
    for(int i = run; i < size; ++i){
        const int prefix_length = i + 1;
        const int block_length = prefix_length - failure[i];
        if(block_length > prefix_length / 2 || prefix_length % block_length != 0) continue;
        const int repetition_count = prefix_length / block_length;
        result.emplace_back(prefix_length, repetition_count);
    }
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_AUTOMATA_PERIODIC_PREFIXES_HPP_INCLUDED
