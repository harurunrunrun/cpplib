#ifndef CPPLIB_SRC_ALGORITHM_TREE_QUERY_LCA_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_TREE_QUERY_LCA_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include "../../../structure/range_query/aggregation/sparse_table.hpp"
#include "../../../structure/types/monoid/common_monoids.hpp"

struct LowestCommonAncestor{
private:
    static constexpr MinMonoid<int> minimum{};

    int _n;
    std::vector<std::vector<int>> graph;
    std::vector<int> parent_vertex;
    std::vector<int> depth_vertex;
    std::vector<int> up;
    std::vector<int> preorder;
    std::vector<int> preorder_vertices;
    SparseTable<minimum> range_minimum;
    bool built = false;

    static std::size_t checked_size(int n){
        if(n < 0)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (constructor)."
            );
        }
        return static_cast<std::size_t>(n);
    }

    void check_vertex(int v, const char* message) const{
        if(v < 0 || _n <= v)[[unlikely]]{
            throw std::runtime_error(message);
        }
    }

    void check_built(const char* message) const{
        if(!built)[[unlikely]]{
            throw std::runtime_error(message);
        }
    }

    int table(int k, int v) const{
        return up[
            static_cast<std::size_t>(k) * static_cast<std::size_t>(_n)
            + static_cast<std::size_t>(v)
        ];
    }

public:
    explicit LowestCommonAncestor(int n = 0):
        _n(n),
        graph(checked_size(n)),
        parent_vertex(checked_size(n), -1),
        depth_vertex(checked_size(n), 0),
        preorder(checked_size(n), -1){}

    int size() const{
        return _n;
    }

    void add_edge(int u, int v){
        check_vertex(u, "library assertion fault: range violation (add_edge).");
        check_vertex(v, "library assertion fault: range violation (add_edge).");
        graph[u].push_back(v);
        graph[v].push_back(u);
        built = false;
    }

    void build(int root = 0){
        if(_n == 0){
            built = true;
            return;
        }
        check_vertex(root, "library assertion fault: range violation (build).");
        built = false;
        std::size_t edge_twice = 0;
        for(const auto& adjacency: graph){
            edge_twice += adjacency.size();
        }
        if(edge_twice != 2ULL * static_cast<std::size_t>(_n - 1))[[unlikely]]{
            throw std::runtime_error("library assertion fault: graph is not a tree (build).");
        }
        std::fill(parent_vertex.begin(), parent_vertex.end(), -1);
        std::fill(depth_vertex.begin(), depth_vertex.end(), 0);

        preorder_vertices.clear();
        preorder_vertices.reserve(_n);
        std::vector<int> stack = {root};
        int max_depth = 0;
        parent_vertex[root] = -2;
        while(!stack.empty()){
            int v = stack.back();
            stack.pop_back();
            preorder[v] = static_cast<int>(preorder_vertices.size());
            preorder_vertices.push_back(v);
            for(int to: graph[v]){
                if(to == parent_vertex[v]){
                    continue;
                }
                if(parent_vertex[to] != -1)[[unlikely]]{
                    throw std::runtime_error("library assertion fault: graph is not a tree (build).");
                }
                parent_vertex[to] = v;
                depth_vertex[to] = depth_vertex[v] + 1;
                max_depth = std::max(max_depth, depth_vertex[to]);
                stack.push_back(to);
            }
        }
        if(static_cast<int>(preorder_vertices.size()) != _n)[[unlikely]]{
            throw std::runtime_error("library assertion fault: graph is not connected (build).");
        }
        parent_vertex[root] = -1;

        const int jump_levels = std::max(1,
            static_cast<int>(std::bit_width(static_cast<unsigned>(max_depth))));
        up.resize(static_cast<std::size_t>(jump_levels) * static_cast<std::size_t>(_n));
        for(int v = 0; v < _n; ++v){
            up[v] = parent_vertex[v] == -1 ? v : parent_vertex[v];
        }
        for(int k = 1; k < jump_levels; k++){
            const std::size_t base =
                static_cast<std::size_t>(k) * static_cast<std::size_t>(_n);
            const std::size_t prev =
                static_cast<std::size_t>(k - 1) * static_cast<std::size_t>(_n);
            for(int v = 0; v < _n; v++){
                const std::size_t vertex = static_cast<std::size_t>(v);
                up[base + vertex] = up[prev + static_cast<std::size_t>(
                    up[prev + vertex]
                )];
            }
        }

        std::vector<int> parent_preorder(static_cast<std::size_t>(_n - 1));
        for(int i = 1; i < _n; ++i){
            parent_preorder[i - 1] = preorder[parent_vertex[preorder_vertices[i]]];
        }
        range_minimum = SparseTable<minimum>(parent_preorder);
        built = true;
    }

    int parent(int v) const{
        check_vertex(v, "library assertion fault: range violation (parent).");
        check_built("library assertion fault: build is required (parent).");
        return parent_vertex[v];
    }

    int depth(int v) const{
        check_vertex(v, "library assertion fault: range violation (depth).");
        check_built("library assertion fault: build is required (depth).");
        return depth_vertex[v];
    }

    int jump(int v, int k) const{
        check_vertex(v, "library assertion fault: range violation (jump).");
        check_built("library assertion fault: build is required (jump).");
        if(k < 0 || depth_vertex[v] < k)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (jump).");
        }
        for(int i = 0; k > 0; i++){
            if(k & 1){
                v = table(i, v);
            }
            k >>= 1;
        }
        return v;
    }

    int lca(int u, int v) const{
        check_vertex(u, "library assertion fault: range violation (lca).");
        check_vertex(v, "library assertion fault: range violation (lca).");
        check_built("library assertion fault: build is required (lca).");
        if(u == v) return u;
        int left = preorder[u];
        int right = preorder[v];
        if(left > right){
            std::swap(left, right);
        }
        // These parents lie in the LCA's subtree and include the LCA itself.
        return preorder_vertices[range_minimum.prod(left, right)];
    }

    int dist(int u, int v) const{
        int w = lca(u, v);
        return depth_vertex[u] + depth_vertex[v] - 2 * depth_vertex[w];
    }

    int path_vertex_count(int u, int v) const{
        return dist(u, v) + 1;
    }

    bool is_on_path(int u, int v, int p) const{
        return dist(u, p) + dist(p, v) == dist(u, v);
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_TREE_QUERY_LCA_HPP_INCLUDED
