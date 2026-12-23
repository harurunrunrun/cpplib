#ifndef CPPLIB_SRC_STRUCTURE_TREE_QUERY_DYNAMIC_TREE_EDGE_PATH_SUM_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_TREE_QUERY_DYNAMIC_TREE_EDGE_PATH_SUM_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <vector>

#include "../../../algorithm/tree/decomposition/heavy_light_decomposition.hpp"

template<class T>
class DynamicTreeEdgePathSum{
    // 差分が符号付き整数の範囲を超えても、最終的な和が表せればよい。
    using Sum = typename std::conditional_t<
        std::is_integral_v<T> && std::is_signed_v<T>,
        std::make_unsigned<T>, std::type_identity<T>
    >::type;

    int _n;
    HeavyLightDecomposition decomposition;
    std::vector<int> edge_child;
    std::vector<T> edge_values;
    std::vector<Sum> fenwick;

    static int checked_vertex_count(int vertex_count){
        if(vertex_count < 0){
            throw std::runtime_error(
                "library assertion fault: range violation (constructor)."
            );
        }
        return vertex_count;
    }

    void check_edge(int edge) const{
        if(edge < 0 || static_cast<int>(edge_values.size()) <= edge)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (set_edge)."
            );
        }
    }

    void check_vertex(int vertex) const{
        if(vertex < 0 || _n <= vertex)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (path_sum)."
            );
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
    DynamicTreeEdgePathSum(
        int vertex_count,
        const std::vector<std::tuple<int, int, T>>& edges,
        int root = 0
    ):
        _n(checked_vertex_count(vertex_count)),
        decomposition(_n),
        edge_child(edges.size()),
        edge_values(edges.size()),
        fenwick(static_cast<std::size_t>(_n), Sum{}){
        if(edges.size() != static_cast<std::size_t>(_n == 0 ? 0 : _n - 1)
            || (_n == 0 && root != 0))[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: graph is not a tree (constructor)."
            );
        }
        for(const auto& [u, v, weight]: edges){
            (void)weight;
            decomposition.add_edge(u, v);
        }
        decomposition.build(root);
        for(std::size_t edge = 0; edge < edges.size(); ++edge){
            const auto& [u, v, weight] = edges[edge];
            const int child = decomposition.parent(u) == v ? u : v;
            if(decomposition.parent(child) != (child == u ? v : u))[[unlikely]]{
                throw std::runtime_error(
                    "library assertion fault: graph is not a tree (constructor)."
                );
            }
            edge_child[edge] = child;
            edge_values[edge] = weight;
            const auto [left, right] = decomposition.subtree_query(child);
            const Sum delta = static_cast<Sum>(weight);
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

    int edge_count() const{
        return static_cast<int>(edge_values.size());
    }

    const T& edge_value(int edge) const{
        check_edge(edge);
        return edge_values[static_cast<std::size_t>(edge)];
    }

    void set_edge(int edge, const T& value){
        check_edge(edge);
        const std::size_t index = static_cast<std::size_t>(edge);
        const Sum delta = static_cast<Sum>(value) - static_cast<Sum>(edge_values[index]);
        add_subtree(edge_child[index], delta);
        edge_values[index] = value;
    }

    T path_sum(int u, int v) const{
        check_vertex(u);
        check_vertex(v);
        if(u == v) return T{};
        const int ancestor = decomposition.lca(u, v);
        const Sum common = root_sum(ancestor);
        if(u == ancestor) return static_cast<T>(root_sum(v) - common);
        if(v == ancestor) return static_cast<T>(root_sum(u) - common);
        Sum result = root_sum(u) - common;
        result += root_sum(v) - common;
        return static_cast<T>(result);
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_TREE_QUERY_DYNAMIC_TREE_EDGE_PATH_SUM_HPP_INCLUDED
