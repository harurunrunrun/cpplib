#ifndef CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_OFFLINE_RANGE_MEX_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_OFFLINE_RANGE_MEX_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

inline std::vector<std::size_t> offline_range_mex(
    const std::vector<std::int64_t>& values,
    const std::vector<std::pair<std::size_t, std::size_t>>& ranges
){
    std::size_t begin = values.size(), end = 0, max_length = 0;
    for(const auto& [left, right]: ranges){
        if(left > right || right > values.size()){
            throw std::out_of_range("offline_range_mex: invalid half-open range");
        }
        if(left == right) continue;
        begin = std::min(begin, left);
        end = std::max(end, right);
        max_length = std::max(max_length, right - left);
    }
    std::vector<std::size_t> answer(ranges.size());
    if(max_length == 0) return answer;

    // Bucket nonempty ranges by their last element. Until a query is
    // answered, its output slot stores the next query in the same bucket.
    std::vector<std::size_t> head(end - begin, ranges.size());
    for(std::size_t i = 0; i < ranges.size(); ++i){
        const auto [left, right] = ranges[i];
        if(left != right) answer[i] = std::exchange(head[right - 1 - begin], i);
    }

    // No range can contain every value from 0 through max_length.
    const std::size_t universe = max_length + 1;
    std::size_t leaf_count = 1;
    while(leaf_count < universe) leaf_count <<= 1;
    std::vector<std::size_t> minimum_last_plus_one(leaf_count << 1, 0);
    const auto set_last = [&](std::size_t position, std::size_t last_plus_one){
        std::size_t node = leaf_count + position;
        minimum_last_plus_one[node] = last_plus_one;
        while(node > 1){
            node >>= 1;
            const std::size_t next = std::min(
                minimum_last_plus_one[node << 1], minimum_last_plus_one[node << 1 | 1]
            );
            if(minimum_last_plus_one[node] == next) break;
            minimum_last_plus_one[node] = next;
        }
    };
    const auto first_before = [&](std::size_t boundary_plus_one){
        std::size_t node = 1;
        while(node < leaf_count){
            if(minimum_last_plus_one[node << 1] < boundary_plus_one) node <<= 1;
            else node = node << 1 | 1;
        }
        return node - leaf_count;
    };

    for(std::size_t i = begin; i < end; ++i){
        const std::int64_t value = values[i];
        if(value >= 0 && static_cast<std::uint64_t>(value) < max_length){
            set_last(static_cast<std::size_t>(value), i + 1);
        }
        std::size_t query = head[i - begin];
        while(query != ranges.size()){
            const std::size_t left = ranges[query].first;
            const std::size_t mex = minimum_last_plus_one[leaf_count] <= left
                ? 0 : first_before(left + 1);
            query = std::exchange(answer[query], mex);
        }
    }
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_OFFLINE_RANGE_MEX_HPP_INCLUDED
