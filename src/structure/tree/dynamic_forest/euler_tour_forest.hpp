#ifndef CPPLIB_SRC_STRUCTURE_TREE_DYNAMIC_FOREST_EULER_TOUR_FOREST_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_TREE_DYNAMIC_FOREST_EULER_TOUR_FOREST_HPP_INCLUDED

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

// Implicit-treap Euler tours. Only vertex tokens carry values; directed edge
// tokens make both sides of a cut contiguous in the cyclic Euler traversal.
template<class T>
class EulerTourForest{
    struct Node{
        int left = -1, right = -1, parent = -1, size = 1, count = 0;
        std::uint64_t priority = 0;
        T value{}, sum{}, lazy{};
    };
    int n;
    std::vector<Node> nodes;
    int first_free = -1;
    std::unordered_map<std::uint64_t, std::pair<int, int>> edges;
    std::uint64_t state = 0x6a09e667f3bcc909ULL;
    bool used_lazy_updates = false;
    std::uint64_t random(){
        std::uint64_t z = (state += 0x9e3779b97f4a7c15ULL);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        return z ^ (z >> 31);
    }
    int size_of(int v) const{ return v == -1 ? 0 : nodes[v].size; }
    int count_of(int v) const{ return v == -1 ? 0 : nodes[v].count; }
    T sum_of(int v) const{ return v == -1 ? T{} : nodes[v].sum; }
    void pull(int v){
        nodes[v].size = 1 + size_of(nodes[v].left) + size_of(nodes[v].right);
        nodes[v].count = (v < n) + count_of(nodes[v].left) + count_of(nodes[v].right);
        nodes[v].sum = nodes[v].value + sum_of(nodes[v].left) + sum_of(nodes[v].right);
    }
    void apply(int v, const T& x){
        if(v == -1) return;
        nodes[v].sum += x * T(nodes[v].count);
        if(v < n) nodes[v].value += x;
        nodes[v].lazy += x;
    }
    void push(int v){
        if(nodes[v].lazy == T{}) return;
        apply(nodes[v].left, nodes[v].lazy); apply(nodes[v].right, nodes[v].lazy);
        nodes[v].lazy = T{};
    }
    int merge(int a, int b){
        if(a == -1){ if(b != -1) nodes[b].parent = -1; return b; }
        if(b == -1){ nodes[a].parent = -1; return a; }
        if(nodes[a].priority < nodes[b].priority){
            push(a); int c = merge(nodes[a].right, b);
            nodes[a].right = c; nodes[c].parent = a; nodes[a].parent = -1; pull(a); return a;
        }
        push(b); int c = merge(a, nodes[b].left);
        nodes[b].left = c; nodes[c].parent = b; nodes[b].parent = -1; pull(b); return b;
    }
    std::pair<int, int> split(int v, int count){
        if(v == -1) return {-1, -1};
        nodes[v].parent = -1;
        if(count == 0) return {-1, v};
        if(count == nodes[v].size) return {v, -1};
        push(v);
        const int left_size = size_of(nodes[v].left);
        if(count <= left_size){
            auto [a, b] = split(nodes[v].left, count); nodes[v].left = b;
            if(b != -1) nodes[b].parent = v;
            pull(v); return {a, v};
        }
        auto [a, b] = split(nodes[v].right, count - left_size - 1); nodes[v].right = a;
        if(a != -1) nodes[a].parent = v;
        pull(v); return {v, b};
    }
    void push_to(int v){
        if(nodes[v].parent != -1) push_to(nodes[v].parent);
        push(v);
    }
    struct Split{
        int before, after, original_root;
    };
    Split extract(int v){
        push_to(v);
        int before = nodes[v].left;
        int after = nodes[v].right;
        // The side containing the cut changes at each ancestor and keeps its priority.
        int child = v;
        for(int parent = nodes[child].parent; parent != -1; parent = nodes[child].parent){
            const bool on_left = nodes[parent].left == child;
            int& side = on_left ? after : before;
            (on_left ? nodes[parent].left : nodes[parent].right) = side;
            if(side != -1) nodes[side].parent = parent;
            side = parent;
            pull(parent);
            child = parent;
        }
        if(before != -1) nodes[before].parent = -1;
        if(after != -1) nodes[after].parent = -1;
        return {before, after, child};
    }
    int root(int v) const{ while(nodes[v].parent != -1) v = nodes[v].parent; return v; }
    std::pair<int, int> locate(int v) const{
        int p = size_of(nodes[v].left);
        while(nodes[v].parent != -1){ int u = nodes[v].parent; if(nodes[u].right == v) p += 1 + size_of(nodes[u].left); v = u; }
        return {v, p};
    }
    int reroot(int root, int position){
        auto [a, b] = split(root, position);
        return merge(b, a);
    }
    T range_sum(int v, int left, int right){
        if(left == right) return T{};
        if(left == 0 && right == nodes[v].size) return nodes[v].sum;
        push(v);
        const auto& node = nodes[v];
        const int mid = size_of(node.left);
        T result{};
        if(left < mid) result += range_sum(node.left, left, std::min(right, mid));
        if(left <= mid && mid < right) result += node.value;
        if(mid + 1 < right) result += range_sum(node.right, std::max(0, left - mid - 1), right - mid - 1);
        return result;
    }
    void range_add(int v, int left, int right, const T& value){
        if(left == right) return;
        if(left == 0 && right == nodes[v].size){
            apply(v, value);
            return;
        }
        push(v);
        auto& node = nodes[v];
        const int mid = size_of(node.left);
        if(left < mid) range_add(node.left, left, std::min(right, mid), value);
        if(left <= mid && mid < right && v < n) node.value += value;
        if(mid + 1 < right) range_add(node.right, std::max(0, left - mid - 1), right - mid - 1, value);
        pull(v);
    }
    template<class Unsigned>
    int range_add_unpushed(int v, int left, int right, const T& value){
        if(left == right) return 0;
        auto& node = nodes[v];
        if(left == 0 && right == node.size){
            apply(v, value);
            return node.count;
        }
        const int middle = size_of(node.left);
        int count = 0;
        if(left < middle) count += range_add_unpushed<Unsigned>(node.left, left, std::min(right, middle), value);
        if(left <= middle && middle < right && v < n){
            node.value += value;
            ++count;
        }
        if(middle + 1 < right){
            count += range_add_unpushed<Unsigned>(node.right, std::max(0, left - middle - 1),
                right - middle - 1, value);
        }
        node.sum = static_cast<T>(static_cast<Unsigned>(node.sum)
            + static_cast<Unsigned>(value) * static_cast<Unsigned>(count));
        return count;
    }
    std::pair<int, int> subtree_edges(int v, int parent) const{
        check(v);
        check(parent);
        const auto it = edges.find(key(v, parent));
        if(it == edges.end()) throw std::invalid_argument("Euler tour subtree parent is not adjacent");
        auto [enter, exit] = it->second;
        if(parent > v) std::swap(enter, exit);
        return {enter, exit};
    }
    template<class Operation>
    void visit_subtree_ranges(int v, int parent, Operation operation){
        const auto [enter, exit] = subtree_edges(v, parent);
        const auto [tree, first] = locate(enter);
        const int last = locate(exit).second;
        // 親から入る辺と親に戻る辺の間が、巡回順で見た部分木になる。
        if(first < last) operation(tree, first + 1, last);
        else{
            operation(tree, first + 1, nodes[tree].size);
            operation(tree, 0, last);
        }
    }
    template<class U>
    struct Prefix{
        int root, position;
        U sum;
    };
    template<bool Lazy, class U>
    Prefix<U> prefix_before(int child) const{
        const auto& token = nodes[child];
        int position = size_of(token.left);
        U sum = static_cast<U>(sum_of(token.left));
        int count = 0;
        if constexpr(Lazy){
            count = count_of(token.left);
            sum += static_cast<U>(token.lazy) * static_cast<U>(count);
        }
        for(int parent = token.parent; parent != -1; parent = nodes[parent].parent){
            const auto& node = nodes[parent];
            const bool from_right = node.right == child;
            if(from_right){
                position += 1 + size_of(node.left);
                sum += static_cast<U>(sum_of(node.left)) + static_cast<U>(node.value);
                if constexpr(Lazy) count += count_of(node.left);
            }
            if constexpr(Lazy){
                sum += static_cast<U>(node.lazy) * static_cast<U>(count);
                count += from_right && parent < n;
            }
            child = parent;
        }
        return {child, position, sum};
    }
    template<bool Lazy, class U>
    T subtree_sum_from_prefixes(int enter, int exit) const{
        const auto first = prefix_before<Lazy, U>(enter);
        const auto last = prefix_before<Lazy, U>(exit);
        U sum = last.sum - first.sum;
        if(first.position > last.position) sum += static_cast<U>(nodes[first.root].sum);
        return static_cast<T>(sum);
    }
    int edge_node(){
        int v;
        if(first_free == -1){ v = static_cast<int>(nodes.size()); nodes.push_back({}); }
        else{ v = first_free; first_free = nodes[v].left; nodes[v] = Node{}; }
        nodes[v].priority = random(); return v;
    }
    void release(int v){
        nodes[v].left = first_free;
        first_free = v;
    }
    static std::uint64_t key(int u, int v){
        if(u > v) std::swap(u, v);
        return (static_cast<std::uint64_t>(u) << 32) | static_cast<unsigned>(v);
    }
    void check(int v) const{ if(v < 0 || v >= n) throw std::out_of_range("Euler tour vertex"); }
public:
    explicit EulerTourForest(const std::vector<T>& values): n(static_cast<int>(values.size())), nodes(values.size()){
        nodes.reserve(3 * values.size()); edges.reserve(values.size());
        for(int v = 0; v < n; ++v){ nodes[v].count = 1; nodes[v].value = nodes[v].sum = values[v]; nodes[v].priority = random(); }
    }
    int size() const{ return n; }
    bool connected(int u, int v) const{ check(u); check(v); return root(u) == root(v); }
    bool link(int u, int v){
        check(u); check(v);
        const auto [u_root, u_position] = locate(u);
        const auto [v_root, v_position] = locate(v);
        if(u_root == v_root) return false;
        auto edge = edges.try_emplace(key(u, v)).first;
        int a = reroot(u_root, u_position), b = reroot(v_root, v_position);
        int x = edge_node(), y = edge_node();
        merge(merge(merge(a, x), b), y);
        edge->second = u < v ? std::pair{x, y} : std::pair{y, x};
        return true;
    }
    bool cut(int u, int v){
        check(u); check(v); auto it = edges.find(key(u, v)); if(it == edges.end()) return false;
        auto [x, y] = it->second; edges.erase(it);
        const auto first = extract(x);
        const auto second = extract(y);
        if(second.original_root == first.before) merge(first.after, second.before);
        else merge(second.after, first.before);
        release(x); release(y); return true;
    }
    void vertex_add(int v, const T& x){
        check(v);
        nodes[v].value += x;
        // 遅延加算と独立に、各祖先の和を同じ量だけ増やせる。
        for(; v != -1; v = nodes[v].parent) nodes[v].sum += x;
    }
    T component_sum(int v) const{ check(v); return nodes[root(v)].sum; }
    void component_add(int v, const T& x){
        check(v);
        used_lazy_updates = true;
        apply(root(v), x);
    }
    T subtree_sum(int v, int parent){
        if constexpr(std::is_integral_v<T> && sizeof(T) >= sizeof(unsigned)){
            using Unsigned = std::make_unsigned_t<T>;
            const auto [enter, exit] = subtree_edges(v, parent);
            if(used_lazy_updates) return subtree_sum_from_prefixes<true, Unsigned>(enter, exit);
            return subtree_sum_from_prefixes<false, Unsigned>(enter, exit);
        }
        T answer{};
        visit_subtree_ranges(v, parent, [&](int tree, int left, int right){
            answer += range_sum(tree, left, right);
        });
        return answer;
    }
    void subtree_add(int v, int parent, const T& x){
        visit_subtree_ranges(v, parent, [&](int tree, int left, int right){
            used_lazy_updates = true;
            if constexpr(std::is_integral_v<T> && sizeof(T) >= sizeof(unsigned)){
                range_add_unpushed<std::make_unsigned_t<T>>(tree, left, right, x);
            }else range_add(tree, left, right, x);
        });
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_TREE_DYNAMIC_FOREST_EULER_TOUR_FOREST_HPP_INCLUDED
