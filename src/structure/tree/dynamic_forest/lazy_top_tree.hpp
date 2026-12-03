#ifndef CPPLIB_SRC_STRUCTURE_TREE_DYNAMIC_FOREST_LAZY_TOP_TREE_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_TREE_DYNAMIC_FOREST_LAZY_TOP_TREE_HPP_INCLUDED

#include <algorithm>
#include <array>
#include "../../array/static_or_vector.hpp"
#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <unordered_set>
#include <utility>
#include <vector>
#include "top_tree_internal.hpp"

namespace dynamic_forest_vertex_add_path_sum_internal{
template<class Backend, class Value, int Capacity> class Structure;
}

template<auto MonoidActLen, int MAX_SIZE = -1>
struct LazyTopTree{
    static_assert(MAX_SIZE == -1 || MAX_SIZE > 0);
    using S = typename std::remove_cvref_t<decltype(MonoidActLen)>::S;
    using T = typename std::remove_cvref_t<decltype(MonoidActLen)>::T;

    struct ClusterStatistics{
        int edge = 0;
        int compress = 0;
        int rake = 0;
        int depth = 0;

        int total() const{ return edge + compress + rake; }
    };

private:
    template<class Backend, class Value, int Capacity>
    friend class dynamic_forest_vertex_add_path_sum_internal::Structure;

    struct Traits{
        using S = LazyTopTree::S;
        using T = LazyTopTree::T;

        static S e(){ return MonoidActLen.e(); }
        static S op(const S& left, int left_length, const S& right, int right_length){
            return MonoidActLen.op(left, left_length, right, right_length);
        }
        static S mapping(const T& action, const S& value, int length){
            return MonoidActLen.mapping(action, value, length);
        }
        static T composition(const T& left, const T& right){
            return MonoidActLen.composition(left, right);
        }
        static T id(){ return MonoidActLen.id(); }
    };

    using Engine = top_tree_internal::SelfAdjustingTopTree<Traits, MAX_SIZE>;
    using Vertex = typename Engine::Vertex;

    struct State{
        Engine engine;
        cpplib_detail::StaticOrVector<Vertex*, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> vertex{};
        std::unordered_set<std::uint64_t, top_tree_internal::EdgeKeyHash> edge_index;
        explicit State(int n): engine(n){
            vertex.resize(static_cast<std::size_t>(n));
            if(n > 1) edge_index.reserve(static_cast<std::size_t>(n - 1));
        }
    };

    int _n = 0;
    std::unique_ptr<State> state;

    void check_vertex(int vertex, const char* message) const{
        if(vertex < 0 || _n <= vertex)[[unlikely]] throw std::runtime_error(message);
    }


    void evert_unchecked(int vertex){
        int old_root = state->engine.represented_root(state->vertex[vertex]);
        if(old_root != vertex){
            state->engine.set_represented_root(state->vertex[old_root], false);
            state->engine.set_represented_root(state->vertex[vertex], true);
        }
    }

    void require_connected(int left, int right, const char* message){
        if(!state->engine.connected(state->vertex[left], state->vertex[right]))[[unlikely]]{
            throw std::runtime_error(message);
        }
    }

    S path_prod_checked(int left, int right, const char* range_error, const char* disconnected_error){
        check_vertex(left, range_error);
        check_vertex(right, range_error);
        require_connected(left, right, disconnected_error);
        return state->engine.path_product(state->vertex[left], state->vertex[right]);
    }

public:
    explicit LazyTopTree(int n = (MAX_SIZE < 0 ? 0 : MAX_SIZE)): _n(n), state(nullptr){
        if(n < 0 || (MAX_SIZE >= 0 && MAX_SIZE < n))[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (constructor).");
        }
        state = std::make_unique<State>(_n);
        for(int vertex = 0; vertex < _n; ++vertex){
            state->vertex[vertex] = state->engine.create_vertex(MonoidActLen.e(), vertex);
        }
    }

    explicit LazyTopTree(const std::vector<S>& values):
        LazyTopTree(cpplib_detail::checked_int_size(values.size())){
        if(values.size() > static_cast<std::size_t>(MAX_SIZE))[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (constructor).");
        }
        for(int vertex = 0; vertex < _n; ++vertex){
            state->engine.set_vertex(state->vertex[vertex], values[static_cast<std::size_t>(vertex)]);
        }
    }

    LazyTopTree(const LazyTopTree&) = delete;
    LazyTopTree& operator=(const LazyTopTree&) = delete;
    LazyTopTree(LazyTopTree&&) = default;
    LazyTopTree& operator=(LazyTopTree&&) = default;

    int size() const{ return _n; }

    void evert(int vertex){
        check_vertex(vertex, "library assertion fault: range violation (evert).");
        evert_unchecked(vertex);
    }

    int root(int vertex){
        check_vertex(vertex, "library assertion fault: range violation (root).");
        int result = state->engine.represented_root(state->vertex[vertex]);
        if(result == -1)[[unlikely]]{
            throw std::runtime_error("library assertion fault: represented root is missing.");
        }
        return result;
    }

    bool connected(int left, int right){
        check_vertex(left, "library assertion fault: range violation (connected).");
        check_vertex(right, "library assertion fault: range violation (connected).");
        return state->engine.connected(state->vertex[left], state->vertex[right]);
    }

    bool link(int left, int right){
        check_vertex(left, "library assertion fault: range violation (link).");
        check_vertex(right, "library assertion fault: range violation (link).");
        if(state->engine.connected(state->vertex[left], state->vertex[right])) return false;
        const auto entry = state->edge_index.insert(top_tree_internal::edge_key(left, right)).first;
        try{
            const int old_root = state->engine.represented_root(state->vertex[left]);
            state->engine.set_represented_root(state->vertex[old_root], false);
            state->engine.link(state->vertex[left], state->vertex[right]);
        }catch(...){
            state->edge_index.erase(entry);
            throw;
        }
        return true;
    }

    bool cut(int left, int right){
        check_vertex(left, "library assertion fault: range violation (cut).");
        check_vertex(right, "library assertion fault: range violation (cut).");
        auto iterator = state->edge_index.find(top_tree_internal::edge_key(left, right));
        if(iterator == state->edge_index.end()) return false;
        int old_root = state->engine.represented_root(state->vertex[left]);
        state->engine.set_represented_root(state->vertex[old_root], false);
        state->engine.cut(state->vertex[left], state->vertex[right]);
        state->edge_index.erase(iterator);
        state->engine.set_represented_root(state->vertex[left], true);
        state->engine.set_represented_root(state->vertex[right], true);
        return true;
    }

    void set(int vertex, const S& value){
        check_vertex(vertex, "library assertion fault: range violation (set).");
        state->engine.set_vertex(state->vertex[vertex], value);
    }

    S get(int vertex){
        check_vertex(vertex, "library assertion fault: range violation (get).");
        return state->engine.get_vertex(state->vertex[vertex]);
    }

    void path_apply(int left, int right, const T& action){
        check_vertex(left, "library assertion fault: range violation (path_apply).");
        check_vertex(right, "library assertion fault: range violation (path_apply).");
        require_connected(left, right, "library assertion fault: disconnected path (path_apply).");
        state->engine.path_apply(state->vertex[left], state->vertex[right], action);
    }

    S path_prod(int left, int right){
        return path_prod_checked(left, right, "library assertion fault: range violation (path_prod).",
            "library assertion fault: disconnected path (path_prod).");
    }

    ClusterStatistics cluster_statistics(int vertex){
        check_vertex(vertex, "library assertion fault: range violation (cluster_statistics).");
        auto source = state->engine.statistics(state->vertex[vertex]);
        return {source.edge, source.compress, source.rake, source.depth};
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_TREE_DYNAMIC_FOREST_LAZY_TOP_TREE_HPP_INCLUDED
