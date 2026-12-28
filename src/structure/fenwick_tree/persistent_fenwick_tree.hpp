#ifndef CPPLIB_SRC_STRUCTURE_FENWICK_TREE_PERSISTENT_FENWICK_TREE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_FENWICK_TREE_PERSISTENT_FENWICK_TREE_HPP_INCLUDED

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

template<class T>
class PersistentFenwickTree{
    // 1 点しか更新されていない部分木は、left を single、right を点の位置とする。
    static constexpr int single = -2;
    struct Node{
        T value{};
        int left = -1;
        int right = -1;
    };

    int n_ = 0;
    std::vector<Node> nodes_;
    std::vector<int> roots_{-1};

public:
    explicit PersistentFenwickTree(int n): n_(n) {
        if(n < 0){
            throw std::invalid_argument(
                "PersistentFenwickTree: negative size"
            );
        }
        if(n == std::numeric_limits<int>::max()){
            throw std::length_error(
                "PersistentFenwickTree: size is too large"
            );
        }
    }

    int size() const noexcept { return n_; }

    int version_count() const noexcept {
        return static_cast<int>(roots_.size());
    }

    int add(int base_version, int position, const T& delta){
        check_version(base_version);
        if(position < 0 || position >= n_){
            throw std::out_of_range(
                "PersistentFenwickTree: invalid position"
            );
        }
        int previous = roots_[static_cast<std::size_t>(base_version)];
        const int root = static_cast<int>(nodes_.size());
        int left = 0, right = n_;
        while(true){
            Node current = previous == -1 ? Node{} : nodes_[static_cast<std::size_t>(previous)];
            current.value = current.value + delta;
            if(previous == -1 || (current.left == single && current.right == position)){
                current.left = single;
                current.right = position;
                nodes_.push_back(std::move(current));
                break;
            }
            const int middle = left + (right - left) / 2;
            if(current.left == single){
                // 異なる点が初めて入ったときだけ分割し、元の 1 点をそのまま参照する。
                const int old_position = current.right;
                current.left = old_position < middle ? previous : -1;
                current.right = old_position < middle ? -1 : previous;
            }
            // 今回の経路は根から順に連続して追加する。
            const int child = static_cast<int>(nodes_.size()) + 1;
            if(position < middle){
                previous = current.left;
                current.left = child;
                right = middle;
            }else{
                previous = current.right;
                current.right = child;
                left = middle;
            }
            nodes_.push_back(std::move(current));
        }
        roots_.push_back(root);
        return static_cast<int>(roots_.size()) - 1;
    }

    int add(int position, const T& delta){
        return add(version_count() - 1, position, delta);
    }

    T prefix_sum(int version, int right) const {
        check_version(version);
        if(right < 0 || right > n_){
            throw std::out_of_range(
                "PersistentFenwickTree: invalid range"
            );
        }
        T result{};
        if(right == 0) return result;
        int node = roots_[static_cast<std::size_t>(version)];
        int begin = 0, end = n_;
        while(node != -1) advance<false>(node, begin, end, right, result);
        return result;
    }

    T sum(int version, int left, int right) const {
        if(left < 0 || left > right || right > n_){
            throw std::out_of_range(
                "PersistentFenwickTree: invalid range"
            );
        }
        if constexpr(std::is_integral_v<T> && !std::is_same_v<T, bool>){
            check_version(version);
            const int root = roots_[static_cast<std::size_t>(version)];
            if(left == right || root == -1) return T{};
            if(left == 0 && right == n_) return nodes_[static_cast<std::size_t>(root)].value;
            return range_sum<std::make_unsigned_t<T>>(root, left, right);
        }
        return prefix_sum(version, right) - prefix_sum(version, left);
    }

private:
    // 両端が同じ子に入る間は共通の接頭辞を読まない。
    // 途中の部分和が符号付きの範囲を超え得るため、符号なしで集計する。
    template<class U>
    T range_sum(int node, int left, int right) const {
        int begin = 0, end = n_;
        while(node != -1){
            const Node& current = nodes_[static_cast<std::size_t>(node)];
            if(current.left == single){
                return left <= current.right && current.right < right ? current.value : T{};
            }
            const int middle = begin + (end - begin) / 2;
            if(right <= middle){
                node = current.left;
                end = middle;
            }else if(left >= middle){
                node = current.right;
                begin = middle;
            }else{
                int left_node = current.left, right_node = current.right;
                int left_end = middle, right_begin = middle;
                U result{};
                // 左右の経路を交互に進める。
                while(left_node != -1 || right_node != -1){
                    if(left_node != -1){
                        advance<true>(left_node, begin, left_end, left, result);
                    }
                    if(right_node != -1){
                        advance<false>(right_node, right_begin, end, right, result);
                    }
                }
                return static_cast<T>(result);
            }
        }
        return T{};
    }

    // [begin, end) のうち、Suffix なら [boundary, end)、
    // そうでなければ [begin, boundary) の集計を 1 段進める。
    template<bool Suffix, class U>
    void advance(int& node, int& begin, int& end, int boundary, U& result) const {
        const Node& current = nodes_[static_cast<std::size_t>(node)];
        if(boundary == (Suffix ? begin : end)){
            result += current.value;
            node = -1;
            return;
        }
        if(current.left == single){
            if(Suffix ? boundary <= current.right : current.right < boundary) result += current.value;
            node = -1;
            return;
        }
        const int middle = begin + (end - begin) / 2;
        if(Suffix ? boundary < middle : boundary <= middle){
            if constexpr(Suffix){
                if(current.right != -1) result += nodes_[static_cast<std::size_t>(current.right)].value;
            }
            node = current.left;
            end = middle;
        }else{
            if constexpr(!Suffix){
                if(current.left != -1) result += nodes_[static_cast<std::size_t>(current.left)].value;
            }
            node = current.right;
            begin = middle;
        }
    }

    void check_version(int version) const {
        if(version < 0 || version >= version_count()){
            throw std::out_of_range(
                "PersistentFenwickTree: invalid version"
            );
        }
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_FENWICK_TREE_PERSISTENT_FENWICK_TREE_HPP_INCLUDED
