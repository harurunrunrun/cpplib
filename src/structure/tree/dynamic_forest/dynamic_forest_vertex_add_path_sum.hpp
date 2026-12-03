#ifndef CPPLIB_SRC_STRUCTURE_TREE_DYNAMIC_FOREST_DYNAMIC_FOREST_VERTEX_ADD_PATH_SUM_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_TREE_DYNAMIC_FOREST_DYNAMIC_FOREST_VERTEX_ADD_PATH_SUM_HPP_INCLUDED

#include <stdexcept>
#include <utility>
#include <vector>

#include "../../types/monoid/common_monoids.hpp"
#include "lazy_link_cut_tree.hpp"
#include "lazy_top_tree.hpp"
#include "link_cut_tree.hpp"
#include "top_tree.hpp"

namespace dynamic_forest_vertex_add_path_sum_internal{

template<class T>
inline constexpr AddMonoid<T> add_monoid{};

template<class T>
inline constexpr AddSumMonoidAct<T> add_sum_monoid_act{};

template<class Backend, class T, int MAX_SIZE = -1>
class Structure{
    Backend tree;

    void require_connected(int left, int right, const char* message){
        if(!tree.connected(left, right))[[unlikely]]{
            throw std::runtime_error(message);
        }
    }

public:
    explicit Structure(int n = (MAX_SIZE < 0 ? 0 : MAX_SIZE)): tree(n){}

    explicit Structure(const std::vector<T>& values): tree(values){}

    Structure(const Structure&) = delete;
    Structure& operator=(const Structure&) = delete;
    Structure(Structure&&) = default;
    Structure& operator=(Structure&&) = default;

    int size() const{
        return tree.size();
    }

    bool connected(int left, int right){
        return tree.connected(left, right);
    }

    bool link(int left, int right){
        return tree.link(left, right);
    }

    bool cut(int left, int right){
        return tree.cut(left, right);
    }

    bool replace_edge(int old_left, int old_right, int new_left, int new_right){
        if(!tree.cut(old_left, old_right)) return false;
        if(tree.link(new_left, new_right)) return true;
        const bool restored = tree.link(old_left, old_right);
        if(!restored)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: failed to restore edge (replace_edge)."
            );
        }
        return false;
    }

    void add_vertex(int vertex, const T& delta){
        if constexpr(requires { tree.add_path_sum_vertex(vertex, delta); }){
            tree.add_path_sum_vertex(vertex, delta);
        }else if constexpr(requires(Backend& backend){
            backend.path_apply(vertex, vertex, delta);
        }){
            tree.path_apply(vertex, vertex, delta);
        }else{
            tree.set(vertex, tree.get(vertex) + delta);
        }
    }

    T path_sum(int left, int right){
        constexpr const char* range_error = "library assertion fault: range violation (connected).";
        constexpr const char* disconnected_error = "library assertion fault: disconnected path (path_sum).";
        if constexpr(requires { tree.path_prod_checked(left, right, range_error, disconnected_error); }){
            return tree.path_prod_checked(left, right, range_error, disconnected_error);
        }else{
            require_connected(left, right, disconnected_error);
            return tree.path_prod(left, right);
        }
    }
};

template<class T, int MAX_SIZE = -1>
using LinkCutBackend = LinkCutTree<add_monoid<T>, MAX_SIZE>;

template<class T, int MAX_SIZE = -1>
using LazyLinkCutBackend = LazyLinkCutTree<add_sum_monoid_act<T>, MAX_SIZE>;

template<class T, int MAX_SIZE = -1>
using TopTreeBackend = TopTree<add_monoid<T>, MAX_SIZE>;

template<class T, int MAX_SIZE = -1>
using LazyTopTreeBackend = LazyTopTree<add_sum_monoid_act<T>, MAX_SIZE>;

} // namespace dynamic_forest_vertex_add_path_sum_internal

template<class T, int MAX_SIZE = -1>
using DynamicForestVertexAddPathSumLinkCutTree =
    dynamic_forest_vertex_add_path_sum_internal::Structure<
        dynamic_forest_vertex_add_path_sum_internal::LinkCutBackend<T, MAX_SIZE>,
        T,
        MAX_SIZE
    >;

template<class T, int MAX_SIZE = -1>
using DynamicForestVertexAddPathSumLazyLinkCutTree =
    dynamic_forest_vertex_add_path_sum_internal::Structure<
        dynamic_forest_vertex_add_path_sum_internal::LazyLinkCutBackend<T, MAX_SIZE>,
        T,
        MAX_SIZE
    >;

template<class T, int MAX_SIZE = -1>
using DynamicForestVertexAddPathSumTopTree =
    dynamic_forest_vertex_add_path_sum_internal::Structure<
        dynamic_forest_vertex_add_path_sum_internal::TopTreeBackend<T, MAX_SIZE>,
        T,
        MAX_SIZE
    >;

template<class T, int MAX_SIZE = -1>
using DynamicForestVertexAddPathSumLazyTopTree =
    dynamic_forest_vertex_add_path_sum_internal::Structure<
        dynamic_forest_vertex_add_path_sum_internal::LazyTopTreeBackend<T, MAX_SIZE>,
        T,
        MAX_SIZE
    >;

#endif  // CPPLIB_SRC_STRUCTURE_TREE_DYNAMIC_FOREST_DYNAMIC_FOREST_VERTEX_ADD_PATH_SUM_HPP_INCLUDED
