#ifndef CPPLIB_SRC_ALGORITHM_TREE_CONSTRUCTION_PERMUTATION_INTERVAL_TREE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_TREE_CONSTRUCTION_PERMUTATION_INTERVAL_TREE_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <vector>

class PermutationIntervalTree{
public:
    struct Node{
        int left, right, minimum, maximum;
        bool linear = true;
        std::vector<int> children;
    };
private:
    std::vector<Node> nodes_;
    int root_ = -1;
    std::vector<int> leaf;
    std::vector<int> parent, path_head, path_position, path_order;
    struct RangeAddMax{
        int n;
        std::vector<int> value, lazy;
        explicit RangeAddMax(int size): n(size),
            value(4 * static_cast<std::size_t>(size)), lazy(value.size()){
            initialize(1, 0, n);
        }
        void initialize(int v, int l, int r){
            value[v] = n - 1 - l;
            if(r - l == 1) return;
            const int m = l + (r - l) / 2;
            initialize(2*v, l, m);
            initialize(2*v+1, m, r);
        }
        void add(int v, int l, int r, int ql, int qr, int x){
            if(ql <= l && r <= qr){ value[v] += x; lazy[v] += x; return; }
            const int m = l + (r - l) / 2;
            if(ql < m) add(2*v, l, m, ql, qr, x);
            if(m < qr) add(2*v+1, m, r, ql, qr, x);
            value[v] = lazy[v] + std::max(value[2*v], value[2*v+1]);
        }
        int prefix_max(int v, int l, int r, int end) const{
            if(r <= end) return value[v];
            const int m = l + (r - l) / 2;
            if(end <= m) return lazy[v] + prefix_max(2*v, l, m, end);
            return lazy[v] + std::max(value[2*v], prefix_max(2*v+1, m, r, end));
        }
        void add(int l, int r, int x){ if(l < r) add(1, 0, n, l, r, x); }
        int prefix_max(int r) const{ return prefix_max(1, 0, n, r); }
    };
    static bool adjacent(const Node& a, const Node& b){ return a.maximum == b.minimum || b.maximum == a.minimum; }
    void absorb(int v, int child){
        nodes_[v].left = std::min(nodes_[v].left, nodes_[child].left);
        nodes_[v].right = std::max(nodes_[v].right, nodes_[child].right);
        nodes_[v].minimum = std::min(nodes_[v].minimum, nodes_[child].minimum);
        nodes_[v].maximum = std::max(nodes_[v].maximum, nodes_[child].maximum);
        nodes_[v].children.push_back(child);
    }
    int make_leaf(int index, int value){
        const int vertex = static_cast<int>(nodes_.size());
        leaf[index] = vertex;
        nodes_.push_back({index, index + 1, value, value + 1, true, {}});
        return vertex;
    }
    void build_paths(){
        if(nodes_[root_].children.size() == leaf.size()) return;
        parent.assign(nodes_.size(), -1);
        path_head.resize(nodes_.size());
        path_position.resize(nodes_.size());
        path_order.reserve(nodes_.size());
        std::vector<int> pending{root_};
        pending.reserve(leaf.size());
        while(!pending.empty()){
            const int head = pending.back();
            pending.pop_back();
            for(int v = head; v != -1;){
                path_head[v] = head;
                path_position[v] = static_cast<int>(path_order.size());
                path_order.push_back(v);
                int heavy = -1, largest = 0;
                for(int child: nodes_[v].children){
                    parent[child] = v;
                    const int width = nodes_[child].right - nodes_[child].left;
                    if(width > largest){
                        if(heavy != -1) pending.push_back(heavy);
                        largest = width;
                        heavy = child;
                    }else{
                        pending.push_back(child);
                    }
                }
                v = heavy;
            }
        }
    }
public:
    explicit PermutationIntervalTree(const std::vector<int>& permutation){
        const int n = static_cast<int>(permutation.size());
        if(n == 0) return;
        std::vector<bool> used(n);
        for(int x: permutation){ if(x < 0 || x >= n || used[x]) throw std::invalid_argument("interval tree requires a permutation"); used[x] = true; }
        nodes_.reserve(2 * permutation.size());
        leaf.resize(n);
        if(n == 1){
            root_ = make_leaf(0, permutation.front());
            return;
        }
        if(std::is_sorted(permutation.begin(), permutation.end()) ||
           std::is_sorted(permutation.rbegin(), permutation.rend())){
            const int first = make_leaf(0, permutation[0]);
            const int second = make_leaf(1, permutation[1]);
            root_ = static_cast<int>(nodes_.size());
            nodes_.push_back({0, n, 0, n, true, {first, second}});
            nodes_[root_].children.reserve(permutation.size());
            for(int i = 2; i < n; ++i){
                const int child = make_leaf(i, permutation[i]);
                nodes_[root_].children.push_back(child);
            }
            return;
        }
        RangeAddMax score(n);
        std::vector<int> minimum_stack, maximum_stack, stack;
        for(int i = 0; i < n; ++i){
            while(!minimum_stack.empty() && permutation[minimum_stack.back()] > permutation[i]){
                int p = minimum_stack.back(); minimum_stack.pop_back();
                int l = minimum_stack.empty() ? 0 : minimum_stack.back() + 1;
                score.add(l, p + 1, permutation[i] - permutation[p]);
            }
            minimum_stack.push_back(i);
            while(!maximum_stack.empty() && permutation[maximum_stack.back()] < permutation[i]){
                int p = maximum_stack.back(); maximum_stack.pop_back();
                int l = maximum_stack.empty() ? 0 : maximum_stack.back() + 1;
                score.add(l, p + 1, permutation[p] - permutation[i]);
            }
            maximum_stack.push_back(i);
            int current = make_leaf(i, permutation[i]);
            while(true){
                if(!stack.empty()){
                    int top = stack.back();
                    if(nodes_[top].linear && !nodes_[top].children.empty()
                        && adjacent(nodes_[nodes_[top].children.back()], nodes_[current])){
                        absorb(top, current); current = top; stack.pop_back(); continue;
                    }
                    if(adjacent(nodes_[top], nodes_[current])){
                        int join = static_cast<int>(nodes_.size());
                        nodes_.push_back({nodes_[top].left, nodes_[current].right,
                                          std::min(nodes_[top].minimum,nodes_[current].minimum),
                                          std::max(nodes_[top].maximum,nodes_[current].maximum), true, {top,current}});
                        stack.pop_back(); current = join; continue;
                    }
                }
                stack.push_back(current);
                // The score at l is n - 1 - l - (maximum - minimum) on [l, i].
                // It reaches n - 1 - i exactly when that interval is contiguous in value.
                if(stack.size() == 1 || score.prefix_max(nodes_[current].left) != n - 1 - i) break;
                int prime = static_cast<int>(nodes_.size());
                const auto& base = nodes_[current];
                nodes_.push_back({base.left, base.right, base.minimum, base.maximum, false, {}});
                absorb(prime, stack.back()); stack.pop_back();
                do{ absorb(prime, stack.back()); stack.pop_back(); }
                while(nodes_[prime].right - nodes_[prime].left != nodes_[prime].maximum - nodes_[prime].minimum);
                std::reverse(nodes_[prime].children.begin(), nodes_[prime].children.end());
                current = prime;
            }
        }
        if(stack.size() != 1) throw std::logic_error("interval tree construction");
        root_ = stack.back();
        build_paths();
    }
    int root() const{ return root_; }
    const std::vector<Node>& nodes() const{ return nodes_; }
    // Node representing the smallest strong interval containing [l,r).
    int smallest_container(int l, int r) const{
        if(l < 0 || l >= r || r > static_cast<int>(leaf.size())) throw std::out_of_range("interval tree container query");
        int v = leaf[l];
        if(nodes_[v].right >= r) return v;
        if(path_head.empty()) return root_;
        while(nodes_[path_head[v]].right < r) v = parent[path_head[v]];
        const auto begin = path_order.begin() + path_position[path_head[v]];
        const auto end = path_order.begin() + path_position[v] + 1;
        return *(std::partition_point(begin, end, [&](int node){ return nodes_[node].right >= r; }) - 1);
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_TREE_CONSTRUCTION_PERMUTATION_INTERVAL_TREE_HPP_INCLUDED
