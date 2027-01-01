#ifndef CPPLIB_SRC_ALGORITHM_TREE_ISOMORPHISM_TREE_AUTOMORPHISM_COUNT_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_TREE_ISOMORPHISM_TREE_AUTOMORPHISM_COUNT_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <map>
#include <stdexcept>
#include <utility>
#include <vector>

namespace tree_automorphism_count_detail{

// Starting from both endpoints omits the central edge without copying the tree.
template<class T>
T count_from_roots(const std::vector<std::vector<int>>& graph, int root, int second){
    const int n = static_cast<int>(graph.size());
    std::vector<int> parent(n, -1), order;
    order.reserve(n);
    order.push_back(root);
    parent[root] = root;
    if(second != -1){
        order.push_back(second);
        parent[second] = second;
    }
    for(std::size_t i = 0; i < order.size(); ++i){
        const int v = order[i];
        for(const int to: graph[v]){
            if(to < 0 || to >= n)[[unlikely]]{
                throw std::out_of_range("rooted_tree_automorphism_count: invalid vertex");
            }
            if(parent[to] == -1){
                parent[to] = v;
                order.push_back(to);
            }
        }
    }
    if(static_cast<int>(order.size()) != n) throw std::invalid_argument("rooted_tree_automorphism_count: disconnected graph");
    // Leaves share type 0. For a single child, its type is a direct key.
    std::vector<int> unary(n, -1);
    std::map<std::vector<int>, int> ids;
    int next_id = 1;
    std::vector<int> type(n), children;
    std::vector<T> count(n, T{1});
    for(int i = n - 1; i >= 0; --i){
        const int v = order[i];
        children.clear();
        for(const int to: graph[v]) if(parent[to] == v){
            children.push_back(type[to]);
            count[v] *= count[to];
        }
        if(children.empty()) continue;
        if(children.size() == 1){
            int& id = unary[children.front()];
            if(id == -1) id = next_id++;
            type[v] = id;
            continue;
        }
        if(!std::is_sorted(children.begin(), children.end())){
            std::sort(children.begin(), children.end());
        }
        for(int l = 0; l < static_cast<int>(children.size()); ){
            int r = l + 1;
            while(r < static_cast<int>(children.size()) && children[r] == children[l]) ++r;
            for(int k = 2; k <= r - l; ++k) count[v] *= static_cast<T>(k);
            l = r;
        }
        if(v == root && second == -1) continue;
        const auto [it, inserted] = ids.try_emplace(children, next_id);
        if(inserted) ++next_id;
        type[v] = it->second;
    }
    if(second == -1) return count[root];

    // The two halves may be exchanged exactly when their rooted types agree.
    T result{1};
    result *= count[root];
    result *= count[second];
    if(type[root] == type[second]) result *= static_cast<T>(2);
    return T(result);
}

}  // namespace tree_automorphism_count_detail

template<class T>
T rooted_tree_automorphism_count(const std::vector<std::vector<int>>& graph, int root){
    const int n = static_cast<int>(graph.size());
    if(root < 0 || root >= n) throw std::out_of_range("rooted_tree_automorphism_count: invalid root");
    return tree_automorphism_count_detail::count_from_roots<T>(graph, root, -1);
}

template<class T>
T tree_automorphism_count(const std::vector<std::vector<int>>& graph){
    const int n = static_cast<int>(graph.size());
    if(n == 0) return T{1};
    // The center search below assumes a tree: reject other graphs first,
    // since a forest would read past the leaf list and a cycle never ends.
    std::size_t degree_sum = 0;
    for(const auto& adjacent: graph){
        for(const int to: adjacent){
            if(to < 0 || to >= n) throw std::out_of_range("tree_automorphism_count: invalid vertex");
        }
        degree_sum += adjacent.size();
    }
    if(degree_sum != 2 * static_cast<std::size_t>(n - 1)){
        throw std::invalid_argument("tree_automorphism_count: not a tree");
    }
    {
        std::vector<char> seen(n, false);
        std::vector<int> stack{0};
        seen[0] = true;
        int visited = 1;
        while(!stack.empty()){
            const int v = stack.back();
            stack.pop_back();
            for(const int to: graph[v]) if(!seen[to]){
                seen[to] = true;
                ++visited;
                stack.push_back(to);
            }
        }
        if(visited != n) throw std::invalid_argument("tree_automorphism_count: disconnected graph");
    }
    std::vector<int> degree(n);
    std::vector<char> removed(n, false);
    std::vector<int> leaves;
    leaves.reserve(n);
    for(int v = 0; v < n; ++v){
        degree[v] = static_cast<int>(graph[v].size());
        if(degree[v] <= 1) leaves.push_back(v);
    }
    // Process a whole layer at a time, appending the next layer in place.
    int head = 0;
    while(n - head > 2){
        const int end = static_cast<int>(leaves.size());
        while(head < end){
            const int v = leaves[head++];
            removed[v] = true;
            for(const int to: graph[v]){
                if(!removed[to] && --degree[to] == 1) leaves.push_back(to);
            }
        }
    }
    const int second = n - head == 2 ? leaves[head + 1] : -1;
    return tree_automorphism_count_detail::count_from_roots<T>(graph, leaves[head], second);
}

#endif  // CPPLIB_SRC_ALGORITHM_TREE_ISOMORPHISM_TREE_AUTOMORPHISM_COUNT_HPP_INCLUDED
