#ifndef CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_MAXIMUM_ZERO_SUM_SUBARRAY_LENGTHS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_MAXIMUM_ZERO_SUM_SUBARRAY_LENGTHS_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../other/offline_query/batch_framework/mo.hpp"

inline std::vector<int> maximum_zero_sum_subarray_lengths(
    const std::vector<int>& values,
    const std::vector<std::pair<int, int>>& ranges
){
    class DistanceMaximum{
        int shift_;
        std::vector<int> frequency_;
        std::vector<int> block_frequency_;
    public:
        explicit DistanceMaximum(int limit)
            : shift_(std::bit_width(static_cast<unsigned>(limit)) / 2),
              frequency_(static_cast<std::size_t>(limit + 1)),
              block_frequency_(static_cast<std::size_t>((limit >> shift_) + 1)){}
        void add(int distance){
            ++frequency_[static_cast<std::size_t>(distance)];
            ++block_frequency_[static_cast<std::size_t>(distance >> shift_)];
        }
        void erase(int distance){
            --frequency_[static_cast<std::size_t>(distance)];
            --block_frequency_[static_cast<std::size_t>(distance >> shift_)];
        }
        int maximum(int upper) const{
            // No span can exceed the current query length.
            for(int block = upper >> shift_; block >= 0; --block){
                const int lower = block << shift_;
                if(block_frequency_[block] != 0){
                    for(int distance = upper; distance >= lower; --distance){
                        if(frequency_[distance] != 0) return distance;
                    }
                }
                upper = lower - 1;
            }
            return 0;
        }
    };

    // Mo uses int indices, including the extra position for the empty prefix.
    if(values.size() >= static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
       ranges.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))[[unlikely]]{
        throw std::length_error("array size exceeds the index type");
    }
    const int size = static_cast<int>(values.size());
    Mo mo(size + 1);
    for(const auto& [left, right]: ranges){
        if(left < 0 || right < left || size < right)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: invalid range "
                "(maximum_zero_sum_subarray_lengths)."
            );
        }
        mo.add_query(left, right + 1);
    }
    if(ranges.empty()) return {};

    std::vector<int> answer(ranges.size());
    struct Span{
        int begin;
        int end;
    };
    std::vector<int> id(values.size() + 1);
    std::vector<Span> spans;
    {
        std::vector<long long> prefix(id.size());
        for(int i = 0; i < size; ++i) prefix[i + 1] = prefix[i] + values[i];
        const auto [low, high] = std::minmax_element(prefix.begin(), prefix.end());
        const auto width = static_cast<unsigned long long>(*high)
            - static_cast<unsigned long long>(*low);
        if(width == 0){
            for(std::size_t i = 0; i < ranges.size(); ++i){
                answer[i] = ranges[i].second - ranges[i].first;
            }
            return answer;
        }
        if(width <= values.size()){
            // Small steps (e.g. +/-1) need no coordinate compression.
            spans.resize(static_cast<std::size_t>(width + 1));
            for(int i = 0; i <= size; ++i) id[i] = static_cast<int>(prefix[i] - *low);
        }else{
            auto sorted = prefix;
            std::sort(sorted.begin(), sorted.end());
            sorted.erase(std::unique(sorted.begin(), sorted.end()), sorted.end());
            if(sorted.size() == prefix.size()) return answer;
            spans.resize(sorted.size());
            for(int i = 0; i <= size; ++i){
                id[i] = static_cast<int>(
                    std::lower_bound(sorted.begin(), sorted.end(), prefix[i]) - sorted.begin()
                );
            }
        }
    }
    std::vector<int> positions(id.size());
    // Pack occurrences of each sum into one contiguous run in increasing order.
    for(int group: id) ++spans[group].end;
    int offset = 0;
    for(auto& span: spans){
        offset += span.end;
        span.end = offset;
    }
    for(int i = size; i >= 0; --i) positions[--spans[id[i]].end] = i;
    for(auto& span: spans) span.begin = span.end;

    DistanceMaximum distances(size);
    // Each cursor counts occurrences before the corresponding Mo boundary,
    // relative to the start of its run. Empty and singleton spans contribute zero.
    const auto move = [&](int index, int delta_begin, int delta_end){
        auto& [begin, end] = spans[id[index]];
        if(end - begin > 1) distances.erase(positions[end - 1] - positions[begin]);
        begin += delta_begin;
        end += delta_end;
        if(end - begin > 1) distances.add(positions[end - 1] - positions[begin]);
    };
    mo.solve(
        [&](int i){ move(i, -1, 0); },
        [&](int i){ move(i, 0, 1); },
        [&](int i){ move(i, 1, 0); },
        [&](int i){ move(i, 0, -1); },
        [&](int query){
            const auto& [left, right] = ranges[query];
            answer[query] = distances.maximum(right - left);
        }
    );
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_MAXIMUM_ZERO_SUM_SUBARRAY_LENGTHS_HPP_INCLUDED
