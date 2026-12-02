#ifndef CPPLIB_SRC_STRUCTURE_RANGE_QUERY_EXTREMA_PLUS_MINUS_ONE_RMQ_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_RANGE_QUERY_EXTREMA_PLUS_MINUS_ONE_RMQ_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

class PlusMinusOneRMQ{
    int n_ = 0, block_size_ = 1, block_bits_ = 0;
    std::vector<int> values_;
    std::vector<std::vector<int>> sparse_;
    std::vector<std::size_t> block_lookup_offset_;
    std::vector<unsigned char> lookup_;

    int better(int a, int b) const {
        return values_[a] <= values_[b] ? a : b;
    }
    int within(int block, int left, int right) const {
        return (block << block_bits_) +
            lookup_[block_lookup_offset_[block] + left * block_size_ + right - 1];
    }

public:
    PlusMinusOneRMQ() = default;
    explicit PlusMinusOneRMQ(std::vector<int> values): n_(static_cast<int>(values.size())), values_(std::move(values)){
        if(n_ == 0) return;
        const int ideal = std::max(1, (static_cast<int>(std::bit_width(static_cast<unsigned>(n_))) - 1) / 2);
        block_size_ = static_cast<int>(std::bit_floor(static_cast<unsigned>(ideal)));
        block_bits_ = std::countr_zero(static_cast<unsigned>(block_size_));
        const int blocks = ((n_ - 1) >> block_bits_) + 1;
        block_lookup_offset_.assign(blocks, 0);
        for(int i = 1; i < n_; ++i){
            const long long difference = static_cast<long long>(values_[i]) - values_[i - 1];
            if(difference != 1 && difference != -1){
                throw std::invalid_argument("PlusMinusOneRMQ: adjacent difference is not one");
            }
        }

        const std::size_t pattern_count = std::size_t{1} << (block_size_ - 1);
        const int table_size = block_size_ * block_size_;
        lookup_.resize(pattern_count * table_size);
        std::vector<int> heights(block_size_);
        for(std::size_t pattern = 0; pattern < pattern_count; ++pattern){
            for(int i = 1; i < block_size_; ++i){
                heights[i] = heights[i - 1] + ((pattern >> (i - 1)) & 1 ? 1 : -1);
            }
            for(int left = 0; left < block_size_; ++left){
                int best = left;
                for(int right = left; right < block_size_; ++right){
                    if(heights[right] < heights[best]) best = right;
                    lookup_[pattern * table_size + left * block_size_ + right] =
                        static_cast<unsigned char>(best);
                }
            }
        }

        const int levels = static_cast<int>(std::bit_width(static_cast<unsigned>(blocks)));
        sparse_.resize(levels);
        sparse_[0].resize(blocks);
        for(int block = 0; block < blocks; ++block){
            const int begin = block * block_size_;
            const int length = std::min(block_size_, n_ - begin);
            std::size_t pattern = 0;
            for(int i = 1; i < length; ++i){
                pattern |= static_cast<std::size_t>(values_[begin + i] > values_[begin + i - 1]) << (i - 1);
            }
            block_lookup_offset_[block] = pattern * table_size;
            sparse_[0][block] = within(block, 0, length);
        }
        for(int k = 1; k < levels; ++k){
            sparse_[k].resize(blocks - (1 << k) + 1);
            for(std::size_t i = 0; i < sparse_[k].size(); ++i){
                sparse_[k][i] = better(sparse_[k - 1][i], sparse_[k - 1][i + (1 << (k - 1))]);
            }
        }
    }
    int size() const noexcept { return n_; }
    int argmin(int left, int right) const {
        if(left < 0 || left >= right || right > n_) throw std::out_of_range("PlusMinusOneRMQ: invalid range");
        const int first = left >> block_bits_, last = (right - 1) >> block_bits_;
        const int left_offset = left & (block_size_ - 1);
        const int right_length = ((right - 1) & (block_size_ - 1)) + 1;
        if(first == last) return within(first, left_offset, right_length);
        int answer = within(first, left_offset, block_size_);
        if(first + 1 < last){
            const int count = last - first - 1;
            const int k = static_cast<int>(std::bit_width(static_cast<unsigned int>(count))) - 1;
            answer = better(answer, better(sparse_[k][first + 1], sparse_[k][last - (1 << k)]));
        }
        return better(answer, within(last, 0, right_length));
    }
    int minimum(int left, int right) const { return values_[argmin(left, right)]; }
};

#endif  // CPPLIB_SRC_STRUCTURE_RANGE_QUERY_EXTREMA_PLUS_MINUS_ONE_RMQ_HPP_INCLUDED
