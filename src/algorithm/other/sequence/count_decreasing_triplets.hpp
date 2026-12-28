#ifndef CPPLIB_SRC_ALGORITHM_OTHER_SEQUENCE_COUNT_DECREASING_TRIPLETS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_OTHER_SEQUENCE_COUNT_DECREASING_TRIPLETS_HPP_INCLUDED

#include "../../../structure/array/static_or_vector.hpp"

#include <algorithm>
#include <memory>
#include <numeric>
#include <vector>

#include "../../../structure/fenwick_tree/fenwick_tree.hpp"

template<class T, int MAX_SIZE = -1>
long long count_decreasing_triplets(const std::vector<T>& values){
    const int size = cpplib_detail::checked_int_size(values.size());
    struct Group{
        int smaller;
        int seen;
    };
    std::vector<Group> groups;
    groups.reserve(values.size());
    std::vector<int> rank(values.size());
    {
        std::vector<int> order(values.size());
        std::iota(order.begin(), order.end(), 0);
        if(!std::is_sorted(values.begin(), values.end())){
            std::sort(order.begin(), order.end(), [&](int i, int j){
                return values[i] < values[j];
            });
        }
        for(int i = 0; i < size; ++i){
            if(i == 0 || !(values[order[i - 1]] == values[order[i]])){
                groups.push_back({i, 0});
            }
            rank[order[i]] = static_cast<int>(groups.size()) - 1;
        }
    }
    auto left = std::make_unique<FenwickTree<int, MAX_SIZE>>(static_cast<int>(groups.size()));
    if(groups.size() < 3) return 0;
    long long answer = 0;
    for(int position = 0; position < size; ++position){
        const int r = rank[position];
        auto& group = groups[r];
        const int smaller_on_left = left->prefix_sum(r);
        const int greater_on_left = position - smaller_on_left - group.seen;
        // The first sorted position counts all strictly smaller elements.
        const int smaller_on_right = group.smaller - smaller_on_left;
        answer += static_cast<long long>(greater_on_left) * smaller_on_right;
        ++group.seen;
        left->add(r, 1);
    }
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_OTHER_SEQUENCE_COUNT_DECREASING_TRIPLETS_HPP_INCLUDED
