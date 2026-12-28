#ifndef CPPLIB_SRC_STRUCTURE_CONVEX_HULL_TRICK_LI_CHAO_SEGMENT_LI_CHAO_TREE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_CONVEX_HULL_TRICK_LI_CHAO_SEGMENT_LI_CHAO_TREE_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

class SegmentLiChaoTree{
public:
    struct Line{
        long long slope;
        long long intercept;

        __int128_t eval128(long long x) const{
            return static_cast<__int128_t>(slope) * x + intercept;
        }

        long long eval(long long x) const{
            const __int128_t value = eval128(x);
            if(value < static_cast<__int128_t>(std::numeric_limits<long long>::min()) ||
               static_cast<__int128_t>(std::numeric_limits<long long>::max()) < value)[[unlikely]]{
                throw std::overflow_error("SegmentLiChaoTree::Line::eval overflow");
            }
            return static_cast<long long>(value);
        }
    };

private:
    std::vector<long long> xs_;
    std::vector<Line> lines_;
    std::vector<unsigned char> occupied_;
    bool has_line_ = false;

    static bool less_at(const Line& left, const Line& right, long long x){
        long long slope_difference;
        if(!__builtin_sub_overflow(left.slope, right.slope, &slope_difference)){
            return static_cast<__int128_t>(slope_difference) * x + left.intercept < right.intercept;
        }
        return left.eval128(x) < right.eval128(x);
    }

    static std::size_t right_child(std::size_t node, int left, int middle){
        return node + 2 * static_cast<std::size_t>(middle - left);
    }

    void add_line_impl(std::size_t node, int left, int right, Line line){
        while(occupied_[node]){
            auto& current = lines_[node];
            if(line.slope == current.slope){
                if(line.intercept < current.intercept) current = line;
                return;
            }
            const int middle = left + (right - left) / 2;
            if(less_at(line, current, xs_[middle])) std::swap(line, current);
            if(right - left == 1) return;
            // The line losing at the midpoint can improve only towards one end.
            if(line.slope > current.slope){
                if(!less_at(line, current, xs_[left])) return;
                ++node;
                right = middle;
            }else{
                if(!less_at(line, current, xs_[right - 1])) return;
                node = right_child(node, left, middle);
                left = middle;
            }
        }
        lines_[node] = line;
        occupied_[node] = 1;
    }

    void add_segment_impl(
        std::size_t node,
        int left,
        int right,
        int query_left,
        int query_right,
        const Line& line
    ){
        if(query_left <= left && right <= query_right){
            add_line_impl(node, left, right, line);
            return;
        }
        const int middle = left + (right - left) / 2;
        if(query_left < middle) add_segment_impl(node + 1, left, middle, query_left, query_right, line);
        if(middle < query_right){
            add_segment_impl(right_child(node, left, middle), middle, right, query_left, query_right, line);
        }
    }

    [[noreturn]] static void throw_unregistered(){
        throw std::runtime_error(
            "library assertion fault: unregistered coordinate (SegmentLiChaoTree)."
        );
    }

public:
    explicit SegmentLiChaoTree(std::vector<long long> query_coordinates):
        xs_(std::move(query_coordinates)){
        std::sort(xs_.begin(), xs_.end());
        xs_.erase(std::unique(xs_.begin(), xs_.end()), xs_.end());
        lines_.resize(xs_.empty() ? 0 : 2 * xs_.size() - 1);
        occupied_.resize(lines_.size());
    }

    int size() const noexcept{ return static_cast<int>(xs_.size()); }
    bool empty() const noexcept{ return !has_line_; }
    const std::vector<long long>& coordinates() const noexcept{ return xs_; }

    void add_line(long long slope, long long intercept){
        add_line(Line{slope, intercept});
    }

    void add_line(Line line){
        if(xs_.empty()) return;
        add_line_impl(0, 0, size(), line);
        has_line_ = true;
    }

    void add_segment(
        long long left,
        long long right,
        long long slope,
        long long intercept
    ){
        add_segment(left, right, Line{slope, intercept});
    }

    void add_segment(long long left, long long right, Line line){
        if(right < left)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (SegmentLiChaoTree::add_segment)."
            );
        }
        if(left == right || xs_.empty()) return;
        const int query_left = static_cast<int>(
            std::lower_bound(xs_.begin(), xs_.end(), left) - xs_.begin()
        );
        const int query_right = static_cast<int>(
            std::lower_bound(xs_.begin() + query_left, xs_.end(), right) - xs_.begin()
        );
        if(query_left == query_right) return;
        add_segment_impl(0, 0, size(), query_left, query_right, line);
        has_line_ = true;
    }

    std::optional<long long> query(long long x) const{
        if(!has_line_ || xs_.empty()){
            if(!std::binary_search(xs_.begin(), xs_.end(), x)) throw_unregistered();
            return std::nullopt;
        }
        // Locate the coordinate while descending the tree and check it at the leaf.
        std::size_t node = 0;
        int left = 0;
        int right = size();
        // A product of two long longs plus a long long fits below this value.
        constexpr auto no_answer = std::numeric_limits<__int128_t>::max();
        auto answer = no_answer;
        while(true){
            if(occupied_[node]) answer = std::min(answer, lines_[node].eval128(x));
            if(right - left == 1) break;
            const int middle = left + (right - left) / 2;
            if(x < xs_[middle]){
                ++node;
                right = middle;
            }else{
                node = right_child(node, left, middle);
                left = middle;
            }
        }
        if(xs_[left] != x)[[unlikely]] throw_unregistered();
        if(answer == no_answer) return std::nullopt;
        if(answer < static_cast<__int128_t>(std::numeric_limits<long long>::min()) ||
           static_cast<__int128_t>(std::numeric_limits<long long>::max()) < answer)[[unlikely]]{
            throw std::overflow_error("SegmentLiChaoTree::query overflow");
        }
        return static_cast<long long>(answer);
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_CONVEX_HULL_TRICK_LI_CHAO_SEGMENT_LI_CHAO_TREE_HPP_INCLUDED
