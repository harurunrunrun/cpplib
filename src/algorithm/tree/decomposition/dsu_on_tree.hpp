#ifndef CPPLIB_SRC_ALGORITHM_TREE_DECOMPOSITION_DSU_ON_TREE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_TREE_DECOMPOSITION_DSU_ON_TREE_HPP_INCLUDED

#include "../../../structure/array/static_or_vector.hpp"

#include <algorithm>
#include <array>
#include <limits>
#include <functional>
#include <stdexcept>
#include <utility>

template<int MAX_SIZE = -1>
class DsuOnTree{
    static_assert(MAX_SIZE >= -1);

    static constexpr int EDGE_CAPACITY =
        MAX_SIZE == 0 ? 0 : MAX_SIZE - 1;

    int _n;
    int _edge_count = 0;
    int _root = -1;
    bool built = false;
    bool traversal_prepared = false;

    cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(EDGE_CAPACITY))> edge_u;
    cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(EDGE_CAPACITY))> edge_v;
    cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE + 1))> offset;
    cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(2 * EDGE_CAPACITY))> adjacency;

    cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> parent_vertex;
    cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> subtree_size_vertex;
    cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> heavy_child_vertex;
    cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> tin_vertex;
    cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> tout_vertex;
    cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> preorder_vertices;

    cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> postorder_vertices;

    // Scratch space for building without recursion, including on a path.
    cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE))> stack_vertex;

    void check_vertex(int vertex, const char* message) const{
        if(vertex < 0 || _n <= vertex)[[unlikely]]{
            throw std::runtime_error(message);
        }
    }

    void require_built(const char* message) const{
        if(!built)[[unlikely]]{
            throw std::runtime_error(message);
        }
    }

    template<class Callback>
    static void call_vertex(Callback& callback, int vertex){
        std::invoke(callback, vertex);
    }

    void prepare_traversal(){
        if(traversal_prepared || _n == 0) return;
        int light_edge_count = 0;
        for(int vertex = 0; vertex < _n; ++vertex){
            const int first = offset[vertex], last = offset[vertex + 1];
            offset[vertex] = light_edge_count;
            for(int edge = first; edge < last; ++edge){
                const int child = adjacency[edge];
                if(parent_vertex[child] == vertex && heavy_child_vertex[vertex] != child){
                    adjacency[light_edge_count++] = child;
                }
            }
        }
        offset[_n] = light_edge_count;

        // Reverse a heavy-first traversal to process light children before the heavy child.
        int order_size = _n;
        stack_vertex[0] = _root;
        int stack_size = 1;
        while(stack_size > 0){
            const int vertex = stack_vertex[--stack_size];
            postorder_vertices[--order_size] = vertex;
            for(int edge = offset[vertex]; edge < offset[vertex + 1]; ++edge){
                stack_vertex[stack_size++] = adjacency[edge];
            }
            const int heavy = heavy_child_vertex[vertex];
            if(heavy != -1) stack_vertex[stack_size++] = heavy;
        }
        traversal_prepared = true;
    }

    template<class Add, class Finish, class Answer>
    void visit_sacks(Add& add, Finish finish, Answer& answer) const{
        for(int i = 0; i < _n; ++i){
            const int vertex = postorder_vertices[i];
            for(int edge = offset[vertex]; edge < offset[vertex + 1]; ++edge){
                const int child = adjacency[edge];
                for(int order = tin_vertex[child]; order < tout_vertex[child]; ++order){
                    call_vertex(add, preorder_vertices[order]);
                }
            }
            call_vertex(add, vertex);
            call_vertex(answer, vertex);
            const int parent = parent_vertex[vertex];
            if(parent == -1 || heavy_child_vertex[parent] != vertex){
                call_vertex(finish, vertex);
            }
        }
    }

public:
    explicit DsuOnTree(int n = (MAX_SIZE < 0 ? 0 : MAX_SIZE)) : _n(n){
        if(n < 0 || (MAX_SIZE >= 0 && MAX_SIZE < n))[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (constructor)."
            );
        }
        if(_n > std::numeric_limits<int>::max() / 2)
            throw std::length_error("tree tables exceed int index range");
        edge_u.resize(static_cast<std::size_t>(std::max(0, _n - 1)));
        edge_v.resize(static_cast<std::size_t>(std::max(0, _n - 1)));
        offset.resize(static_cast<std::size_t>(_n + 1));
        adjacency.resize(static_cast<std::size_t>(2 * std::max(0, _n - 1)));
        parent_vertex.resize(static_cast<std::size_t>(_n));
        subtree_size_vertex.resize(static_cast<std::size_t>(_n));
        heavy_child_vertex.resize(static_cast<std::size_t>(_n));
        tin_vertex.resize(static_cast<std::size_t>(_n));
        tout_vertex.resize(static_cast<std::size_t>(_n));
        preorder_vertices.resize(static_cast<std::size_t>(_n));
        stack_vertex.resize(static_cast<std::size_t>(_n));
        postorder_vertices.resize(static_cast<std::size_t>(_n));
    }

    int size() const{
        return _n;
    }

    int edge_count() const{
        return _edge_count;
    }

    void add_edge(int u, int v){
        check_vertex(
            u,
            "library assertion fault: range violation (add_edge)."
        );
        check_vertex(
            v,
            "library assertion fault: range violation (add_edge)."
        );
        if(_edge_count == (MAX_SIZE < 0 ? std::max(0, _n - 1) : EDGE_CAPACITY))[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: capacity exceeded (add_edge)."
            );
        }
        edge_u[static_cast<std::size_t>(_edge_count)] = u;
        edge_v[static_cast<std::size_t>(_edge_count)] = v;
        ++_edge_count;
        built = false;
    }

    void build(int root = 0){
        built = false;
        traversal_prepared = false;
        if(_n == 0){
            if(_edge_count != 0)[[unlikely]]{
                throw std::runtime_error(
                    "library assertion fault: graph is not a tree (build)."
                );
            }
            _root = -1;
            built = true;
            return;
        }

        check_vertex(
            root,
            "library assertion fault: range violation (build)."
        );
        if(_edge_count != _n - 1)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: graph is not a tree (build)."
            );
        }

        std::fill_n(offset.begin(), _n + 1, 0);
        for(int edge = 0; edge < _edge_count; ++edge){
            ++offset[static_cast<std::size_t>(
                edge_u[static_cast<std::size_t>(edge)] + 1
            )];
            ++offset[static_cast<std::size_t>(
                edge_v[static_cast<std::size_t>(edge)] + 1
            )];
        }
        for(int vertex = 0; vertex < _n; ++vertex){
            offset[static_cast<std::size_t>(vertex + 1)] +=
                offset[static_cast<std::size_t>(vertex)];
        }

        std::copy_n(offset.begin(), _n, stack_vertex.begin());
        for(int edge = 0; edge < _edge_count; ++edge){
            const int u = edge_u[static_cast<std::size_t>(edge)];
            const int v = edge_v[static_cast<std::size_t>(edge)];
            adjacency[static_cast<std::size_t>(
                stack_vertex[static_cast<std::size_t>(u)]++
            )] = v;
            adjacency[static_cast<std::size_t>(
                stack_vertex[static_cast<std::size_t>(v)]++
            )] = u;
        }

        std::fill_n(parent_vertex.begin(), _n, -2);
        std::fill_n(subtree_size_vertex.begin(), _n, 1);
        std::fill_n(heavy_child_vertex.begin(), _n, -1);

        _root = root;
        parent_vertex[static_cast<std::size_t>(root)] = -1;
        int order_size = 0;
        int stack_size = 1;
        stack_vertex[0] = root;
        while(stack_size > 0){
            const int vertex = stack_vertex[static_cast<std::size_t>(--stack_size)];
            tin_vertex[static_cast<std::size_t>(vertex)] = order_size;
            preorder_vertices[static_cast<std::size_t>(order_size++)] = vertex;

            for(int index = offset[static_cast<std::size_t>(vertex)];
                index < offset[static_cast<std::size_t>(vertex + 1)];
                ++index){
                const int to = adjacency[static_cast<std::size_t>(index)];
                if(to == parent_vertex[static_cast<std::size_t>(vertex)]){
                    continue;
                }
                if(parent_vertex[static_cast<std::size_t>(to)] != -2)[[unlikely]]{
                    throw std::runtime_error(
                        "library assertion fault: graph is not a tree (build)."
                    );
                }
                parent_vertex[static_cast<std::size_t>(to)] = vertex;
                stack_vertex[static_cast<std::size_t>(stack_size++)] = to;
            }
        }
        if(order_size != _n)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: graph is not connected (build)."
            );
        }

        for(int order = _n - 1; order >= 0; --order){
            const int vertex = preorder_vertices[order];
            const int size = subtree_size_vertex[vertex];
            tout_vertex[vertex] = tin_vertex[vertex] + size;
            const int parent = parent_vertex[vertex];
            if(parent == -1) continue;
            subtree_size_vertex[parent] += size;
            int& heavy = heavy_child_vertex[parent];
            // Reverse preorder visits siblings in their original adjacency order.
            if(heavy == -1 || subtree_size_vertex[heavy] < size) heavy = vertex;
        }

        built = true;
    }

    int root() const{
        require_built(
            "library assertion fault: DsuOnTree is not built (root)."
        );
        return _root;
    }

    int parent(int vertex) const{
        require_built(
            "library assertion fault: DsuOnTree is not built (parent)."
        );
        check_vertex(
            vertex,
            "library assertion fault: range violation (parent)."
        );
        return parent_vertex[static_cast<std::size_t>(vertex)];
    }

    int subtree_size(int vertex) const{
        require_built(
            "library assertion fault: DsuOnTree is not built (subtree_size)."
        );
        check_vertex(
            vertex,
            "library assertion fault: range violation (subtree_size)."
        );
        return subtree_size_vertex[static_cast<std::size_t>(vertex)];
    }

    int heavy_child(int vertex) const{
        require_built(
            "library assertion fault: DsuOnTree is not built (heavy_child)."
        );
        check_vertex(
            vertex,
            "library assertion fault: range violation (heavy_child)."
        );
        return heavy_child_vertex[static_cast<std::size_t>(vertex)];
    }

    int tin(int vertex) const{
        require_built(
            "library assertion fault: DsuOnTree is not built (tin)."
        );
        check_vertex(
            vertex,
            "library assertion fault: range violation (tin)."
        );
        return tin_vertex[static_cast<std::size_t>(vertex)];
    }

    int tout(int vertex) const{
        require_built(
            "library assertion fault: DsuOnTree is not built (tout)."
        );
        check_vertex(
            vertex,
            "library assertion fault: range violation (tout)."
        );
        return tout_vertex[static_cast<std::size_t>(vertex)];
    }

    std::pair<int, int> subtree_range(int vertex) const{
        return {tin(vertex), tout(vertex)};
    }

    int preorder_vertex(int index) const{
        require_built(
            "library assertion fault: DsuOnTree is not built (preorder_vertex)."
        );
        if(index < 0 || _n <= index)[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: range violation (preorder_vertex)."
            );
        }
        return preorder_vertices[static_cast<std::size_t>(index)];
    }

    template<class Add, class Remove, class Answer>
    void run(Add&& add, Remove&& remove, Answer&& answer){
        require_built(
            "library assertion fault: DsuOnTree is not built (run)."
        );
        prepare_traversal();
        visit_sacks(add, [&](int vertex){
            for(int order = tin_vertex[vertex]; order < tout_vertex[vertex]; ++order){
                call_vertex(remove, preorder_vertices[order]);
            }
        }, answer);
    }

    template<class Add, class Reset, class Answer>
    void run_with_reset(Add&& add, Reset&& reset, Answer&& answer){
        require_built(
            "library assertion fault: DsuOnTree is not built (run_with_reset)."
        );
        prepare_traversal();
        visit_sacks(add, [&](int){ std::invoke(reset); }, answer);
    }

};

#endif  // CPPLIB_SRC_ALGORITHM_TREE_DECOMPOSITION_DSU_ON_TREE_HPP_INCLUDED
