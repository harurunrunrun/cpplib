#ifndef CPPLIB_SRC_STRUCTURE_SEGTREE_SPECIALIZED_RANGE_SET_RANGE_COMPOSITE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_SEGTREE_SPECIALIZED_RANGE_SET_RANGE_COMPOSITE_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <limits>
#include <memory>
#include <stdexcept>
#include <vector>

#include "../../array/static_or_vector.hpp"
#include "../../types/monoid/common_monoids.hpp"

template<class T, int MAX_SIZE = -1>
class RangeSetRangeComposite{
    static_assert(MAX_SIZE == -1 || MAX_SIZE > 0);

public:
    using affine_type = MonoidAffine<T>;

private:
    static constexpr std::ptrdiff_t fixed_base = MAX_SIZE < 0 ? -1
        : static_cast<std::ptrdiff_t>(std::bit_ceil(static_cast<std::size_t>(MAX_SIZE)));
    struct Tree{
        cpplib_detail::StaticOrVector<affine_type, fixed_base < 0 ? -1 : 2 * fixed_base> values;
        cpplib_detail::StaticOrVector<affine_type, fixed_base> actions;
        cpplib_detail::StaticOrVector<unsigned char, fixed_base> uniform;

        explicit Tree(std::size_t base): values(2 * base), actions(base), uniform(base){}
    };

    using Powers = std::array<affine_type, std::numeric_limits<unsigned>::digits>;
    int size_;
    std::size_t base_;
    std::unique_ptr<Tree> tree_;

    static int validate_size(std::size_t size){
        if(MAX_SIZE >= 0 && size > static_cast<std::size_t>(MAX_SIZE))[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (constructor).");
        }
        return cpplib_detail::checked_int_size(size);
    }

    void check(int left, int right, const char* message) const{
        if(left < 0 || left > right || right > size_)[[unlikely]] throw std::runtime_error(message);
    }

    static affine_type combine(const affine_type& left, const affine_type& right){
        return common_monoid_internal::affine_sequence_op(left, right);
    }

    static affine_type uniform_product(const affine_type& function, std::size_t length){
        if constexpr(common_monoid_internal::is_static_modint<T>){
            if(function.multiplier == T(0)) return function;
            if(function.multiplier == T(1)) return {T(1), function.addend * T(length)};
            auto result = function;
            for(std::size_t bit = std::bit_floor(length) >> 1; bit != 0; bit >>= 1){
                result = combine(result, result);
                if(length & bit) result = combine(result, function);
            }
            return result;
        }else{
            return common_monoid_internal::affine_power(function, length);
        }
    }

    static Powers make_powers(const affine_type& function, unsigned height){
        Powers result;
        result[0] = function;
        for(unsigned i = 1; i <= height; ++i) result[i] = combine(result[i - 1], result[i - 1]);
        return result;
    }

    void install(std::size_t node, unsigned height, const Powers& powers){
        tree_->values[node] = powers[height];
        if(node < base_){
            tree_->actions[node] = powers[0];
            tree_->uniform[node] = true;
        }
    }

    void update_children(
        std::size_t node, std::size_t left, std::size_t right, unsigned height,
        std::size_t begin, std::size_t end, const Powers& powers, const Powers* inherited
    ){
        const auto middle = (left + right) / 2;
        if(begin < middle){
            update(2 * node, left, middle, height - 1, begin, end, powers, inherited);
        }else if(inherited) install(2 * node, height - 1, *inherited);
        if(middle < end){
            update(2 * node + 1, middle, right, height - 1, begin, end, powers, inherited);
        }else if(inherited) install(2 * node + 1, height - 1, *inherited);
        tree_->values[node] = combine(tree_->values[2 * node], tree_->values[2 * node + 1]);
        tree_->uniform[node] = false;
    }

    void update(
        std::size_t node, std::size_t left, std::size_t right, unsigned height,
        std::size_t begin, std::size_t end, const Powers& powers, const Powers* inherited
    ){
        if(begin <= left && right <= end){
            install(node, height, powers);
            return;
        }
        if(!inherited && tree_->uniform[node]){
            // 既存の一様代入は、子に降りる間に同じ累乗表を使う。
            const auto previous = make_powers(tree_->actions[node], height - 1);
            update_children(node, left, right, height, begin, end, powers, &previous);
        }else update_children(node, left, right, height, begin, end, powers, inherited);
    }

    affine_type product(
        std::size_t node, std::size_t left, std::size_t right,
        std::size_t begin, std::size_t end
    ) const{
        if(begin <= left && right <= end) return tree_->values[node];
        if(tree_->uniform[node]){
            const auto length = std::min(end, right) - std::max(begin, left);
            return uniform_product(tree_->actions[node], length);
        }
        const auto middle = (left + right) / 2;
        if(end <= middle) return product(2 * node, left, middle, begin, end);
        if(middle <= begin) return product(2 * node + 1, middle, right, begin, end);
        return combine(product(2 * node, left, middle, begin, end),
                       product(2 * node + 1, middle, right, begin, end));
    }

public:
    explicit RangeSetRangeComposite(const std::vector<affine_type>& functions):
        size_(validate_size(functions.size())),
        base_(MAX_SIZE < 0 ? std::bit_ceil(functions.size()) : static_cast<std::size_t>(fixed_base)),
        tree_(std::make_unique<Tree>(base_)){
        for(std::size_t i = 0; i < functions.size(); ++i) tree_->values[base_ + i] = functions[i];
        for(std::size_t node = base_; node-- > 1;){
            tree_->values[node] = combine(tree_->values[2 * node], tree_->values[2 * node + 1]);
        }
    }

    int size() const{ return size_; }

    void assign(int left, int right, affine_type function){
        check(left, right, "library assertion fault: range violation (apply).");
        if(left == right) return;
        const auto powers = make_powers(function, std::bit_width(static_cast<unsigned>(right - left)) - 1);
        update(1, 0, base_, std::bit_width(base_ - 1), left, right, powers, nullptr);
    }

    void assign(int left, int right, T multiplier, T addend){
        assign(left, right, affine_type{multiplier, addend});
    }

    T evaluate(int left, int right, T value){
        check(left, right, "library assertion fault: range violation (prod).");
        if(left == right) return value;
        const auto function = product(1, 0, base_, left, right);
        return function.multiplier * value + function.addend;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_SEGTREE_SPECIALIZED_RANGE_SET_RANGE_COMPOSITE_HPP_INCLUDED
