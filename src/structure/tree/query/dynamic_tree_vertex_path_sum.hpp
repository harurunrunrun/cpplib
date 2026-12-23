#ifndef CPPLIB_SRC_STRUCTURE_TREE_QUERY_DYNAMIC_TREE_VERTEX_PATH_SUM_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_TREE_QUERY_DYNAMIC_TREE_VERTEX_PATH_SUM_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "../../../algorithm/tree/decomposition/heavy_light_decomposition.hpp"

template<class T>
class DynamicTreeVertexPathSum{
    // 差分が符号付き整数の範囲を超えても、最終的な和が表せればよい。
    using Sum = typename std::conditional_t<
        std::is_integral_v<T> && std::is_signed_v<T>,
        std::make_unsigned<T>, std::type_identity<T>
    >::type;

    int _n;
    HeavyLightDecomposition decomposition;
    std::vector<Sum> fenwick;

    static int checked_size(std::size_t size){
        if(size > static_cast<std::size_t>(std::numeric_limits<int>::max())){
            throw std::runtime_error(
                "library assertion fault: range violation (constructor)."
            );
        }
        return static_cast<int>(size);
    }

    void check_vertex(int vertex, const char* message) const{
        if(vertex < 0 || _n <= vertex)[[unlikely]]{
            throw std::runtime_error(message);
        }
    }

    void add_subtree(int vertex, const Sum& delta){
        const auto [left, right] = decomposition.subtree_query(vertex);
        std::size_t i = static_cast<std::size_t>(left);
        const std::size_t end = static_cast<std::size_t>(right);
        // 両端からの更新が合流する最初の添字以降は、差分が相殺される。
        for(; i < end; i |= i + 1){
            fenwick[i] += delta;
        }
        const std::size_t limit = std::min(i, fenwick.size());
        for(std::size_t j = end; j < limit; j |= j + 1){
            fenwick[j] = fenwick[j] - delta;
        }
    }

    Sum root_sum(int vertex) const{
        Sum result{};
        for(int i = decomposition.in(vertex) + 1; i > 0; i &= i - 1){
            result += fenwick[static_cast<std::size_t>(i - 1)];
        }
        return result;
    }

public:
    DynamicTreeVertexPathSum(
        const std::vector<T>& values,
        const std::vector<std::pair<int, int>>& edges,
        int root = 0
    ):
        _n(checked_size(values.size())),
        decomposition(_n),
        fenwick(static_cast<std::size_t>(_n), Sum{}){
        const std::size_t expected_edges = _n == 0
            ? 0
            : static_cast<std::size_t>(_n - 1);
        if(edges.size() != expected_edges || (_n == 0 && root != 0)){
            throw std::runtime_error(
                "library assertion fault: graph is not a tree (constructor)."
            );
        }
        for(const auto& [u, v]: edges){
            decomposition.add_edge(u, v);
        }
        decomposition.build(root);

        for(int vertex = 0; vertex < _n; ++vertex){
            const auto [left, right] = decomposition.subtree_query(vertex);
            const Sum delta = static_cast<Sum>(values[static_cast<std::size_t>(vertex)]);
            fenwick[static_cast<std::size_t>(left)] += delta;
            if(right < _n){
                auto& end = fenwick[static_cast<std::size_t>(right)];
                end = end - delta;
            }
        }
        // 根からの累積和の差分配列を線形時間で Fenwick 木に変換する。
        for(std::size_t i = 0; i < fenwick.size(); ++i){
            const std::size_t parent = i | (i + 1);
            if(parent < fenwick.size()){
                fenwick[parent] += fenwick[i];
            }
        }
    }

    int size() const{
        return _n;
    }

    void add(int vertex, const T& delta){
        check_vertex(
            vertex,
            "library assertion fault: range violation (add)."
        );
        add_subtree(vertex, static_cast<Sum>(delta));
    }

    T path_sum(int u, int v) const{
        check_vertex(
            u,
            "library assertion fault: range violation (path_sum)."
        );
        check_vertex(
            v,
            "library assertion fault: range violation (path_sum)."
        );
        const int ancestor = decomposition.lca(u, v);
        const int parent = decomposition.parent(ancestor);
        const Sum above = parent == -1 ? Sum{} : root_sum(parent);
        if(u == ancestor) return static_cast<T>(root_sum(v) - above);
        if(v == ancestor) return static_cast<T>(root_sum(u) - above);
        Sum result = root_sum(u) - root_sum(ancestor);
        result += root_sum(v) - above;
        return static_cast<T>(result);
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_TREE_QUERY_DYNAMIC_TREE_VERTEX_PATH_SUM_HPP_INCLUDED
