#ifndef CPPLIB_SRC_ALGORITHM_TREE_CONSTRUCTION_CARTESIAN_TREE_PARENT_ARRAY_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_TREE_CONSTRUCTION_CARTESIAN_TREE_PARENT_ARRAY_HPP_INCLUDED

#include <functional>
#include <limits>
#include <stdexcept>
#include <vector>

#include "cartesian_tree.hpp"

template<class T, class Compare = std::less<T>>
std::vector<int> cartesian_tree_parent_array(
    const std::vector<T>& values,
    Compare compare = Compare()
){
    if(values.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())){
        throw std::length_error("array size exceeds the index type");
    }
    const int n = static_cast<int>(values.size());
    std::vector<int> parent(values.size());
    std::vector<int> stack;
    stack.reserve(values.size());
    for(int i = 0; i < n; ++i){
        int last = -1;
        while(!stack.empty() && compare(values[i], values[stack.back()])){
            last = stack.back();
            stack.pop_back();
        }
        // A new root points to itself until a later element replaces it.
        parent[i] = stack.empty() ? i : stack.back();
        if(last != -1) parent[last] = i;
        stack.push_back(i);
    }
    return parent;
}

#endif  // CPPLIB_SRC_ALGORITHM_TREE_CONSTRUCTION_CARTESIAN_TREE_PARENT_ARRAY_HPP_INCLUDED
