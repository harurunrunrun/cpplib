#ifndef CPPLIB_SRC_STRUCTURE_BBST_SEQUENCE_SORTABLE_MONOID_SEQUENCE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_BBST_SEQUENCE_SORTABLE_MONOID_SEQUENCE_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <iterator>
#include <set>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

// Distinct integer keys, arbitrary associative aggregates. Each sorted run
// uses a compressed binary trie whose internal nodes have two children.
template<auto Monoid>
class SortableMonoidSequence{
public:
    using S = typename std::remove_cvref_t<decltype(Monoid)>::S;

private:
    struct Node{ int left, right, size, first, last; S forward, backward; };
    int n, key_limit, base = 1;
    std::vector<Node> nodes;
    int first_free = -1;
    std::vector<int> roots, changed;
    std::vector<bool> reversed;
    std::set<int> starts;
    std::vector<S> segment;

    int allocate(Node node){
        if(first_free == -1){
            nodes.push_back(std::move(node));
            return static_cast<int>(nodes.size()) - 1;
        }
        const int index = first_free;
        first_free = nodes[index].left;
        nodes[index] = std::move(node);
        return index;
    }
    void release(int index){
        nodes[index].left = first_free;
        first_free = index;
    }
    static Node singleton(int key, const S& value){
        return {-1, -1, 1, key, key, value, value};
    }
    Node combine(int left, int right) const{
        const auto& a = nodes[left];
        const auto& b = nodes[right];
        return {left, right, a.size + b.size, a.first, b.last,
                Monoid.op(a.forward, b.forward), Monoid.op(b.backward, a.backward)};
    }
    static int level(int first, int last){
        return std::bit_width(static_cast<unsigned>(first ^ last));
    }
    const S& aggregate(int v, bool reverse) const{
        return reverse ? nodes[v].backward : nodes[v].forward;
    }
    std::pair<int, int> split(int v, int k){
        if(k == 0) return {-1, v};
        if(k == nodes[v].size) return {v, -1};
        const int left = nodes[v].left, right = nodes[v].right;
        const int left_size = nodes[left].size;
        if(k == left_size){
            release(v);
            return {left, right};
        }
        if(k < left_size){
            const auto [front, remaining] = split(left, k);
            nodes[v] = combine(remaining, right);
            return {front, v};
        }
        const auto [remaining, back] = split(right, k - left_size);
        nodes[v] = combine(left, remaining);
        return {v, back};
    }
    int unite(int a, int b){
        int a_level = level(nodes[a].first, nodes[a].last);
        int b_level = level(nodes[b].first, nodes[b].last);
        if(a_level < b_level){
            std::swap(a, b);
            std::swap(a_level, b_level);
        }
        if(level(nodes[a].first, nodes[b].first) > a_level){
            return allocate(nodes[a].first < nodes[b].first ? combine(a, b) : combine(b, a));
        }
        if(a_level == 0) throw std::invalid_argument("duplicate sortable sequence key");
        int left = nodes[a].left, right = nodes[a].right;
        if(a_level == b_level){
            const int other_left = nodes[b].left, other_right = nodes[b].right;
            release(b);
            left = unite(left, other_left);
            right = unite(right, other_right);
        }else if((nodes[b].first >> (a_level - 1)) & 1){
            right = unite(right, b);
        }else left = unite(left, b);
        nodes[a] = combine(left, right);
        return a;
    }

    S rank_product(int v, int l, int r, bool reverse) const{
        const auto& node = nodes[v];
        if(l == 0 && r == node.size) return aggregate(v, reverse);
        const int left_size = nodes[node.left].size;
        if(r <= left_size) return rank_product(node.left, l, r, reverse);
        if(l >= left_size) return rank_product(node.right, l - left_size, r - left_size, reverse);
        const S left = rank_product(node.left, l, left_size, reverse);
        const S right = rank_product(node.right, 0, r - left_size, reverse);
        return reverse ? Monoid.op(right, left) : Monoid.op(left, right);
    }
    S run_product(int start, int l, int r) const{
        const int v = roots[start];
        if(reversed[start]) return rank_product(v, nodes[v].size - r, nodes[v].size - l, true);
        return rank_product(v, l, r, false);
    }
    int count_less(int v, int key) const{
        const auto& node = nodes[v];
        if(key <= node.first) return 0;
        if(node.last < key) return node.size;
        const auto& left = nodes[node.left];
        if(left.last < key) return left.size + count_less(node.right, key);
        return count_less(node.left, key);
    }

    void segment_set(int p, const S& value){
        segment[p += base] = value;
        while((p >>= 1) != 0) segment[p] = Monoid.op(segment[2 * p], segment[2 * p + 1]);
    }
    S segment_product(int l, int r) const{
        S left = Monoid.e(), right = Monoid.e();
        for(l += base, r += base; l < r; l >>= 1, r >>= 1){
            if(l & 1) left = Monoid.op(left, segment[l++]);
            if(r & 1) right = Monoid.op(segment[--r], right);
        }
        return Monoid.op(left, right);
    }
    void refresh_changed(){
        // 更新された葉を順にたどり、同じ親の再計算は一度で済ませる。
        while(changed.front() != 1){
            int count = 0, previous = -1;
            for(int p: changed){
                p >>= 1;
                if(p == previous) continue;
                segment[p] = Monoid.op(segment[2 * p], segment[2 * p + 1]);
                changed[count++] = previous = p;
            }
            changed.resize(count);
        }
    }
    void split_at(int p){
        const auto it = starts.lower_bound(p);
        if(*it == p) return;
        const int end = *it, begin = *std::prev(it);
        starts.insert(it, p);
        const bool reverse = reversed[begin];
        auto [a, b] = split(roots[begin], reverse ? end - p : p - begin);
        if(reverse) std::swap(a, b);
        roots[begin] = a;
        roots[p] = b;
        reversed[p] = reverse;
        segment_set(begin, aggregate(a, reverse));
        segment_set(p, aggregate(b, reverse));
    }
    void check(int l, int r) const{
        if(l < 0 || l > r || r > n) throw std::out_of_range("sortable sequence interval");
    }

public:
    SortableMonoidSequence(int limit, const std::vector<int>& keys, const std::vector<S>& values):
        n(static_cast<int>(keys.size())), key_limit(limit), roots(n, -1), reversed(n){
        if(limit <= 0 || keys.size() != values.size()) throw std::invalid_argument("sortable sequence size");
        nodes.reserve(2 * keys.size());
        changed.reserve(keys.size());
        while(base < n) base <<= 1;
        segment.assign(2 * base, Monoid.e());
        for(int i = 0; i < n; ++i){
            if(keys[i] < 0 || keys[i] >= limit) throw std::out_of_range("sortable sequence key");
            roots[i] = allocate(singleton(keys[i], values[i]));
            starts.insert(starts.end(), i);
            segment[base + i] = values[i];
        }
        starts.insert(starts.end(), n);
        for(int p = base - 1; p; --p) segment[p] = Monoid.op(segment[2 * p], segment[2 * p + 1]);
    }
    int size() const{ return n; }

    void set(int position, int key, const S& value){
        if(position < 0 || position >= n || key < 0 || key >= key_limit){
            throw std::out_of_range("sortable sequence point");
        }
        split_at(position);
        split_at(position + 1);
        nodes[roots[position]] = singleton(key, value);
        reversed[position] = false;
        segment_set(position, value);
    }
    void sort(int l, int r, bool descending = false){
        check(l, r);
        if(l == r) return;
        split_at(l);
        split_at(r);
        changed.clear();
        changed.push_back(base + l);
        auto it = std::next(starts.find(l));
        while(*it < r){
            const int p = *it;
            roots[l] = unite(roots[l], roots[p]);
            roots[p] = -1;
            segment[base + p] = Monoid.e();
            changed.push_back(base + p);
            it = starts.erase(it);
        }
        reversed[l] = descending;
        segment[base + l] = aggregate(roots[l], descending);
        refresh_changed();
    }
    S prod(int l, int r){
        check(l, r);
        if(l == r) return Monoid.e();
        const auto first = std::prev(starts.upper_bound(l));
        const auto last = std::prev(starts.upper_bound(r - 1));
        if(first == last) return run_product(*first, l - *first, r - *first);
        const int end = *std::next(first);
        const S left = run_product(*first, l - *first, end - *first);
        const S middle = segment_product(end, *last);
        const S right = run_product(*last, 0, r - *last);
        return Monoid.op(Monoid.op(left, middle), right);
    }
    S prod_key_range(int l, int r, int key_lower, int key_upper){
        check(l, r);
        if(key_lower < 0 || key_lower > key_upper || key_upper > key_limit){
            throw std::out_of_range("sortable sequence key interval");
        }
        if(l == r || key_lower == key_upper) return Monoid.e();
        S answer = Monoid.e();
        for(auto it = std::prev(starts.upper_bound(l)); *it < r; ++it){
            const int start = *it, v = roots[start], size = nodes[v].size;
            int lower = count_less(v, key_lower), upper = count_less(v, key_upper);
            if(reversed[start]){
                std::tie(lower, upper) = std::pair{size - upper, size - lower};
            }
            lower = std::max(lower, l - start);
            upper = std::min(upper, r - start);
            if(lower < upper) answer = Monoid.op(answer, run_product(start, lower, upper));
        }
        return answer;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_BBST_SEQUENCE_SORTABLE_MONOID_SEQUENCE_HPP_INCLUDED
