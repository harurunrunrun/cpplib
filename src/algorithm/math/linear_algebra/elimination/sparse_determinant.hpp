#ifndef CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_ELIMINATION_SPARSE_DETERMINANT_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_ELIMINATION_SPARSE_DETERMINANT_HPP_INCLUDED

#include <algorithm>
#include <cstdint>
#include <limits>
#include <numeric>
#include <random>
#include <stdexcept>
#include <vector>
#include "../../../../structure/modint/modint.hpp"
#include "../../sequence/linear_recurrence.hpp"

template<class T>struct SparseMatrixEntry{int row,column;T value;};

namespace sparse_determinant_internal{

template<class T, class Right>
T sum_products(const T* left, std::size_t count, Right right){
    T sum{};
    for(std::size_t i = 0; i < count; ++i) sum += left[i] * right(i);
    return sum;
}

template<int MOD, class Right>
Modint<MOD> sum_products(const Modint<MOD>* left, std::size_t count, Right right){
    constexpr std::uint64_t max_factor = MOD > 1 ? MOD - 1 : 1;
    constexpr std::size_t block = std::min<std::uint64_t>(
        32, (std::numeric_limits<std::uint64_t>::max() - max_factor) /
            (max_factor * max_factor));
    std::uint64_t sum = 0;
    for(std::size_t i = 0; i < count;){
        const std::size_t end = std::min(i + block, count);
        for(; i < end; ++i){
            sum += static_cast<std::uint64_t>(left[i].val()) * right(i).val();
        }
        sum %= MOD;
    }
    return Modint<MOD>::raw(static_cast<int>(sum));
}

} // namespace sparse_determinant_internal

template<class T,int MAX_SIZE=-1>
T sparse_determinant(int size,const std::vector<SparseMatrixEntry<T>>& entries,
    std::uint64_t seed=std::random_device{}()){
    if(size<0 || (MAX_SIZE>=0 && size>MAX_SIZE))throw std::length_error("sparse_determinant: invalid matrix size");
    for(const auto& e:entries)
        if(e.row<0 || e.row>=size || e.column<0 || e.column>=size)
            throw std::out_of_range("sparse_determinant: invalid entry");
    if(size==0)return T(1);
    if(entries.empty())return T(0);
    std::vector<std::size_t> offset(static_cast<std::size_t>(size) + 1);
    bool lower_triangular = true, upper_triangular = true;
    for(const auto& entry: entries){
        ++offset[entry.row + 1];
        lower_triangular &= entry.row >= entry.column;
        upper_triangular &= entry.row <= entry.column;
    }
    for(int row = 0; row < size; ++row){
        if(offset[row + 1] == 0) return T(0);
    }
    if(lower_triangular || upper_triangular){
        std::vector<T> diagonal(size);
        for(const auto& entry: entries){
            if(entry.row == entry.column) diagonal[entry.row] += entry.value;
        }
        T answer(1);
        for(const T& value: diagonal) answer *= value;
        return answer;
    }
    std::partial_sum(offset.begin(), offset.end(), offset.begin());
    std::vector<int> columns(entries.size());
    std::vector<T> coefficients(entries.size()), scaled(entries.size());
    for(const auto& entry: entries){
        const auto index = offset[entry.row]++;
        columns[index] = entry.column;
        coefficients[index] = entry.value;
    }
    std::move_backward(offset.begin(), offset.end() - 1, offset.end());
    offset.front() = 0;
    std::mt19937_64 rng(seed);
    const auto random_nonzero=[&](){return T(static_cast<long long>(rng()%(T::get_mod()-1)+1));};
    std::vector<T> diagonal(size),projection(size),state(size),next(size),sequence(2*size);
    for(int attempt=0;attempt<2;++attempt){
        T diagonal_product(1);
        for(int i=0;i<size;++i){
            diagonal[i]=random_nonzero();projection[i]=random_nonzero();state[i]=random_nonzero();
            diagonal_product*=diagonal[i];
        }
        for(int row = 0; row < size; ++row){
            for(std::size_t i = offset[row]; i < offset[row + 1]; ++i){
                scaled[i] = coefficients[i] * diagonal[row];
            }
        }
        for(int step=0;step<2*size;++step){
            sequence[step] = sparse_determinant_internal::sum_products(
                projection.data(), projection.size(), [&](std::size_t i) -> const T&{
                    return state[i];
                });
            if(step+1==2*size)break;
            for(int row = 0; row < size; ++row){
                const auto begin = offset[row];
                next[row] = sparse_determinant_internal::sum_products(
                    scaled.data() + begin, offset[row + 1] - begin,
                    [&](std::size_t i) -> const T&{ return state[columns[begin + i]]; });
            }
            state.swap(next);
        }
        const auto recurrence=berlekamp_massey<T,MAX_SIZE>(sequence);
        if(recurrence.degree()==size){
            T result=recurrence.coefficient(size-1)/diagonal_product;
            if((size&1)==0)result=-result;
            return result;
        }
    }
    return T{};
}

#endif  // CPPLIB_SRC_ALGORITHM_MATH_LINEAR_ALGEBRA_ELIMINATION_SPARSE_DETERMINANT_HPP_INCLUDED
