#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_TRAVERSAL_TOPOLOGICAL_SORT_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_TRAVERSAL_TOPOLOGICAL_SORT_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <functional>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../../structure/bit/packed_index_set.hpp"

struct TopologicalSortResult{
    std::vector<int> order;
    bool is_dag;
};

namespace topological_sort_internal{

inline void validate_vertex(int to, int n){
    if(to < 0 || n <= to)[[unlikely]]{
        throw std::runtime_error("library assertion fault: range violation (topological_sort).");
    }
}

class ReadyVertices{
    int n;
    std::vector<int> heap;
    std::optional<cpplib_detail::PackedIndexSet> bits;

public:
    explicit ReadyVertices(int n_): n(n_){}

    void push(int vertex){
        if(bits){
            bits->set(vertex, true);
            return;
        }
        heap.push_back(vertex);
        std::push_heap(heap.begin(), heap.end(), std::greater<int>{});
        if(heap.size() == 64){
            bits.emplace(n);
            for(int ready: heap) bits->set(ready, true);
            heap.clear();
        }
    }

    int pop(int last_ready){
        if(!bits && heap.empty()) return last_ready;
        if(last_ready != n) push(last_ready);
        if(bits){
            const int next = bits->next(0);
            if(next != n) bits->set(next, false);
            return next;
        }
        std::pop_heap(heap.begin(), heap.end(), std::greater<int>{});
        const int next = heap.back();
        heap.pop_back();
        return next;
    }
};

} // namespace topological_sort_internal

inline TopologicalSortResult topological_sort(const std::vector<std::vector<int>>& graph){
    const int n = static_cast<int>(graph.size());

    TopologicalSortResult result;
    result.order.resize(static_cast<std::size_t>(n));
    result.is_dag = true;

    int remaining = n;
    std::vector<unsigned char> state(static_cast<std::size_t>(n), 0);
    std::vector<std::pair<int, int>> stack;
    stack.reserve(static_cast<std::size_t>(n));
    for(int start = 0; start < n; start++){
        if(state[static_cast<std::size_t>(start)] != 0) continue;
        state[static_cast<std::size_t>(start)] = 1;
        stack.emplace_back(start, 0);

        while(!stack.empty()){
            int vertex = stack.back().first;
            int& next_edge = stack.back().second;
            const auto& edges = graph[static_cast<std::size_t>(vertex)];
            if(next_edge == static_cast<int>(edges.size())){
                state[static_cast<std::size_t>(vertex)] = 2;
                result.order[--remaining] = vertex;
                stack.pop_back();
                continue;
            }

            int to = edges[static_cast<std::size_t>(next_edge++)];
            topological_sort_internal::validate_vertex(to, n);
            unsigned char to_state = state[static_cast<std::size_t>(to)];
            if(to_state == 0){
                state[static_cast<std::size_t>(to)] = 1;
                stack.emplace_back(to, 0);
            }else if(to_state == 1){
                result.is_dag = false;
            }
        }
    }

    return result;
}

inline TopologicalSortResult lexicographical_topological_sort(
    const std::vector<std::vector<int>>& graph
){
    const int n = static_cast<int>(graph.size());

    std::vector<std::size_t> indegree(static_cast<std::size_t>(n));
    for(const auto& edges: graph){
        for(int to: edges){
            topological_sort_internal::validate_vertex(to, n);
            ++indegree[static_cast<std::size_t>(to)];
        }
    }
    topological_sort_internal::ReadyVertices queue(n);
    for(int vertex = 0; vertex < n; vertex++){
        if(indegree[static_cast<std::size_t>(vertex)] == 0) queue.push(vertex);
    }

    TopologicalSortResult result;
    result.order.reserve(static_cast<std::size_t>(n));
    int last_ready = n;
    for(int vertex = queue.pop(last_ready); vertex != n; vertex = queue.pop(last_ready)){
        result.order.push_back(vertex);
        last_ready = n;
        for(int to: graph[static_cast<std::size_t>(vertex)]){
            if(--indegree[static_cast<std::size_t>(to)] == 0){
                if(last_ready != n) queue.push(last_ready);
                last_ready = to;
            }
        }
    }
    result.is_dag = static_cast<int>(result.order.size()) == n;
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_TRAVERSAL_TOPOLOGICAL_SORT_HPP_INCLUDED
