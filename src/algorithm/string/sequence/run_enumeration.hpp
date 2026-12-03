#ifndef CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_RUN_ENUMERATION_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_RUN_ENUMERATION_HPP_INCLUDED

#include <algorithm>
#include <string>
#include <tuple>
#include <vector>

#include "maximum_consecutive_repetitions.hpp"

struct StringRun{
    int left;
    int right;
    int period;

    friend bool operator==(const StringRun&, const StringRun&) = default;
};

inline std::vector<StringRun> enumerate_runs(const std::string& text){
    const int length = static_cast<int>(text.size());
    if(length < 2) return {};
    const maximum_consecutive_repetitions_internal::LcpQuery forward(text);
    const std::string reversed(text.rbegin(), text.rend());
    const maximum_consecutive_repetitions_internal::LcpQuery backward(reversed);
    std::vector<StringRun> result;
    maximum_consecutive_repetitions_internal::inspect_runs(text, forward, backward,
        [&](int left, int right, int period){ result.push_back({left, right, period}); });
    std::sort(result.begin(), result.end(), [](const StringRun& left,
                                              const StringRun& right){
        return std::tuple(left.left, left.right, left.period)
            < std::tuple(right.left, right.right, right.period);
    });
    result.erase(std::unique(result.begin(), result.end()), result.end());
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_RUN_ENUMERATION_HPP_INCLUDED
