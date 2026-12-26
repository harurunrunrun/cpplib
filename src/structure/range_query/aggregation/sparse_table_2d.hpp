#ifndef CPPLIB_SRC_STRUCTURE_RANGE_QUERY_AGGREGATION_SPARSE_TABLE_2D_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_RANGE_QUERY_AGGREGATION_SPARSE_TABLE_2D_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstddef>
#include <stdexcept>
#include <vector>
#include <utility>

template<class T, class Operation>
class SparseTable2D{
    int height_ = 0, width_ = 0, log_height_ = 0, log_width_ = 0;
    Operation operation_;
    std::vector<std::vector<T>> table_;

    int level(int kh, int kw) const{ return kh * log_width_ + kw; }

public:
    SparseTable2D() = default;
    SparseTable2D(const std::vector<std::vector<T>>& matrix, Operation operation = Operation{})
        : height_(static_cast<int>(matrix.size())),
          width_(height_ == 0 ? 0 : static_cast<int>(matrix.front().size())),
          operation_(std::move(operation)){
        for(const auto& row: matrix) if(static_cast<int>(row.size()) != width_)
            throw std::invalid_argument("SparseTable2D: ragged matrix");
        if(height_ == 0 || width_ == 0) return;
        log_height_ = static_cast<int>(std::bit_width(static_cast<unsigned int>(height_)));
        log_width_ = static_cast<int>(std::bit_width(static_cast<unsigned int>(width_)));
        table_.resize(log_height_ * log_width_);
        for(int kh = 0; kh < log_height_; ++kh){
            const int rows = height_ - (1 << kh) + 1;
            for(int kw = 0; kw < log_width_; ++kw){
                const std::size_t stride = width_ - (1 << kw) + 1;
                auto& current = table_[level(kh, kw)];
                if(static_cast<std::size_t>(rows) > current.max_size() / stride)
                    throw std::length_error("SparseTable2D: table too large");
                current = std::vector<T>(rows * stride);
                if(kh == 0 && kw == 0){
                    for(int y = 0; y < rows; ++y)
                        std::copy(matrix[y].begin(), matrix[y].end(), current.begin() + y * stride);
                }else if(kh == 0){
                    const int half = 1 << (kw - 1);
                    auto& previous = table_[level(0, kw - 1)];
                    for(int y = 0; y < rows; ++y){
                        const std::size_t start = y * (stride + half);
                        for(std::size_t x = 0; x < stride; ++x)
                            current[y * stride + x] = operation_(previous[start + x], previous[start + x + half]);
                    }
                }else{
                    auto& previous = table_[level(kh - 1, kw)];
                    const std::size_t offset = stride << (kh - 1);
                    for(std::size_t i = 0; i < current.size(); ++i)
                        current[i] = operation_(previous[i], previous[i + offset]);
                }
            }
        }
    }
    int height() const noexcept { return height_; }
    int width() const noexcept { return width_; }
    T prod(int top, int left, int bottom, int right) const {
        if(top < 0 || top >= bottom || bottom > height_ || left < 0 || left >= right || right > width_)
            throw std::out_of_range("SparseTable2D: invalid rectangle");
        const int kh = static_cast<int>(std::bit_width(static_cast<unsigned int>(bottom - top))) - 1;
        const int kw = static_cast<int>(std::bit_width(static_cast<unsigned int>(right - left))) - 1;
        const int y2 = bottom - (1 << kh), x2 = right - (1 << kw);
        const auto& values = table_[level(kh, kw)];
        const std::size_t stride = width_ - (1 << kw) + 1;
        const std::size_t a = top * stride, b = y2 * stride;
        return operation_(operation_(values[a + left], values[a + x2]),
                          operation_(values[b + left], values[b + x2]));
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_RANGE_QUERY_AGGREGATION_SPARSE_TABLE_2D_HPP_INCLUDED
