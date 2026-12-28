#ifndef CPPLIB_SRC_STRUCTURE_FENWICK_TREE_RANGE_ADD_POINT_GET_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_FENWICK_TREE_RANGE_ADD_POINT_GET_HPP_INCLUDED

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <type_traits>

#include "fenwick_tree.hpp"

template<class T, int MAX_SIZE = -1>
class RangeAddPointGet{
    std::unique_ptr<FenwickTree<T, MAX_SIZE>> difference_;

public:
    explicit RangeAddPointGet(int size)
        : difference_(std::make_unique<FenwickTree<T, MAX_SIZE>>(size)){}

    int size() const{ return difference_->size(); }

    void add(int left, int right, const T& value){
        if(left < 0 || right < left || size() < right)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: invalid range (RangeAddPointGet)."
            );
        }
        if(left == right) return;
        if constexpr(std::is_integral_v<T> && !std::is_same_v<T, bool>){
            // 0 始まりの更新では下位の 0 を順に立てる。left が初めて
            // right 以上になった位置で合流し、以降の加減算は相殺される。
            for(; left < right; left |= left + 1) difference_->data[left + 1] += value;
            const int end = std::min(left, size());
            for(; right < end; right |= right + 1) difference_->data[right + 1] -= value;
            return;
        }
        difference_->add(left, value);
        if(right < size()) difference_->add(right, -value);
    }

    T get(int position) const{
        if(position < 0 || size() <= position)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: invalid index (RangeAddPointGet)."
            );
        }
        return difference_->prefix_sum(position + 1);
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_FENWICK_TREE_RANGE_ADD_POINT_GET_HPP_INCLUDED
