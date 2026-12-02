#ifndef CPPLIB_SRC_STRUCTURE_RANGE_QUERY_EXTREMA_STATIC_RANGE_MINIMUM_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_RANGE_QUERY_EXTREMA_STATIC_RANGE_MINIMUM_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <memory>
#include <optional>
#include <stdexcept>
#include <vector>

#include "../aggregation/sparse_table.hpp"
#include "../../array/static_or_vector.hpp"
#include "../../types/monoid/common_monoids.hpp"

template<class T, int MAX_SIZE = -1>
class StaticRangeMinimum{
    static_assert(MAX_SIZE == -1 || MAX_SIZE > 0);
    static constexpr MinMonoid<T> minimum_{};
    static constexpr int block_size = 64;
    static constexpr int short_levels = static_cast<int>(std::bit_width(
        static_cast<unsigned>(MAX_SIZE < 0 ? block_size : std::min(block_size, MAX_SIZE))));
    static constexpr int max_blocks = MAX_SIZE < 0 ? -1 : (MAX_SIZE - 1) / block_size + 1;
    using BlockTable = SparseTable<minimum_, max_blocks>;

    struct State{
        std::array<cpplib_detail::StaticOrVector<T, MAX_SIZE>, short_levels> short_ranges;
        cpplib_detail::StaticOrVector<T, MAX_SIZE> prefix_minima;
        cpplib_detail::StaticOrVector<T, MAX_SIZE> suffix_minima;
        std::optional<BlockTable> blocks;

        explicit State(const std::vector<T>& input){
            const int n = static_cast<int>(input.size());
            short_ranges[0].resize(n);
            std::copy(input.begin(), input.end(), short_ranges[0].begin());
            for(int level = 1; level < short_levels && (1 << level) <= n; ++level){
                const int length = 1 << level;
                const auto& previous = short_ranges[level - 1];
                auto& row = short_ranges[level];
                row.resize(n - length + 1);
                for(int left = 0; left <= n - length; ++left){
                    row[left] = minimum_.op(previous[left], previous[left + length / 2]);
                }
            }

            if(n <= block_size) return;
            prefix_minima.resize(n);
            suffix_minima.resize(n);
            std::vector<T> block_minima;
            block_minima.reserve((n - 1) / block_size + 1);
            for(int begin = 0; begin < n; ){
                const int length = std::min(block_size, n - begin);
                const int end = begin + length;
                T prefix = input[begin];
                for(int index = begin; index < end; ++index){
                    prefix = minimum_.op(prefix, input[index]);
                    prefix_minima[index] = prefix;
                }
                block_minima.push_back(prefix);
                T suffix = input[end - 1];
                for(int index = end; index > begin; ){
                    --index;
                    suffix = minimum_.op(input[index], suffix);
                    suffix_minima[index] = suffix;
                }
                begin += length;
            }
            blocks.emplace(block_minima);
        }
    };

    int n_;
    std::unique_ptr<State> state_;

public:
    explicit StaticRangeMinimum(const std::vector<T>& values)
        : n_(cpplib_detail::checked_int_size(values.size())){
        if(MAX_SIZE >= 0 && n_ > MAX_SIZE)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (constructor).");
        }
        state_ = std::make_unique<State>(values);
    }

    int size() const{ return n_; }

    T minimum(int left, int right) const{
        if(left < 0 || right < left || right > n_)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (prod).");
        }
        if(left == right) return minimum_.e();
        const int length = right - left;
        if(length <= block_size){
            const int level = static_cast<int>(std::bit_width(static_cast<unsigned>(length))) - 1;
            const auto& row = state_->short_ranges[level];
            return minimum_.op(row[left], row[right - (1 << level)]);
        }
        const int first = left / block_size;
        const int last = (right - 1) / block_size;

        T result = state_->suffix_minima[left];
        if(first + 1 < last){
            result = minimum_.op(result, state_->blocks->prod(first + 1, last));
        }
        return minimum_.op(result, state_->prefix_minima[right - 1]);
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_RANGE_QUERY_EXTREMA_STATIC_RANGE_MINIMUM_HPP_INCLUDED
