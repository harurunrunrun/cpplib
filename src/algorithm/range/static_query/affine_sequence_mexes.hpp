#ifndef CPPLIB_SRC_ALGORITHM_RANGE_STATIC_QUERY_AFFINE_SEQUENCE_MEXES_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_RANGE_STATIC_QUERY_AFFINE_SEQUENCE_MEXES_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace affine_sequence_mex_detail{
inline __int128 floor_div(__int128 numerator, __int128 denominator){
    __int128 quotient = numerator / denominator;
    const __int128 remainder = numerator % denominator;
    if(remainder != 0 && ((remainder < 0) != (denominator < 0))) --quotient;
    return quotient;
}
inline __int128 ceil_div(__int128 numerator, __int128 denominator){
    return -floor_div(-numerator, denominator);
}
}  // namespace affine_sequence_mex_detail

inline std::vector<std::size_t> affine_sequence_mexes(
    const std::vector<std::int64_t>& initial,
    const std::vector<std::int64_t>& slope,
    std::size_t step_count
){
    if(initial.size() != slope.size()){
        throw std::invalid_argument("affine_sequence_mexes: initial and slope sizes differ");
    }
    const std::size_t limit = initial.size();
    std::vector<bool> constant_present(limit + 1, false);
    const auto step_range = [&](std::size_t index){
        const __int128 a = initial[index];
        const __int128 b = slope[index];
        __int128 low;
        __int128 high;
        if(b > 0){
            low = affine_sequence_mex_detail::ceil_div(-a, b);
            high = affine_sequence_mex_detail::floor_div(
                static_cast<__int128>(limit) - a, b
            );
        }else{
            low = affine_sequence_mex_detail::ceil_div(
                static_cast<__int128>(limit) - a, b
            );
            high = affine_sequence_mex_detail::floor_div(-a, b);
        }
        return std::pair<__int128, __int128>{
            std::max<__int128>(low, 1),
            std::min<__int128>(high, static_cast<__int128>(step_count))
        };
    };
    constexpr std::size_t nested_step_limit = 4096;
    constexpr std::size_t small_input_limit = 4096;
    constexpr std::size_t small_input_step_ratio = 8;
    constexpr __int128 maximum_average_events = 16;
    const __int128 flat_event_limit =
        maximum_average_events * static_cast<__int128>(step_count);
    __int128 event_count = 0;
    bool too_many_events = false;
    const bool prefer_nested = step_count <= nested_step_limit ||
        (limit <= small_input_limit &&
         step_count <= small_input_step_ratio * limit);
    for(std::size_t index = 0; index < initial.size(); ++index){
        if(slope[index] == 0){
            const __int128 value = initial[index];
            if(0 <= value && value <= static_cast<__int128>(limit)){
                constant_present[static_cast<std::size_t>(value)] = true;
            }
            continue;
        }
        if(prefer_nested) continue;
        const auto [low, high] = step_range(index);
        if(low <= high && !too_many_events){
            const __int128 count = high - low + 1;
            if(count > flat_event_limit - event_count){
                too_many_events = true;
            }else{
                event_count += count;
            }
        }
    }
    // Flat storage avoids one allocation per step for sparse workloads.  Keep
    // the nested representation for small or dense workloads, where filling
    // the flat representation would add an unhelpful second traversal.
    const bool use_flat = !prefer_nested && !too_many_events;
    const auto enumerate_values = [&](const auto& append){
        for(std::size_t index = 0; index < initial.size(); index++){
            const __int128 a = initial[index];
            const __int128 b = slope[index];
            if(b == 0) continue;
            const auto [low, high] = step_range(index);
            for(__int128 step = low; step <= high; step++){
                const std::size_t position =
                    static_cast<std::size_t>(step - 1);
                const std::size_t value = static_cast<std::size_t>(
                    a + b * step
                );
                append(position, value);
            }
        }
    };
    if(!use_flat){
        std::vector<std::vector<std::size_t>> values_at(step_count);
        for(std::size_t index = 0; index < initial.size(); index++){
            const __int128 a = initial[index];
            const __int128 b = slope[index];
            if(b == 0) continue;
            __int128 low;
            __int128 high;
            if(b > 0){
                low = affine_sequence_mex_detail::ceil_div(-a, b);
                high = affine_sequence_mex_detail::floor_div(
                    static_cast<__int128>(limit) - a, b
                );
            }else{
                low = affine_sequence_mex_detail::ceil_div(
                    static_cast<__int128>(limit) - a, b
                );
                high = affine_sequence_mex_detail::floor_div(-a, b);
            }
            low = std::max<__int128>(low, 1);
            high = std::min<__int128>(
                high, static_cast<__int128>(step_count)
            );
            for(__int128 step = low; step <= high; step++){
                const __int128 value = a + b * step;
                values_at[static_cast<std::size_t>(step - 1)].push_back(
                    static_cast<std::size_t>(value)
                );
            }
        }
        std::vector<std::size_t> candidates;
        candidates.reserve(limit + 1);
        for(std::size_t value = 0; value <= limit; value++){
            if(!constant_present[value]) candidates.push_back(value);
        }
        std::vector<std::size_t> answer(step_count, 0);
        std::vector<std::size_t> stamp(limit + 1, 0);
        for(std::size_t step = 0; step < step_count; step++){
            const std::size_t token = step + 1;
            for(const std::size_t value: values_at[step]){
                stamp[value] = token;
            }
            std::size_t mex = limit + 1;
            for(const std::size_t value: candidates){
                if(stamp[value] != token){
                    mex = value;
                    break;
                }
            }
            answer[step] = mex;
        }
        return answer;
    }
    std::vector<std::size_t> value_offsets(step_count + 1);
    enumerate_values([&](std::size_t position, std::size_t){
        ++value_offsets[position + 1];
    });
    std::partial_sum(
        value_offsets.begin(), value_offsets.end(), value_offsets.begin()
    );
    std::vector<std::size_t> flat_values(value_offsets.back());
    if(!flat_values.empty()){
        enumerate_values([&](std::size_t position, std::size_t value){
            flat_values[value_offsets[position]++] = value;
        });
    }
    std::move_backward(
        value_offsets.begin(), value_offsets.end() - 1, value_offsets.end()
    );
    value_offsets.front() = 0;

    // Only values not taken by a constant sequence can be the MEX; each one
    // skipped at a step is taken at that step, so a scan costs at most
    // values_at[step].size() + 1.
    std::vector<std::size_t> candidates;
    for(std::size_t value = 0; value <= limit; value++){
        if(!constant_present[value]) candidates.push_back(value);
    }
    std::vector<std::size_t> answer(step_count, 0);
    std::vector<std::size_t> stamp(limit + 1, 0);
    const std::span<const std::size_t> all_values(flat_values);
    for(std::size_t step = 0; step < step_count; step++){
        const std::size_t token = step + 1;
        const std::size_t begin = value_offsets[step];
        for(const std::size_t value: all_values.subspan(
                begin, value_offsets[step + 1] - begin
            )){
            stamp[value] = token;
        }
        std::size_t mex = limit + 1;
        for(const std::size_t value: candidates){
            if(stamp[value] != token){
                mex = value;
                break;
            }
        }
        answer[step] = mex;
    }
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_RANGE_STATIC_QUERY_AFFINE_SEQUENCE_MEXES_HPP_INCLUDED
