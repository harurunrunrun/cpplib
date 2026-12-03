#ifndef CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_RANGE_MODE_QUERIES_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_RANGE_MODE_QUERIES_HPP_INCLUDED

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

// A mode and its multiplicity for each nonempty half-open interval.
template<class T>
std::vector<std::pair<T, int>> range_mode_queries(
    const std::vector<T>& values, const std::vector<std::pair<int, int>>& ranges){
    if(values.size() > std::numeric_limits<int>::max() ||
       ranges.size() > std::numeric_limits<int>::max()){
        throw std::length_error("range mode input size");
    }
    const int n = static_cast<int>(values.size());
    const int q = static_cast<int>(ranges.size());
    for(auto [l, r]: ranges){
        if(l < 0 || l >= r || r > n) throw std::out_of_range("range mode interval");
    }
    if(q == 0) return {};

    std::vector<T> keys = values;
    std::sort(keys.begin(), keys.end());
    keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
    std::vector<std::pair<T, int>> answer(q);
    if(keys.size() == values.size() || keys.size() == 1){
        for(int i = 0; i < q; ++i){
            const auto [left, right] = ranges[i];
            answer[i] = {values[left], keys.size() == 1 ? right - left : 1};
        }
        return answer;
    }

    std::vector<int> a(n), order(q), block_of(q), count(keys.size());
    for(int i = 0; i < n; ++i){
        a[i] = static_cast<int>(std::lower_bound(keys.begin(), keys.end(), values[i]) - keys.begin());
    }
    std::iota(order.begin(), order.end(), 0);
    const int block = std::max(1, static_cast<int>(n / std::sqrt(q)));
    for(int i = 0; i < q; ++i) block_of[i] = ranges[i].first / block;
    std::sort(order.begin(), order.end(), [&](int x, int y){
        if(block_of[x] != block_of[y]) return block_of[x] < block_of[y];
        return ranges[x].second < ranges[y].second;
    });

    struct Mode{ int key = -1; int frequency = 0; };
    const auto add = [&](int left, int right, Mode& mode){
        for(int i = left; i < right; ++i){
            const int key = a[i];
            const int frequency = ++count[key];
            if(frequency > mode.frequency) mode = {key, frequency};
        }
    };
    int current_block = -1, boundary = 0, right = 0;
    Mode suffix;
    for(int id: order){
        const auto [l, r] = ranges[id];
        if(current_block != block_of[id]){
            current_block = block_of[id];
            const int start = current_block * block;
            boundary = start + std::min(block, n - start);
            right = boundary;
            suffix = {};
            std::fill(count.begin(), count.end(), 0);
        }
        // Right endpoints are sorted within each block, so this suffix only grows.
        if(r > right){
            add(right, r, suffix);
            right = r;
        }
        Mode mode = suffix;
        const int end = std::min(r, boundary);
        add(l, end, mode);
        answer[id] = {keys[mode.key], mode.frequency};
        for(int i = l; i < end; ++i) --count[a[i]];
    }
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_RANGE_MODE_QUERIES_HPP_INCLUDED
