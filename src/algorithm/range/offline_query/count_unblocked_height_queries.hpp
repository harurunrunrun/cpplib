#ifndef CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_COUNT_UNBLOCKED_HEIGHT_QUERIES_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_COUNT_UNBLOCKED_HEIGHT_QUERIES_HPP_INCLUDED

#include "../../../structure/array/static_or_vector.hpp"

#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

template<int MAX_SIZE = -1>
int count_unblocked_height_queries(
    const std::vector<int>& height,
    const std::vector<std::pair<int, int>>& queries
){
    static_assert(MAX_SIZE == -1 || MAX_SIZE > 0);
    const int size = cpplib_detail::checked_int_size(height.size());
    if(MAX_SIZE >= 0 && size > MAX_SIZE)[[unlikely]]{
        throw std::runtime_error("library assertion fault: range violation (constructor).");
    }
    if(queries.empty()) return 0;

    struct Bounds{ int left, right; };
    auto storage = std::make_unique<cpplib_detail::StaticOrVector<Bounds, MAX_SIZE>>(height.size());
    auto* bounds = storage->data();
    // Until a strictly higher element pops a position, its right field
    // links to the preceding entry of the non-increasing stack.
    int top = -1;
    for(int i = 0; i < size; ++i){
        while(top >= 0 && height[top] < height[i]){
            const int previous = bounds[top].right;
            bounds[top].right = i;
            top = previous;
        }
        bounds[i].left = top >= 0 && height[top] == height[i] ? bounds[top].left : top;
        bounds[i].right = top;
        top = i;
    }
    while(top >= 0){
        const int previous = bounds[top].right;
        bounds[top].right = size;
        top = previous;
    }
    int answer = 0;
    for(const auto& [from, to]: queries){
        if(from < 0 || to < 0 || size <= from || size <= to)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: index out of range "
                "(count_unblocked_height_queries)."
            );
        }
        answer += (bounds[from].left <= to) & (to <= bounds[from].right);
    }
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_RANGE_OFFLINE_QUERY_COUNT_UNBLOCKED_HEIGHT_QUERIES_HPP_INCLUDED
