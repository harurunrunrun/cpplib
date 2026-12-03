#ifndef CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_MAXIMUM_CONSECUTIVE_REPETITIONS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_MAXIMUM_CONSECUTIVE_REPETITIONS_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "../suffix/suffix_array.hpp"
#include "../../../structure/range_query/aggregation/sparse_table.hpp"
#include "../../../structure/types/monoid/common_monoids.hpp"

namespace maximum_consecutive_repetitions_internal{

class LinearRangeMinimum{
    static constexpr MinMonoid<int> minimum_{};
    int block_size_ = 1;
    int block_shift_ = 0;
    std::vector<int> values_;
    std::vector<unsigned> masks_;
    SparseTable<minimum_> blocks_;

    int within_block(int left, int right) const{
        const unsigned remaining = masks_[right] >> (left & (block_size_ - 1));
        return values_[left + std::countr_zero(remaining)];
    }

public:
    void build(std::vector<int> values){
        values_ = std::move(values);
        masks_.resize(values_.size());
        const int size = static_cast<int>(values_.size());
        if(size == 0) return;

        // A logarithmic block size keeps the sparse table over blocks linear.
        constexpr auto largest_block = std::bit_floor(
            static_cast<unsigned>(std::numeric_limits<unsigned>::digits));
        const auto width = static_cast<unsigned>(std::bit_width(static_cast<unsigned>(size)));
        block_size_ = static_cast<int>(std::min(std::bit_ceil(width), largest_block));
        block_shift_ = std::countr_zero(static_cast<unsigned>(block_size_));
        std::vector<int> minima;
        minima.reserve(((size - 1) >> block_shift_) + 1);
        for(int begin = 0; begin < size; ){
            const int end = begin + std::min(block_size_, size - begin);
            unsigned mask = 0;
            for(int position = begin; position < end; ++position){
                // Each mask stores the increasing stack of suffix minimum candidates.
                while(mask != 0){
                    const int top = std::bit_width(mask) - 1;
                    if(values_[begin + top] < values_[position]) break;
                    mask ^= 1U << top;
                }
                mask |= 1U << (position - begin);
                masks_[position] = mask;
            }
            minima.push_back(values_[begin + std::countr_zero(mask)]);
            begin = end;
        }
        blocks_ = SparseTable<minimum_>(minima);
    }

    int query(int left, int right) const{
        if(left > right) std::swap(left, right);
        const int first = left >> block_shift_;
        const int last = right >> block_shift_;
        if(first == last) return within_block(left, right);

        int result = std::min(within_block(left, ((first + 1) << block_shift_) - 1),
                              within_block(last << block_shift_, right));
        if(first + 1 < last) result = std::min(result, blocks_.prod(first + 1, last));
        return result;
    }
};

class LcpQuery{
    int length_;
    std::vector<int> rank_;
    LinearRangeMinimum minimum_;

public:
    explicit LcpQuery(const std::string& text):
        length_(static_cast<int>(text.size())){
        const std::vector<int> suffixes = suffix_array(text);
        rank_.resize(static_cast<std::size_t>(length_));
        for(int index = 0; index < length_; ++index){
            rank_[static_cast<std::size_t>(
                suffixes[static_cast<std::size_t>(index)]
            )] = index;
        }
        minimum_.build(suffix_array_internal::lcp_array_from_ranks(text, suffixes, rank_));
    }

    const std::vector<int>& ranks() const{
        return rank_;
    }

    int query(int first, int second) const{
        if(first == second) return length_ - first;
        int left = rank_[static_cast<std::size_t>(first)];
        int right = rank_[static_cast<std::size_t>(second)];
        if(left > right) std::swap(left, right);
        return minimum_.query(left, right - 1);
    }
};

template<bool ReverseOrder, class Inspect>
void inspect_lyndon_roots(
    const std::string& text,
    const LcpQuery& forward,
    const LcpQuery& backward,
    std::vector<int>& stack,
    Inspect& inspect
){
    const auto& rank = forward.ranks();
    const int length = static_cast<int>(rank.size());
    stack.clear();
    for(int right = 0; right < length; ++right){
        while(!stack.empty() && (ReverseOrder ? rank[right] > rank[stack.back()]
                                              : rank[right] < rank[stack.back()])){
            const int left = stack.back();
            stack.pop_back();
            const int period = right - left;
            const int extend_right = text[left] == text[right] ? forward.query(left, right) : 0;
            const int extend_left = left > 0 && text[left - 1] == text[right - 1]
                ? backward.query(length - left, length - right) : 0;
            if(extend_left + extend_right >= period){
                inspect(left - extend_left, right + extend_right, period);
            }
        }
        stack.push_back(right);
    }
}

template<class Inspect>
void inspect_runs(const std::string& text, const LcpQuery& forward,
                  const LcpQuery& backward, Inspect inspect){
    std::vector<int> stack;
    stack.reserve(text.size());
    inspect_lyndon_roots<false>(text, forward, backward, stack, inspect);
    inspect_lyndon_roots<true>(text, forward, backward, stack, inspect);
}

} // namespace maximum_consecutive_repetitions_internal

inline int maximum_consecutive_repetitions(const std::string& text){
    constexpr std::size_t maximum_length =
        (static_cast<std::size_t>(std::numeric_limits<int>::max()) + 3) / 2;
    if(text.size() > maximum_length)[[unlikely]]{
        throw std::length_error(
            "maximum_consecutive_repetitions input is too long"
        );
    }
    const int length = static_cast<int>(text.size());
    if(length == 0) return 0;

    const maximum_consecutive_repetitions_internal::LcpQuery forward(text);
    const std::string reversed(text.rbegin(), text.rend());
    const maximum_consecutive_repetitions_internal::LcpQuery backward(reversed);

    int answer = 1;
    maximum_consecutive_repetitions_internal::inspect_runs(text, forward, backward,
        [&](int left, int right, int period){
            answer = std::max(answer, (right - left) / period);
        });
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_STRING_SEQUENCE_MAXIMUM_CONSECUTIVE_REPETITIONS_HPP_INCLUDED
