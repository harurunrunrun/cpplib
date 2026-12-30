#ifndef CPPLIB_SRC_APPROXIMATE_GRAPH_FIDUCCIA_MATTHEYSES_HPP_INCLUDED
#define CPPLIB_SRC_APPROXIMATE_GRAPH_FIDUCCIA_MATTHEYSES_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>
#include <vector>

#include "graph_partition.hpp"

namespace approximate::graph {
namespace detail {

// Each unlocked vertex stays on its original side until it is removed.
// Its position in that side's heap allows both increases and decreases in place.
class FmQueues {
    const std::vector<long double>& gain;
    const std::vector<unsigned char>& side;
    std::array<std::vector<std::size_t>, 2> heaps;
    std::vector<std::size_t> position;

    void place(std::vector<std::size_t>& heap, std::size_t index, std::size_t vertex){
        heap[index] = vertex;
        position[vertex] = index;
    }

    void sift_down(std::vector<std::size_t>& heap, std::size_t index, std::size_t vertex){
        while(index < heap.size() / 2){
            std::size_t child = 2 * index + 1;
            if(child + 1 < heap.size() && better(heap[child + 1], heap[child])) ++child;
            if(!better(heap[child], vertex)) break;
            place(heap, index, heap[child]);
            index = child;
        }
        place(heap, index, vertex);
    }

public:
    FmQueues(
        const std::vector<long double>& gains,
        const std::vector<unsigned char>& sides,
        const std::array<std::size_t, 2>& count
    ) : gain(gains), side(sides), position(gains.size()){
        heaps[0].reserve(count[0]);
        heaps[1].reserve(count[1]);
        for(std::size_t v = 0; v < gain.size(); ++v) heaps[side[v]].push_back(v);
        for(auto& heap : heaps){
            std::make_heap(heap.begin(), heap.end(), [&](std::size_t a, std::size_t b){
                return better(b, a);
            });
            for(std::size_t i = 0; i < heap.size(); ++i) position[heap[i]] = i;
        }
    }

    bool better(std::size_t a, std::size_t b) const {
        if(gain[a] != gain[b]) return gain[a] > gain[b];
        return a < b;
    }

    bool locked(std::size_t vertex) const {
        return position[vertex] == gain.size();
    }

    std::size_t top(unsigned char source) const {
        return heaps[source].empty() ? gain.size() : heaps[source].front();
    }

    void pop(unsigned char source){
        auto& heap = heaps[source];
        position[heap.front()] = gain.size();
        const std::size_t last = heap.back();
        heap.pop_back();
        if(!heap.empty()) sift_down(heap, 0, last);
    }

    void update(std::size_t vertex, bool increased){
        auto& heap = heaps[side[vertex]];
        std::size_t index = position[vertex];
        if(!increased){
            sift_down(heap, index, vertex);
            return;
        }
        while(index != 0){
            const std::size_t parent = (index - 1) / 2;
            if(!better(vertex, heap[parent])) break;
            place(heap, index, heap[parent]);
            index = parent;
        }
        place(heap, index, vertex);
    }
};

[[nodiscard]] inline bool fm_move_is_feasible(
    const std::array<std::size_t, 2>& count,
    unsigned char source,
    std::size_t maximum_imbalance
){
    if(count[source] == 0) return false;
    std::array<std::size_t, 2> next = count;
    --next[source];
    ++next[source ^ 1U];
    const std::size_t difference = next[0] > next[1] ? next[0] - next[1] : next[1] - next[0];
    return difference <= maximum_imbalance;
}

[[nodiscard]] inline BipartitionResult fm_refine(
    const WeightedUndirectedGraph& graph,
    std::vector<unsigned char> initial_side,
    std::size_t maximum_imbalance,
    std::size_t maximum_passes
){
    const std::size_t vertex_count = graph.adjacency.size();
    validate_partition(initial_side, vertex_count);
    validate_maximum_imbalance(vertex_count, maximum_imbalance);
    if(partition_imbalance(initial_side) > maximum_imbalance){
        throw std::invalid_argument("initial partition exceeds the maximum imbalance");
    }
    std::vector<unsigned char> side = std::move(initial_side);
    if(vertex_count < 2 || graph.total_edge_weight == 0.0L || maximum_passes == 0){
        return make_bipartition_result(graph, std::move(side));
    }

    for(std::size_t pass = 0; pass < maximum_passes; ++pass){
        const std::vector<unsigned char> pass_start = side;
        std::array<std::size_t, 2> count{0, 0};
        for(const unsigned char value : side) ++count[value];
        std::vector<long double> gain(vertex_count, 0.0L);
        for(std::size_t vertex = 0; vertex < vertex_count; ++vertex){
            for(const WeightedNeighbor& neighbor : graph.adjacency[vertex]){
                gain[vertex] += side[vertex] == side[neighbor.vertex]
                    ? -neighbor.normalized_weight
                    : neighbor.normalized_weight;
            }
        }
        FmQueues queues(gain, side, count);
        std::vector<std::size_t> moves;
        std::vector<long double> move_gains;
        moves.reserve(vertex_count);
        move_gains.reserve(vertex_count);

        for(std::size_t step = 0; step < vertex_count; ++step){
            std::size_t vertex = vertex_count;
            for(unsigned char candidate_source = 0; candidate_source < 2; ++candidate_source){
                if(!fm_move_is_feasible(count, candidate_source, maximum_imbalance)) continue;
                const std::size_t candidate = queues.top(candidate_source);
                if(candidate != vertex_count && (vertex == vertex_count || queues.better(candidate, vertex))){
                    vertex = candidate;
                }
            }
            if(vertex == vertex_count) break;
            const unsigned char source = side[vertex];
            queues.pop(source);
            moves.push_back(vertex);
            move_gains.push_back(gain[vertex]);
            --count[source];
            ++count[source ^ 1U];
            side[vertex] = static_cast<unsigned char>(source ^ 1U);

            for(const WeightedNeighbor& neighbor : graph.adjacency[vertex]){
                if(queues.locked(neighbor.vertex)) continue;
                const bool same_side = side[neighbor.vertex] == source;
                gain[neighbor.vertex] += same_side
                    ? 2.0L * neighbor.normalized_weight
                    : -2.0L * neighbor.normalized_weight;
                queues.update(neighbor.vertex, same_side);
            }
        }

        long double cumulative_gain = 0.0L;
        long double best_cumulative_gain = 0.0L;
        std::size_t best_prefix = 0;
        for(std::size_t index = 0; index < move_gains.size(); ++index){
            cumulative_gain += move_gains[index];
            if(cumulative_gain > best_cumulative_gain){
                best_cumulative_gain = cumulative_gain;
                best_prefix = index + 1;
            }
        }
        side = pass_start;
        if(best_prefix == 0) break;
        for(std::size_t index = 0; index < best_prefix; ++index) side[moves[index]] ^= 1U;
        if(normalized_cut_weight(graph, side) >= normalized_cut_weight(graph, pass_start)){
            side = pass_start;
            break;
        }
    }
    return make_bipartition_result(graph, std::move(side));
}

}  // namespace detail

[[nodiscard]] inline BipartitionResult fiduccia_mattheyses(
    std::size_t vertex_count,
    const std::vector<WeightedUndirectedEdge>& edges,
    std::vector<unsigned char> initial_side,
    std::size_t maximum_imbalance = 2,
    std::size_t maximum_passes = 20
){
    const detail::WeightedUndirectedGraph graph = detail::make_weighted_undirected_graph(vertex_count, edges);
    return detail::fm_refine(graph, std::move(initial_side), maximum_imbalance, maximum_passes);
}

[[nodiscard]] inline BipartitionResult fiduccia_mattheyses(
    std::size_t vertex_count,
    const std::vector<WeightedUndirectedEdge>& edges,
    std::size_t maximum_imbalance = 2,
    std::size_t maximum_passes = 20
){
    detail::validate_maximum_imbalance(vertex_count, maximum_imbalance);
    return fiduccia_mattheyses(
        vertex_count, edges, balanced_bipartition(vertex_count), maximum_imbalance, maximum_passes
    );
}

}  // namespace approximate::graph

#endif  // CPPLIB_SRC_APPROXIMATE_GRAPH_FIDUCCIA_MATTHEYSES_HPP_INCLUDED
