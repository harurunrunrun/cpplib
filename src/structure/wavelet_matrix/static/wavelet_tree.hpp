#ifndef CPPLIB_SRC_STRUCTURE_WAVELET_MATRIX_STATIC_WAVELET_TREE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_WAVELET_MATRIX_STATIC_WAVELET_TREE_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstddef>
#include <stdexcept>
#include <vector>

template<class T>
class WaveletTree{
    struct Node{
        std::size_t offset;
        int right;
        T pivot;  // Minimum of the right subtree, or the value at a leaf.
    };
    int n_ = 0;
    std::vector<Node> nodes_;
    std::vector<int> left_prefix_;
    std::vector<T> values_;

    void build(int* indices, int* scratch, int size, int lower, int upper){
        const int middle = lower + (upper - lower) / 2;
        const std::size_t id = nodes_.size();
        const std::size_t offset = left_prefix_.size();
        nodes_.push_back({offset, -1, values_[middle]});
        if(upper - lower == 1) return;

        left_prefix_.resize(offset + size + 1);
        int* prefix = left_prefix_.data() + offset;
        for(int i = 0; i < size; ++i){
            prefix[i + 1] = prefix[i] + (indices[i] < middle);
        }
        // Stable partition. Each child reuses its own slice of the input as scratch.
        const int left = prefix[size];
        for(int i = 0; i < size; ++i){
            const int before = prefix[i];
            const int dest = indices[i] < middle ? before : left + (i - before);
            scratch[dest] = indices[i];
        }
        // Every compressed rank occurs, so both children exist and the left is id + 1.
        build(scratch, indices, left, lower, middle);
        nodes_[id].right = static_cast<int>(nodes_.size());
        build(scratch + left, indices + left, size - left, middle, upper);
    }

public:
    WaveletTree() = default;
    explicit WaveletTree(const std::vector<T>& sequence): n_(static_cast<int>(sequence.size())), values_(sequence){
        std::sort(values_.begin(), values_.end());
        values_.erase(std::unique(values_.begin(), values_.end()), values_.end());
        if(n_ == 0) return;
        const std::size_t distinct = values_.size();
        nodes_.reserve(2 * distinct - 1);
        if(distinct == 1){
            nodes_.push_back({0, -1, values_.front()});
            return;
        }
        std::vector<int> indices;
        indices.reserve(n_);
        for(const T& value: sequence)
            indices.push_back(static_cast<int>(std::lower_bound(values_.begin(), values_.end(), value) - values_.begin()));
        left_prefix_.reserve(sequence.size() * std::bit_width(distinct - 1) + distinct - 1);
        std::vector<int> scratch(n_);
        build(indices.data(), scratch.data(), n_, 0, static_cast<int>(distinct));
    }
    int size() const noexcept { return n_; }
    int count_less(int left, int right, const T& value) const {
        check_range(left, right);
        if(left == right || !(values_.front() < value)) return 0;
        if(values_.back() < value) return right - left;
        int node = 0, result = 0;
        while(left != right && nodes_[node].right != -1){
            const auto& current = nodes_[node];
            const int ll = left_prefix_[current.offset + left];
            const int lr = left_prefix_[current.offset + right];
            if(current.pivot < value){
                result += lr - ll;
                node = current.right;
                left -= ll;
                right -= lr;
            }else{
                ++node;
                left = ll;
                right = lr;
            }
        }
        if(left != right && nodes_[node].pivot < value) result += right - left;
        return result;
    }
    int count(int left, int right, const T& lower, const T& upper) const {
        check_range(left, right);
        return count_less(left, right, upper) - count_less(left, right, lower);
    }
    T kth_smallest(int left, int right, int k) const {
        check_range(left, right);
        if(k < 0 || k >= right - left) throw std::out_of_range("WaveletTree: invalid rank");
        int node = 0;
        while(nodes_[node].right != -1){
            const int* prefix = left_prefix_.data() + nodes_[node].offset;
            const int ll = prefix[left], lr = prefix[right];
            const int count_left = lr - ll;
            if(k < count_left){ ++node; left = ll; right = lr; }
            else { k -= count_left; node = nodes_[node].right; left -= ll; right -= lr; }
        }
        return nodes_[node].pivot;
    }
private:
    void check_range(int left, int right) const {
        if(left < 0 || left > right || right > n_) throw std::out_of_range("WaveletTree: invalid range");
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_WAVELET_MATRIX_STATIC_WAVELET_TREE_HPP_INCLUDED
