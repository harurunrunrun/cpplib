#ifndef CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_STATIC_RANGE_MEX_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_STATIC_RANGE_MEX_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

class StaticRangeMex{
    struct Node{
        int left = -1;
        int right = -1;
        std::size_t minimum_last_plus_one = 0;
    };

    std::size_t size_ = 0;
    std::size_t universe_ = 1;
    std::vector<Node> nodes_;
    std::vector<int> roots_;
    std::vector<std::size_t> last_zero_plus_one_;

    int build(std::size_t left, std::size_t right){
        const int node = static_cast<int>(nodes_.size());
        nodes_.push_back(Node{});
        if(right - left > 1){
            const std::size_t middle = left + (right - left) / 2;
            const int left_child = build(left, middle);
            const int right_child = build(middle, right);
            nodes_[static_cast<std::size_t>(node)].left = left_child;
            nodes_[static_cast<std::size_t>(node)].right = right_child;
        }
        return node;
    }

    int set_last(
        int source,
        std::size_t left,
        std::size_t right,
        std::size_t position,
        std::size_t last_plus_one
    ){
        Node copy = nodes_[source];
        if(right - left == 1){
            copy.minimum_last_plus_one = last_plus_one;
        }else{
            const std::size_t middle = left + (right - left) / 2;
            if(position < middle){
                copy.left = set_last(copy.left, left, middle, position, last_plus_one);
            }else{
                copy.right = set_last(copy.right, middle, right, position, last_plus_one);
            }
            copy.minimum_last_plus_one = std::min(
                nodes_[copy.left].minimum_last_plus_one,
                nodes_[copy.right].minimum_last_plus_one
            );
        }
        nodes_.push_back(copy);
        return static_cast<int>(nodes_.size() - 1);
    }

public:
    explicit StaticRangeMex(const std::vector<std::int64_t>& values):
        size_(values.size()), universe_(values.size() + 1){
        // One full tree and at most one root-to-leaf path per update.
        nodes_.reserve(2 * universe_ - 1 + size_ * (std::bit_width(size_) + 1));
        roots_.reserve(size_ + 1);
        last_zero_plus_one_.reserve(size_ + 1);
        last_zero_plus_one_.push_back(0);
        roots_.push_back(build(0, universe_));
        for(std::size_t index = 0; index < size_; index++){
            int root = roots_.back();
            const std::int64_t value = values[index];
            if(value >= 0 && static_cast<std::uint64_t>(value) < universe_){
                root = set_last(
                    root,
                    0,
                    universe_,
                    static_cast<std::size_t>(value),
                    index + 1
                );
            }
            last_zero_plus_one_.push_back(value == 0 ? index + 1 : last_zero_plus_one_.back());
            roots_.push_back(root);
        }
    }

    std::size_t size() const noexcept{ return size_; }
    std::size_t node_count() const noexcept{ return nodes_.size(); }

    std::size_t range_mex(std::size_t left, std::size_t right) const{
        if(left > right || right > size_){
            throw std::out_of_range("StaticRangeMex::range_mex: invalid half-open range");
        }
        if(last_zero_plus_one_[right] <= left) return 0;
        int node = roots_[right];
        std::size_t low = 0, high = universe_;
        while(high - low > 1){
            const auto& current = nodes_[node];
            const std::size_t middle = low + (high - low) / 2;
            if(nodes_[current.left].minimum_last_plus_one <= left){
                node = current.left;
                high = middle;
            }else{
                node = current.right;
                low = middle;
            }
        }
        return low;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_RANGE_QUERY_VALUE_QUERY_STATIC_RANGE_MEX_HPP_INCLUDED
