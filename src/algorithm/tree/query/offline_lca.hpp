#ifndef CPPLIB_SRC_ALGORITHM_TREE_QUERY_OFFLINE_LCA_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_TREE_QUERY_OFFLINE_LCA_HPP_INCLUDED

#include <algorithm>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

namespace tree_algorithm_detail{

struct OfflineLcaDsu{
    std::vector<int> parent;
    std::vector<int> size;

    explicit OfflineLcaDsu(int n): parent(n), size(n, 1){
        for(int i = 0; i < n; i++){
            parent[i] = i;
        }
    }

    int root(int v){
        while(parent[v] != v){
            parent[v] = parent[parent[v]];
            v = parent[v];
        }
        return v;
    }

    void unite(int u, int v){
        u = root(u);
        v = root(v);
        if(u == v){
            return;
        }
        if(size[u] < size[v]){
            std::swap(u, v);
        }
        parent[v] = u;
        size[u] += size[v];
    }
};

}

inline std::vector<int> offline_lca(
    const std::vector<std::vector<int>>& graph,
    const std::vector<std::pair<int, int>>& queries,
    int root = 0
){
    const int n = (int)graph.size();
    if(n == 0){
        if(!queries.empty())[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (offline_lca).");
        }
        return {};
    }
    if(root < 0 || n <= root)[[unlikely]]{
        throw std::runtime_error("library assertion fault: range violation (offline_lca).");
    }

    long long edge_twice = 0;
    for(int v = 0; v < n; v++){
        edge_twice += (int)graph[v].size();
    }
    if(edge_twice != 2LL * (n - 1))[[unlikely]]{
        throw std::runtime_error("library assertion fault: graph is not a tree (offline_lca).");
    }

    std::vector<int> parent(n, -1);
    std::vector<int> order;
    order.reserve(n);
    std::vector<int> stack = {root};
    parent[root] = -2;
    while(!stack.empty()){
        int v = stack.back();
        stack.pop_back();
        order.push_back(v);
        for(int to: graph[v]){
            if(to < 0 || n <= to)[[unlikely]]{
                throw std::runtime_error("library assertion fault: range violation (offline_lca).");
            }
            if(to == parent[v]){
                continue;
            }
            if(parent[to] != -1)[[unlikely]]{
                throw std::runtime_error("library assertion fault: graph is not a tree (offline_lca).");
            }
            parent[to] = v;
            stack.push_back(to);
        }
    }
    if((int)order.size() != n)[[unlikely]]{
        throw std::runtime_error("library assertion fault: graph is not connected (offline_lca).");
    }
    parent[root] = -1;

    std::vector<std::size_t> query_offset(static_cast<std::size_t>(n) + 1);
    for(int i = 0; i < (int)queries.size(); i++){
        auto [u, v] = queries[i];
        if(u < 0 || n <= u || v < 0 || n <= v)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (offline_lca).");
        }
        ++query_offset[static_cast<std::size_t>(u) + 1];
        if(u != v) ++query_offset[static_cast<std::size_t>(v) + 1];
    }
    std::partial_sum(query_offset.begin(), query_offset.end(), query_offset.begin());
    std::vector<std::pair<int, int>> query_at(query_offset.back());
    for(int i = 0; i < (int)queries.size(); i++){
        const auto [u, v] = queries[i];
        query_at[query_offset[u]++] = {v, i};
        if(u != v) query_at[query_offset[v]++] = {u, i};
    }
    std::move_backward(query_offset.begin(), query_offset.end() - 1, query_offset.end());
    query_offset.front() = 0;

    tree_algorithm_detail::OfflineLcaDsu dsu(n);
    std::vector<int> ancestor(n);
    std::iota(ancestor.begin(), ancestor.end(), 0);
    std::vector<int> answer(queries.size(), -1);
    std::vector<char> black(n, false);
    for(auto iterator = order.rbegin(); iterator != order.rend(); ++iterator){
        const int v = *iterator;
        black[v] = true;
        for(std::size_t i = query_offset[v]; i < query_offset[v + 1]; ++i){
            const auto [to, id] = query_at[i];
            if(black[to]){
                answer[id] = ancestor[dsu.root(to)];
            }
        }
        if(parent[v] != -1){
            dsu.unite(parent[v], v);
            ancestor[dsu.root(parent[v])] = parent[v];
        }
    }
    return answer;
}

#endif  // CPPLIB_SRC_ALGORITHM_TREE_QUERY_OFFLINE_LCA_HPP_INCLUDED
