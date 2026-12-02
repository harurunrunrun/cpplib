#ifndef CPPLIB_SRC_ALGORITHM_TREE_DECOMPOSITION_HEAVY_LIGHT_DECOMPOSITION_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_TREE_DECOMPOSITION_HEAVY_LIGHT_DECOMPOSITION_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <cstddef>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

struct HeavyLightDecomposition{
private:
    int _n;
    std::vector<std::pair<int, int>> edges;
    std::vector<int> parent_vertex;
    std::vector<int> depth_vertex;
    std::vector<int> subtree_size;
    std::vector<int> heavy_child;
    std::vector<int> head_vertex;
    std::vector<int> in_vertex;
    std::vector<int> vertex_at;

    void check_vertex(int v, const char* message) const{
        if(v < 0 || _n <= v)[[unlikely]]{
            throw std::runtime_error(message);
        }
    }

public:
    explicit HeavyLightDecomposition(int n = 0):
        _n(n < 0 ? throw std::runtime_error("library assertion fault: range violation (constructor).") : n),
        parent_vertex(n, -1),
        depth_vertex(n, 0),
        subtree_size(n, 0),
        heavy_child(n, -1),
        head_vertex(n, -1),
        in_vertex(n, -1),
        vertex_at(n, -1){}

    int size() const{
        return _n;
    }

    void add_edge(int u, int v){
        check_vertex(u, "library assertion fault: range violation (add_edge).");
        check_vertex(v, "library assertion fault: range violation (add_edge).");
        edges.emplace_back(u, v);
    }

    void build(int root = 0){
        if(_n == 0){
            return;
        }
        check_vertex(root, "library assertion fault: range violation (build).");
        if(edges.size() != static_cast<std::size_t>(_n - 1))[[unlikely]]{
            throw std::runtime_error("library assertion fault: graph is not a tree (build).");
        }
        std::vector<std::size_t> offsets(static_cast<std::size_t>(_n) + 1);
        for(const auto& [u, v]: edges){
            ++offsets[static_cast<std::size_t>(u) + 1];
            ++offsets[static_cast<std::size_t>(v) + 1];
        }
        std::partial_sum(offsets.begin(), offsets.end(), offsets.begin());
        std::vector<int> adjacent(offsets.back());
        {
            auto next = offsets;
            for(const auto& [u, v]: edges){
                adjacent[next[u]++] = v;
                adjacent[next[v]++] = u;
            }
        }

        std::fill(parent_vertex.begin(), parent_vertex.end(), -1);
        std::fill(depth_vertex.begin(), depth_vertex.end(), 0);
        std::fill(subtree_size.begin(), subtree_size.end(), 1);
        std::fill(heavy_child.begin(), heavy_child.end(), -1);
        std::fill(head_vertex.begin(), head_vertex.end(), -1);
        std::fill(in_vertex.begin(), in_vertex.end(), -1);
        std::fill(vertex_at.begin(), vertex_at.end(), -1);

        std::vector<int> order;
        order.reserve(_n);
        order.push_back(root);
        parent_vertex[root] = -2;
        for(std::size_t i = 0; i < order.size(); ++i){
            const int v = order[i];
            for(std::size_t index = offsets[v]; index < offsets[v + 1]; ++index){
                const int to = adjacent[index];
                if(to == parent_vertex[v]){
                    continue;
                }
                if(parent_vertex[to] != -1)[[unlikely]]{
                    throw std::runtime_error("library assertion fault: graph is not a tree (build).");
                }
                parent_vertex[to] = v;
                depth_vertex[to] = depth_vertex[v] + 1;
                order.push_back(to);
            }
        }
        if((int)order.size() != _n)[[unlikely]]{
            throw std::runtime_error("library assertion fault: graph is not connected (build).");
        }

        for(std::size_t i = order.size(); i-- > 1;){
            const int child = order[i];
            const int p = parent_vertex[child];
            const int previous = heavy_child[p];
            subtree_size[p] += subtree_size[child];
            // Siblings are visited in reverse insertion order.
            if(previous == -1 || subtree_size[child] >= subtree_size[previous]){
                heavy_child[p] = child;
            }
        }
        parent_vertex[root] = -1;

        int timer = 0;
        std::vector<int> heads{root};
        while(!heads.empty()){
            const int head = heads.back();
            heads.pop_back();
            for(int v = head; v != -1; v = heavy_child[v]){
                head_vertex[v] = head;
                in_vertex[v] = timer;
                vertex_at[timer] = v;
                timer++;
                for(std::size_t index = offsets[v]; index < offsets[v + 1]; ++index){
                    const int to = adjacent[index];
                    if(parent_vertex[to] == v && to != heavy_child[v]){
                        heads.push_back(to);
                    }
                }
            }
        }
    }

    int parent(int v) const{
        check_vertex(v, "library assertion fault: range violation (parent).");
        return parent_vertex[v];
    }

    int depth(int v) const{
        check_vertex(v, "library assertion fault: range violation (depth).");
        return depth_vertex[v];
    }

    int subtree(int v) const{
        check_vertex(v, "library assertion fault: range violation (subtree).");
        return subtree_size[v];
    }

    int head(int v) const{
        check_vertex(v, "library assertion fault: range violation (head).");
        return head_vertex[v];
    }

    int in(int v) const{
        check_vertex(v, "library assertion fault: range violation (in).");
        return in_vertex[v];
    }

    int out(int v) const{
        check_vertex(v, "library assertion fault: range violation (out).");
        return in_vertex[v] + subtree_size[v];
    }

    int operator[](int k) const{
        check_vertex(k, "library assertion fault: range violation (operator[]).");
        return vertex_at[k];
    }

    int lca(int u, int v) const{
        check_vertex(u, "library assertion fault: range violation (lca).");
        check_vertex(v, "library assertion fault: range violation (lca).");
        while(head_vertex[u] != head_vertex[v]){
            if(depth_vertex[head_vertex[u]] > depth_vertex[head_vertex[v]]){
                u = parent_vertex[head_vertex[u]];
            }else{
                v = parent_vertex[head_vertex[v]];
            }
        }
        return depth_vertex[u] < depth_vertex[v] ? u : v;
    }

    int dist(int u, int v) const{
        int w = lca(u, v);
        return depth_vertex[u] + depth_vertex[v] - 2 * depth_vertex[w];
    }

    bool is_ancestor(int u, int v) const{
        check_vertex(u, "library assertion fault: range violation (is_ancestor).");
        check_vertex(v, "library assertion fault: range violation (is_ancestor).");
        return in_vertex[u] <= in_vertex[v] && in_vertex[v] < in_vertex[u] + subtree_size[u];
    }

    int jump(int v, int k) const{
        check_vertex(v, "library assertion fault: range violation (jump).");
        if(k < 0 || depth_vertex[v] < k)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (jump).");
        }
        while(k > 0){
            int h = head_vertex[v];
            int d = depth_vertex[v] - depth_vertex[h];
            if(k <= d){
                return vertex_at[in_vertex[v] - k];
            }
            k -= d + 1;
            v = parent_vertex[h];
        }
        return v;
    }

    std::vector<std::pair<int, int>> path_query(int u, int v, bool vertex = true) const{
        check_vertex(u, "library assertion fault: range violation (path_query).");
        check_vertex(v, "library assertion fault: range violation (path_query).");
        if(head_vertex[u] == head_vertex[v]){
            const auto [lo, hi] = std::minmax(in_vertex[u], in_vertex[v]);
            const int first = lo + (vertex ? 0 : 1);
            if(first > hi) return {};
            return {{first, hi + 1}};
        }

        using Range = std::pair<int, int>;
        // Each light edge at least halves the subtree size.
        constexpr int max_ranges = std::numeric_limits<int>::digits + 1;
        std::array<Range, max_ranges> left, right;
        std::size_t left_count = 0, right_count = 0;
        auto push = [](auto& ranges, std::size_t& count, int l, int r){
            if(l < r) ranges[count++] = {l, r};
        };
        while(head_vertex[u] != head_vertex[v]){
            if(depth_vertex[head_vertex[u]] >= depth_vertex[head_vertex[v]]){
                push(left, left_count, in_vertex[head_vertex[u]], in_vertex[u] + 1);
                u = parent_vertex[head_vertex[u]];
            }else{
                push(right, right_count, in_vertex[head_vertex[v]], in_vertex[v] + 1);
                v = parent_vertex[head_vertex[v]];
            }
        }
        if(depth_vertex[u] > depth_vertex[v]){
            push(left, left_count, in_vertex[v] + (vertex ? 0 : 1), in_vertex[u] + 1);
        }else{
            push(right, right_count, in_vertex[u] + (vertex ? 0 : 1), in_vertex[v] + 1);
        }
        std::vector<Range> result;
        result.reserve(left_count + right_count);
        result.insert(result.end(), left.begin(), left.begin() + left_count);
        while(right_count != 0) result.push_back(right[--right_count]);
        return result;
    }

    std::pair<int, int> subtree_query(int v, bool vertex = true) const{
        check_vertex(v, "library assertion fault: range violation (subtree_query).");
        return {in_vertex[v] + (vertex ? 0 : 1), in_vertex[v] + subtree_size[v]};
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_TREE_DECOMPOSITION_HEAVY_LIGHT_DECOMPOSITION_HPP_INCLUDED
