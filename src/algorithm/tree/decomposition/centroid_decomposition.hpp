#ifndef CPPLIB_SRC_ALGORITHM_TREE_DECOMPOSITION_CENTROID_DECOMPOSITION_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_TREE_DECOMPOSITION_CENTROID_DECOMPOSITION_HPP_INCLUDED

#include <cstddef>
#include <span>
#include <stdexcept>
#include <tuple>
#include <utility>
#include <vector>

#include "tree_centroid.hpp"

struct CentroidDecomposition{
private:
    int _n;
    std::vector<std::size_t> offsets;
    std::vector<int> neighbors;
    std::vector<std::vector<int>> centroid_graph;
    std::vector<int> centroid_parent;
    std::vector<int> centroid_depth;
    int root_centroid;
    std::vector<int> path_order;
    int path_root = 0;

    void check_vertex(int v, const char* message) const{
        if(v < 0 || _n <= v)[[unlikely]]{
            throw std::runtime_error(message);
        }
    }

    std::span<const int> adjacent(int v) const{
        return std::span<const int>(neighbors).subspan(offsets[v], offsets[v + 1] - offsets[v]);
    }

    void find_path(int endpoint){
        std::vector<int> order;
        order.reserve(_n);
        std::vector<bool> seen(_n);
        seen[endpoint] = true;
        int previous = endpoint;
        int v = adjacent(endpoint).front();
        order.push_back(endpoint);
        while(static_cast<int>(order.size()) < _n){
            if(seen[v]) return;
            seen[v] = true;
            if(v == 0) path_root = static_cast<int>(order.size());
            order.push_back(v);
            const auto row = adjacent(v);
            if(row.size() == 1){
                if(row[0] == previous && static_cast<int>(order.size()) == _n){
                    path_order = std::move(order);
                }
                return;
            }
            if(row.size() != 2 || (row[0] != previous && row[1] != previous)) return;
            const int next = row[0] == previous ? row[1] : row[0];
            previous = v;
            v = next;
        }
    }

    void record_centroid(int centroid, int parent, int depth){
        centroid_parent[centroid] = parent;
        centroid_depth[centroid] = depth;
        if(parent == -1){
            root_centroid = centroid;
        }else{
            centroid_graph[parent].push_back(centroid);
            centroid_graph[centroid].push_back(parent);
        }
    }

    void build_path(){
        struct Interval{
            int left, right, start;
            int parent, depth;
        };
        std::vector<Interval> stack = {{0, _n, path_root, -1, 0}};
        while(!stack.empty()){
            const auto [left, right, start, parent, depth] = stack.back();
            stack.pop_back();
            // 重心が二つなら、元の探索の開始点に近い方を選ぶ。
            const int lower = left + (right - left - 1) / 2;
            const int middle = start <= lower ? lower : left + (right - left) / 2;
            const int centroid = path_order[middle];
            record_centroid(centroid, parent, depth);
            for(int to: adjacent(centroid)){
                if(left < middle && to == path_order[middle - 1]){
                    stack.push_back({left, middle, middle - 1, centroid, depth + 1});
                }else if(middle + 1 < right && to == path_order[middle + 1]){
                    stack.push_back({middle + 1, right, middle + 1, centroid, depth + 1});
                }
            }
        }
    }

public:
    explicit CentroidDecomposition(const std::vector<std::vector<int>>& tree = {}):
        _n((int)tree.size()),
        offsets(tree.size() + 1),
        centroid_graph(_n),
        centroid_parent(_n, -1),
        centroid_depth(_n, -1),
        root_centroid(-1){
        int endpoint = -1;
        bool may_be_path = true;
        for(int v = 0; v < _n; ++v){
            offsets[v + 1] = offsets[v] + tree[v].size();
            if(tree[v].size() == 1) endpoint = v;
            if(tree[v].size() > 2) may_be_path = false;
            for(int to: tree[v]){
                if(to < 0 || _n <= to)[[unlikely]]{
                    throw std::runtime_error("library assertion fault: range violation (build).");
                }
            }
        }
        if(_n > 0 && offsets.back() != 2 * static_cast<std::size_t>(_n - 1))[[unlikely]]{
            throw std::runtime_error("library assertion fault: graph is not a tree (build).");
        }
        neighbors.reserve(offsets.back());
        for(const auto& row: tree){
            neighbors.insert(neighbors.end(), row.begin(), row.end());
        }
        if(may_be_path && endpoint != -1) find_path(endpoint);
        build();
    }

    int size() const{
        return _n;
    }

    void build(){
        for(auto& row: centroid_graph) row.clear();
        root_centroid = -1;

        if(_n == 0){
            return;
        }
        if(!path_order.empty()){
            build_path();
            return;
        }

        std::vector<std::tuple<int, int, int>> stack = {{0, -1, 0}};
        std::vector<int> subtree_size(_n);
        std::vector<int> component_parent(_n, -1);
        std::vector<char> removed(_n, false);
        std::vector<int> nodes;
        nodes.reserve(static_cast<std::size_t>(_n));
        int processed = 0;
        while(!stack.empty()){
            auto [start, parent, depth] = stack.back();
            stack.pop_back();
            if(removed[start]){
                continue;
            }

            nodes.clear();
            nodes.push_back(start);
            component_parent[start] = -2;
            for(std::size_t index = 0; index < nodes.size(); ++index){
                const int v = nodes[index];
                subtree_size[v] = 1;
                for(int to: adjacent(v)){
                    if(removed[to] || to == component_parent[v]) continue;
                    if(component_parent[to] != -1)[[unlikely]]{
                        throw std::runtime_error("library assertion fault: graph is not a tree (build).");
                    }
                    component_parent[to] = v;
                    nodes.push_back(to);
                }
            }
            const int centroid = tree_centroid_detail::find_rooted_centroids(
                nodes, component_parent, subtree_size
            ).first;
            removed[centroid] = true;
            processed++;

            record_centroid(centroid, parent, depth);

            for(int to: adjacent(centroid)){
                if(!removed[to]){
                    stack.push_back({to, centroid, depth + 1});
                }
            }

            for(int v: nodes){
                component_parent[v] = -1;
            }
        }
        if(processed != _n)[[unlikely]]{
            throw std::runtime_error("library assertion fault: graph is not connected (build).");
        }
    }

    int root() const{
        return root_centroid;
    }

    int parent(int v) const{
        check_vertex(v, "library assertion fault: range violation (parent).");
        return centroid_parent[v];
    }

    int depth(int v) const{
        check_vertex(v, "library assertion fault: range violation (depth).");
        return centroid_depth[v];
    }

    const std::vector<std::vector<int>>& tree() const{
        return centroid_graph;
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_TREE_DECOMPOSITION_CENTROID_DECOMPOSITION_HPP_INCLUDED
