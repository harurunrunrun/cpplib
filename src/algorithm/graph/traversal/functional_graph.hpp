#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_TRAVERSAL_FUNCTIONAL_GRAPH_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_TRAVERSAL_FUNCTIONAL_GRAPH_HPP_INCLUDED

#include "../../../structure/array/static_or_vector.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <span>
#include <stdexcept>
#include <vector>

template<int MAX_SIZE = -1>
struct FunctionalGraph{
    static_assert(MAX_SIZE >= -1);

private:
    using VertexArray = cpplib_detail::StaticOrVector<int, MAX_SIZE>;

    int _size = 0;
    int _component_count = 0;
    int _cycle_vertex_count = 0;
    bool _shallow = false;
    VertexArray _successor, _component, _distance_to_cycle, _cycle_entry;
    VertexArray _cycle_position, _cycle_length, _component_size, _cycle_vertices;
    cpplib_detail::StaticOrVector<int, (MAX_SIZE < 0 ? -1 : static_cast<std::ptrdiff_t>(MAX_SIZE) + 1)> _cycle_offset;
    VertexArray _chain_head, _chain_index, _chain_vertices;
    VertexArray _work_indegree, _work_order;

    void check_vertex(int v, const char* message) const{
        if(v < 0 || _size <= v)[[unlikely]] throw std::runtime_error(message);
    }

    void check_component(int id, const char* message) const{
        if(id < 0 || _component_count <= id)[[unlikely]] throw std::runtime_error(message);
    }

    template<class Getter>
    void build_impl(int n, Getter get_successor){
        if(n < 0 || (MAX_SIZE >= 0 && MAX_SIZE < n))[[unlikely]]{
            throw std::runtime_error(
                "library assertion fault: capacity violation (FunctionalGraph::build)."
            );
        }
        for(int v = 0; v < n; ++v){
            const int to = get_successor(v);
            if(to < 0 || n <= to)[[unlikely]]{
                throw std::runtime_error(
                    "library assertion fault: range violation (FunctionalGraph::build)."
                );
            }
        }
        const auto length = static_cast<std::size_t>(n);
        for(auto* values: {&_successor, &_component, &_distance_to_cycle, &_cycle_entry,
                          &_cycle_position, &_cycle_length, &_component_size, &_cycle_vertices,
                          &_chain_head, &_chain_index, &_chain_vertices, &_work_indegree, &_work_order}){
            values->ensure(length);
        }
        _cycle_offset.ensure(length + 1);
        _size = n;

        for(int v = 0; v < n; ++v){
            _successor[static_cast<std::size_t>(v)] = get_successor(v);
            _work_indegree[static_cast<std::size_t>(v)] = 0;
            _component[static_cast<std::size_t>(v)] = -1;
        }
        for(int v = 0; v < n; ++v){
            ++_work_indegree[static_cast<std::size_t>(
                _successor[static_cast<std::size_t>(v)]
            )];
        }

        int removed_count = 0;
        for(int v = 0; v < n; ++v){
            if(_work_indegree[static_cast<std::size_t>(v)] == 0){
                _work_order[static_cast<std::size_t>(removed_count++)] = v;
            }
        }
        for(int head = 0; head < removed_count; ++head){
            const int v = _work_order[static_cast<std::size_t>(head)];
            const int to = _successor[static_cast<std::size_t>(v)];
            if(--_work_indegree[static_cast<std::size_t>(to)] == 0){
                _work_order[static_cast<std::size_t>(removed_count++)] = to;
            }
        }

        _component_count = 0;
        _cycle_vertex_count = 0;
        _cycle_offset[0] = 0;
        for(int start = 0; start < n; ++start){
            if(_work_indegree[static_cast<std::size_t>(start)] == 0 ||
               _component[static_cast<std::size_t>(start)] != -1){
                continue;
            }
            const int id = _component_count++;
            _component_size[static_cast<std::size_t>(id)] = 0;
            int v = start;
            int position = 0;
            do{
                _component[static_cast<std::size_t>(v)] = id;
                _distance_to_cycle[static_cast<std::size_t>(v)] = 0;
                _cycle_entry[static_cast<std::size_t>(v)] = v;
                _cycle_position[static_cast<std::size_t>(v)] = position++;
                _cycle_vertices[static_cast<std::size_t>(_cycle_vertex_count++)] = v;
                ++_component_size[static_cast<std::size_t>(id)];
                v = _successor[static_cast<std::size_t>(v)];
            }while(v != start);
            _cycle_offset[static_cast<std::size_t>(id + 1)] = _cycle_vertex_count;
            const int length = position;
            for(int i = _cycle_offset[static_cast<std::size_t>(id)];
                i < _cycle_vertex_count;
                ++i){
                _cycle_length[static_cast<std::size_t>(
                    _cycle_vertices[static_cast<std::size_t>(i)]
                )] = length;
            }
        }

        int max_depth = 0;
        for(int i = removed_count - 1; 0 <= i; --i){
            const int v = _work_order[static_cast<std::size_t>(i)];
            const int to = _successor[static_cast<std::size_t>(v)];
            const int id = _component[static_cast<std::size_t>(to)];
            _component[static_cast<std::size_t>(v)] = id;
            _distance_to_cycle[static_cast<std::size_t>(v)] =
                _distance_to_cycle[static_cast<std::size_t>(to)] + 1;
            max_depth = std::max(max_depth, _distance_to_cycle[v]);
            _cycle_entry[static_cast<std::size_t>(v)] =
                _cycle_entry[static_cast<std::size_t>(to)];
            _cycle_position[static_cast<std::size_t>(v)] = -1;
            _cycle_length[static_cast<std::size_t>(v)] =
                _cycle_length[static_cast<std::size_t>(to)];
            ++_component_size[static_cast<std::size_t>(id)];
        }

        // A fixed number of jump rows fits in the chain and DFS work arrays.
        const std::array<VertexArray*, 6> rows{
            &_successor, &_chain_head, &_chain_index, &_chain_vertices, &_work_indegree, &_work_order
        };
        _shallow = max_depth <= (1 << rows.size());
        if(_shallow){
            const int levels = std::bit_width(static_cast<unsigned>(std::max(0, max_depth - 1)));
            for(int level = 1; level < levels; ++level){
                auto& row = *rows[level];
                const auto& previous = *rows[level - 1];
                for(int v = 0; v < n; ++v) row[v] = previous[previous[v]];
            }
            return;
        }
        // The peel order visits every tree vertex after all of its children.
        // Reuse indegrees for subtree sizes and chain heads for heavy children.
        std::fill_n(_work_indegree.begin(), n, 1);
        std::fill_n(_chain_head.begin(), n, -1);
        std::fill_n(_chain_index.begin(), n, -1);
        for(int i = 0; i < removed_count; ++i){
            const int v = _work_order[i];
            const int parent = _successor[v];
            _work_indegree[parent] += _work_indegree[v];
            int& heavy = _chain_head[parent];
            if(heavy == -1 || _work_indegree[heavy] < _work_indegree[v]) heavy = v;
        }

        int index = 0;
        for(int i = removed_count; i-- > 0;){
            const int head = _work_order[i];
            if(_chain_index[head] != -1) continue;
            for(int v = head; v != -1;){
                const int next = _chain_head[v];
                _chain_head[v] = head;
                _chain_index[v] = index;
                _chain_vertices[index++] = v;
                v = next;
            }
        }
    }

public:
    FunctionalGraph() = default;

    explicit FunctionalGraph(const std::vector<int>& successor){
        build(successor);
    }

    template<std::size_t N>
    explicit FunctionalGraph(const std::array<int, N>& successor){
        static_assert(N <= static_cast<std::size_t>(MAX_SIZE));
        build(successor);
    }

    void build(const std::vector<int>& successor){
        build_impl(cpplib_detail::checked_int_size(successor.size()), [&](int v){
            return successor[static_cast<std::size_t>(v)];
        });
    }

    template<std::size_t N>
    void build(const std::array<int, N>& successor){
        static_assert(N <= static_cast<std::size_t>(MAX_SIZE));
        build_impl(static_cast<int>(N), [&](int v){
            return successor[static_cast<std::size_t>(v)];
        });
    }

    int size() const{
        return _size;
    }

    bool empty() const{
        return _size == 0;
    }

    int component_count() const{
        return _component_count;
    }

    int successor(int v) const{
        check_vertex(v, "library assertion fault: range violation (FunctionalGraph::successor).");
        return _successor[static_cast<std::size_t>(v)];
    }

    int component_id(int v) const{
        check_vertex(v, "library assertion fault: range violation (FunctionalGraph::component_id).");
        return _component[static_cast<std::size_t>(v)];
    }

    int cycle_id(int v) const{
        return component_id(v);
    }

    bool on_cycle(int v) const{
        check_vertex(v, "library assertion fault: range violation (FunctionalGraph::on_cycle).");
        return _distance_to_cycle[static_cast<std::size_t>(v)] == 0;
    }

    int distance_to_cycle(int v) const{
        check_vertex(
            v,
            "library assertion fault: range violation (FunctionalGraph::distance_to_cycle)."
        );
        return _distance_to_cycle[static_cast<std::size_t>(v)];
    }

    int cycle_entry(int v) const{
        check_vertex(v, "library assertion fault: range violation (FunctionalGraph::cycle_entry).");
        return _cycle_entry[static_cast<std::size_t>(v)];
    }

    int cycle_position(int v) const{
        check_vertex(
            v,
            "library assertion fault: range violation (FunctionalGraph::cycle_position)."
        );
        return _cycle_position[static_cast<std::size_t>(v)];
    }

    int cycle_length(int v) const{
        check_vertex(v, "library assertion fault: range violation (FunctionalGraph::cycle_length).");
        return _cycle_length[static_cast<std::size_t>(v)];
    }

    int orbit_size(int v) const{
        check_vertex(v, "library assertion fault: range violation (FunctionalGraph::orbit_size).");
        return _distance_to_cycle[static_cast<std::size_t>(v)] +
            _cycle_length[static_cast<std::size_t>(v)];
    }

    int component_size(int id) const{
        check_component(
            id,
            "library assertion fault: range violation (FunctionalGraph::component_size)."
        );
        return _component_size[static_cast<std::size_t>(id)];
    }

    int cycle_size(int id) const{
        check_component(id, "library assertion fault: range violation (FunctionalGraph::cycle_size).");
        return _cycle_offset[static_cast<std::size_t>(id + 1)] -
            _cycle_offset[static_cast<std::size_t>(id)];
    }

    std::span<const int> cycle(int id) const{
        check_component(id, "library assertion fault: range violation (FunctionalGraph::cycle).");
        const int begin = _cycle_offset[static_cast<std::size_t>(id)];
        return std::span<const int>(
            _cycle_vertices.data() + begin,
            static_cast<std::size_t>(cycle_size(id))
        );
    }

    int jump(int v, unsigned long long step) const{
        check_vertex(v, "library assertion fault: range violation (FunctionalGraph::jump).");
        if(step == 0) return v;
        const int depth = _distance_to_cycle[v];
        if(step < static_cast<unsigned long long>(depth)){
            if(_shallow){
                const std::array<const VertexArray*, 6> rows{
                    &_successor, &_chain_head, &_chain_index, &_chain_vertices, &_work_indegree, &_work_order
                };
                for(; step != 0; step &= step - 1) v = (*rows[std::countr_zero(step)])[v];
                return v;
            }
            const int target_depth = depth - static_cast<int>(step);
            while(_distance_to_cycle[_chain_head[v]] > target_depth){
                v = _successor[_chain_head[v]];
            }
            return _chain_vertices[_chain_index[v] - (_distance_to_cycle[v] - target_depth)];
        }
        step -= static_cast<unsigned long long>(depth);
        const int entry = _cycle_entry[v];
        const auto length = static_cast<unsigned long long>(_cycle_length[entry]);
        if(step == 0 || length == 1) return entry;
        const int id = _component[entry];
        const auto position = (static_cast<unsigned long long>(
            _cycle_position[static_cast<std::size_t>(entry)]
        ) + step % length) % length;
        return _cycle_vertices[
            static_cast<std::size_t>(_cycle_offset[static_cast<std::size_t>(id)])
                + static_cast<std::size_t>(position)
        ];
    }

    long long steps_to(int from, int to) const{
        check_vertex(from, "library assertion fault: range violation (FunctionalGraph::steps_to).");
        check_vertex(to, "library assertion fault: range violation (FunctionalGraph::steps_to).");
        if(_component[static_cast<std::size_t>(from)] !=
           _component[static_cast<std::size_t>(to)]){
            return -1;
        }
        if(_distance_to_cycle[static_cast<std::size_t>(to)] != 0){
            const int difference = _distance_to_cycle[static_cast<std::size_t>(from)] -
                _distance_to_cycle[static_cast<std::size_t>(to)];
            if(difference < 0 || jump(from, static_cast<unsigned long long>(difference)) != to){
                return -1;
            }
            return difference;
        }

        const int entry = _cycle_entry[static_cast<std::size_t>(from)];
        const int length = _cycle_length[static_cast<std::size_t>(from)];
        int around = _cycle_position[static_cast<std::size_t>(to)] -
            _cycle_position[static_cast<std::size_t>(entry)];
        if(around < 0) around += length;
        return static_cast<long long>(_distance_to_cycle[static_cast<std::size_t>(from)]) + around;
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_TRAVERSAL_FUNCTIONAL_GRAPH_HPP_INCLUDED
