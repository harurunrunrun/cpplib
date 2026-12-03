#ifndef CPPLIB_SRC_STRUCTURE_SEGTREE_SPECIALIZED_RANGE_AFFINE_RANGE_SUM_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_SEGTREE_SPECIALIZED_RANGE_AFFINE_RANGE_SUM_HPP_INCLUDED

#include <memory>
#include <vector>

#include "../../types/monoid/common_monoids.hpp"
#include "../basic/lazysegtree.hpp"

namespace lazy_segtree_internal{

template<class Value>
struct AffineSumOnSegments : AffineSumMonoidAct<Value>{
    constexpr Value op(const Value& left, const Value& right) const{ return left + right; }
};

template<class Value>
inline constexpr bool uses_segment_length<AffineSumOnSegments<Value>> = true;

} // namespace lazy_segtree_internal

template<class T, int MAX_SIZE = -1>
class RangeAffineRangeSum{
public:
    using affine_type = MonoidAffine<T>;

private:
    using aggregate_type = SumLengthAggregate<T>;
    static constexpr bool compact_sum = common_monoid_internal::is_static_modint<T>;
    static constexpr auto action = []{
        if constexpr(compact_sum) return lazy_segtree_internal::AffineSumOnSegments<T>{};
        else return AffineSumAggregateMonoidAct<T>{};
    }();
    using Tree = LazySegtree<action, MAX_SIZE>;
    std::unique_ptr<Tree> tree_;
    int size_;

    static std::vector<aggregate_type> make_aggregates(
        const std::vector<T>& values
    ){
        std::vector<aggregate_type> aggregates;
        aggregates.reserve(values.size());
        for(const T& value: values) aggregates.push_back({value, 1});
        return aggregates;
    }

    static std::unique_ptr<Tree> make_tree(const std::vector<T>& values){
        if constexpr(compact_sum) return std::make_unique<Tree>(values);
        else return std::make_unique<Tree>(make_aggregates(values));
    }

public:
    explicit RangeAffineRangeSum(const std::vector<T>& values):
        tree_(make_tree(values)),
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

    T range_sum(int left, int right){
        if constexpr(compact_sum) return tree_->prod(left, right);
        else return tree_->prod(left, right).sum;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_SEGTREE_SPECIALIZED_RANGE_AFFINE_RANGE_SUM_HPP_INCLUDED
