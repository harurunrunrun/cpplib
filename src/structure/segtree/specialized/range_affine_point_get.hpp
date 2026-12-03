#ifndef CPPLIB_SRC_STRUCTURE_SEGTREE_SPECIALIZED_RANGE_AFFINE_POINT_GET_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_SEGTREE_SPECIALIZED_RANGE_AFFINE_POINT_GET_HPP_INCLUDED

#include <memory>
#include <vector>

#include "../../types/monoid/common_monoids.hpp"
#include "../basic/dualsegtree.hpp"

template<class T, int MAX_SIZE = -1>
class RangeAffinePointGet{
public:
    using affine_type = MonoidAffine<T>;

private:
    static constexpr T apply_one(affine_type function, T value){
        return common_monoid_internal::affine_sum_mapping(function, value, 1);
    }

    using Action = Monoid_Act<
        common_monoid_internal::add_op<T>,
        common_monoid_internal::zero<T>,
        apply_one,
        common_monoid_internal::affine_composition<T>,
        common_monoid_internal::affine_id<T>
    >;
    using Tree = DualSegtree<Action{}, MAX_SIZE>;
    std::unique_ptr<Tree> tree_;
    int size_;

public:
    explicit RangeAffinePointGet(const std::vector<T>& values):
        tree_(std::make_unique<Tree>(values)),
        size_(static_cast<int>(values.size())){}

    int size() const{
        return size_;
    }

    void apply(int left, int right, affine_type function){
        tree_->apply(left, right, function);
    }

    void apply(int left, int right, T multiplier, T addend){
        apply(left, right, affine_type{multiplier, addend});
    }

    T get(int index){
        return tree_->get(index);
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_SEGTREE_SPECIALIZED_RANGE_AFFINE_POINT_GET_HPP_INCLUDED
