#ifndef CPPLIB_SRC_ALGORITHM_TREE_DECOMPOSITION_TREE_CENTROID_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_TREE_DECOMPOSITION_TREE_CENTROID_HPP_INCLUDED

#include <stdexcept>
#include <utility>
#include <vector>

namespace tree_centroid_detail{

// order は親が子より前に現れる順序とし、各頂点の subtree_size は 1 で初期化する。
template<class ParentArray, class SizeArray>
std::pair<int, int> find_rooted_centroids(
    const std::vector<int>& order,
    const ParentArray& parent,
    SizeArray& subtree_size
){
    const int component_size = static_cast<int>(order.size());
    for(auto iterator = order.rbegin(); iterator != order.rend(); ++iterator){
        const int vertex = *iterator;
        const int size = subtree_size[vertex];
        const int outside = component_size - size;
        const int parent_vertex = parent[vertex];
        // 半分以上を含む最初の部分木では、どの子側も半分を超えない。
        // ちょうど半分なら、親も重心であり根に近い方を先に返す。
        if(size > outside) return {vertex, -1};
        if(size == outside) return {parent_vertex, vertex};
        if(parent_vertex >= 0) subtree_size[parent_vertex] += size;
    }
    return {-1, -1};
}

}  // namespace tree_centroid_detail

inline std::vector<int> tree_centroids(const std::vector<std::vector<int>>& graph){
    const int n = (int)graph.size();
    if(n == 0){
        return {};
    }
    long long edge_twice = 0;
    for(int v = 0; v < n; v++){
        edge_twice += (int)graph[v].size();
        for(int to: graph[v]){
            if(to < 0 || n <= to)[[unlikely]]{
                throw std::runtime_error("library assertion fault: range violation (tree_centroids).");
            }
        }
    }
    if(edge_twice != 2LL * (n - 1))[[unlikely]]{
        throw std::runtime_error("library assertion fault: graph is not a tree (tree_centroids).");
    }

    std::vector<int> parent(n, -1);
    std::vector<int> order;
    order.reserve(n);
    std::vector<int> stack = {0};
    parent[0] = -2;
    while(!stack.empty()){
        int v = stack.back();
        stack.pop_back();
        order.push_back(v);
        for(int to: graph[v]){
            if(to == parent[v]){
                continue;
            }
            if(parent[to] != -1)[[unlikely]]{
                throw std::runtime_error("library assertion fault: graph is not a tree (tree_centroids).");
            }
            parent[to] = v;
            stack.push_back(to);
        }
    }
    if((int)order.size() != n)[[unlikely]]{
        throw std::runtime_error("library assertion fault: graph is not connected (tree_centroids).");
    }
    std::vector<int> subtree(n, 1);
    const auto [first, second] =
        tree_centroid_detail::find_rooted_centroids(order, parent, subtree);
    if(second == -1) return {first};
    if(first < second) return {first, second};
    return {second, first};
}

inline int tree_centroid(const std::vector<std::vector<int>>& graph){
    auto centroids = tree_centroids(graph);
    if(centroids.empty()){
        return -1;
    }
    return centroids[0];
}

#endif  // CPPLIB_SRC_ALGORITHM_TREE_DECOMPOSITION_TREE_CENTROID_HPP_INCLUDED
