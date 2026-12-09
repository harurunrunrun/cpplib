#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SPECIALIZED_STRUCTURAL_ANALYSIS_PLANARITY_TEST_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SPECIALIZED_STRUCTURAL_ANALYSIS_PLANARITY_TEST_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace planarity_test_internal{

template<class Entry, class Key>
void radix_sort_unsigned_64(std::vector<Entry>& entries, Key key){
    if(entries.size() < 2) return;
    std::vector<Entry> buffer(entries.size());
    std::array<std::size_t, 256> count{};
    for(unsigned shift = 0; shift < 64; shift += 8){
        count.fill(0);
        for(const Entry& entry: entries){
            ++count[static_cast<unsigned char>(key(entry) >> shift)];
        }
        std::size_t offset = 0;
        for(std::size_t& size: count){
            const std::size_t current = size;
            size = offset;
            offset += current;
        }
        for(Entry& entry: entries){
            buffer[count[
                static_cast<unsigned char>(key(entry) >> shift)
            ]++] = std::move(entry);
        }
        entries.swap(buffer);
    }
}

struct Interval{
    int low = -1;
    int high = -1;

    bool empty() const noexcept{ return low == -1; }
};

struct ConflictPair{
    Interval left;
    Interval right;

    void swap_sides() noexcept{ std::swap(left, right); }
};

class LeftRightPlanarity{
    struct Edge{
        int first;
        int second;
    };

    struct OrientationFrame{
        int vertex;
        std::size_t next = 0;
        int pending_edge = -1;
    };

    struct TestingFrame{
        int vertex;
        std::size_t next = 0;
        int pending_edge = -1;
        std::size_t pending_position = 0;
    };

    int vertex_count;
    std::vector<Edge> edges;
    std::vector<std::vector<std::pair<int, int>>> adjacency;
    std::vector<std::vector<int>> outgoing;
    std::vector<unsigned char> oriented;
    std::vector<int> height;
    std::vector<int> parent_edge;
    std::vector<int> lowpoint;
    std::vector<int> second_lowpoint;
    std::vector<std::uint32_t> nesting_depth;
    std::vector<int> reference;
    std::vector<int> side;
    std::vector<int> lowpoint_edge;
    std::vector<std::size_t> stack_bottom;
    std::vector<ConflictPair> conflict_stack;

    void finish_orientation_edge(int edge, int from){
        nesting_depth[static_cast<std::size_t>(edge)] =
            2U * static_cast<std::uint32_t>(
                lowpoint[static_cast<std::size_t>(edge)]
            ) + static_cast<std::uint32_t>(
                second_lowpoint[static_cast<std::size_t>(edge)] <
                height[static_cast<std::size_t>(from)]
            );
        const int parent = parent_edge[static_cast<std::size_t>(from)];
        if(parent == -1) return;
        if(lowpoint[static_cast<std::size_t>(edge)] <
           lowpoint[static_cast<std::size_t>(parent)]){
            second_lowpoint[static_cast<std::size_t>(parent)] = std::min(
                lowpoint[static_cast<std::size_t>(parent)],
                second_lowpoint[static_cast<std::size_t>(edge)]
            );
            lowpoint[static_cast<std::size_t>(parent)] =
                lowpoint[static_cast<std::size_t>(edge)];
        }else if(lowpoint[static_cast<std::size_t>(parent)] <
                 lowpoint[static_cast<std::size_t>(edge)]){
            second_lowpoint[static_cast<std::size_t>(parent)] = std::min(
                second_lowpoint[static_cast<std::size_t>(parent)],
                lowpoint[static_cast<std::size_t>(edge)]
            );
        }else{
            second_lowpoint[static_cast<std::size_t>(parent)] = std::min(
                second_lowpoint[static_cast<std::size_t>(parent)],
                second_lowpoint[static_cast<std::size_t>(edge)]
            );
        }
    }

    void orient_component(int root){
        height[static_cast<std::size_t>(root)] = 0;
        std::vector<OrientationFrame> stack{{root, 0, -1}};
        while(!stack.empty()){
            OrientationFrame& frame = stack.back();
            if(frame.pending_edge != -1){
                const int edge = frame.pending_edge;
                frame.pending_edge = -1;
                finish_orientation_edge(edge, frame.vertex);
                continue;
            }
            if(frame.next == adjacency[static_cast<std::size_t>(frame.vertex)].size()){
                stack.pop_back();
                continue;
            }
            const auto [neighbor, edge] =
                adjacency[static_cast<std::size_t>(frame.vertex)][frame.next++];
            if(oriented[static_cast<std::size_t>(edge)]) continue;
            oriented[static_cast<std::size_t>(edge)] = 1;
            edges[static_cast<std::size_t>(edge)] = {frame.vertex, neighbor};
            outgoing[static_cast<std::size_t>(frame.vertex)].push_back(edge);
            lowpoint[static_cast<std::size_t>(edge)] =
                height[static_cast<std::size_t>(frame.vertex)];
            second_lowpoint[static_cast<std::size_t>(edge)] =
                height[static_cast<std::size_t>(frame.vertex)];
            if(height[static_cast<std::size_t>(neighbor)] == -1){
                parent_edge[static_cast<std::size_t>(neighbor)] = edge;
                height[static_cast<std::size_t>(neighbor)] =
                    height[static_cast<std::size_t>(frame.vertex)] + 1;
                frame.pending_edge = edge;
                stack.push_back({neighbor, 0, -1});
            }else{
                lowpoint[static_cast<std::size_t>(edge)] =
                    height[static_cast<std::size_t>(neighbor)];
                finish_orientation_edge(edge, frame.vertex);
            }
        }
    }

    bool interval_conflicts(const Interval& interval, int edge) const{
        return !interval.empty() &&
            lowpoint[static_cast<std::size_t>(interval.high)] >
            lowpoint[static_cast<std::size_t>(edge)];
    }

    int lowest(const ConflictPair& pair) const{
        if(pair.left.empty()){
            return lowpoint[static_cast<std::size_t>(pair.right.low)];
        }
        if(pair.right.empty()){
            return lowpoint[static_cast<std::size_t>(pair.left.low)];
        }
        return std::min(
            lowpoint[static_cast<std::size_t>(pair.left.low)],
            lowpoint[static_cast<std::size_t>(pair.right.low)]
        );
    }

    bool add_constraints(int edge, int parent){
        ConflictPair merged;
        do{
            if(conflict_stack.empty()) return false;
            ConflictPair current = conflict_stack.back();
            conflict_stack.pop_back();
            if(!current.left.empty()) current.swap_sides();
            if(!current.left.empty()) return false;
            if(lowpoint[static_cast<std::size_t>(current.right.low)] >
               lowpoint[static_cast<std::size_t>(parent)]){
                if(merged.right.empty()){
                    merged.right = current.right;
                }else{
                    reference[static_cast<std::size_t>(merged.right.low)] =
                        current.right.high;
                }
                merged.right.low = current.right.low;
            }else{
                reference[static_cast<std::size_t>(current.right.low)] =
                    lowpoint_edge[static_cast<std::size_t>(parent)];
            }
        }while(conflict_stack.size() >
               stack_bottom[static_cast<std::size_t>(edge)]);

        while(!conflict_stack.empty() &&
              (interval_conflicts(conflict_stack.back().left, edge) ||
               interval_conflicts(conflict_stack.back().right, edge))){
            ConflictPair current = conflict_stack.back();
            conflict_stack.pop_back();
            if(interval_conflicts(current.right, edge)) current.swap_sides();
            if(interval_conflicts(current.right, edge)) return false;

            if(!merged.right.empty()){
                reference[static_cast<std::size_t>(merged.right.low)] =
                    current.right.high;
            }
            if(!current.right.empty()) merged.right.low = current.right.low;

            if(merged.left.empty()){
                merged.left = current.left;
            }else if(!current.left.empty()){
                reference[static_cast<std::size_t>(merged.left.low)] =
                    current.left.high;
            }
            if(!current.left.empty()) merged.left.low = current.left.low;
        }
        if(!merged.left.empty() || !merged.right.empty()){
            conflict_stack.push_back(merged);
        }
        return true;
    }

    void remove_back_edges(int edge){
        const int parent_vertex = edges[static_cast<std::size_t>(edge)].first;
        while(!conflict_stack.empty() &&
              lowest(conflict_stack.back()) ==
              height[static_cast<std::size_t>(parent_vertex)]){
            const int left = conflict_stack.back().left.low;
            if(left != -1) side[static_cast<std::size_t>(left)] = -1;
            conflict_stack.pop_back();
        }
        if(!conflict_stack.empty()){
            ConflictPair pair = conflict_stack.back();
            conflict_stack.pop_back();
            while(pair.left.high != -1 &&
                  edges[static_cast<std::size_t>(pair.left.high)].second ==
                  parent_vertex){
                pair.left.high =
                    reference[static_cast<std::size_t>(pair.left.high)];
            }
            if(pair.left.high == -1 && pair.left.low != -1){
                reference[static_cast<std::size_t>(pair.left.low)] =
                    pair.right.low;
                side[static_cast<std::size_t>(pair.left.low)] = -1;
                pair.left.low = -1;
            }
            while(pair.right.high != -1 &&
                  edges[static_cast<std::size_t>(pair.right.high)].second ==
                  parent_vertex){
                pair.right.high =
                    reference[static_cast<std::size_t>(pair.right.high)];
            }
            if(pair.right.high == -1 && pair.right.low != -1){
                reference[static_cast<std::size_t>(pair.right.low)] =
                    pair.left.low;
                side[static_cast<std::size_t>(pair.right.low)] = -1;
                pair.right.low = -1;
            }
            conflict_stack.push_back(pair);
        }

        if(lowpoint[static_cast<std::size_t>(edge)] <
           height[static_cast<std::size_t>(parent_vertex)]){
            const ConflictPair& top = conflict_stack.back();
            const int left_high = top.left.high;
            const int right_high = top.right.high;
            if(left_high != -1 &&
               (right_high == -1 ||
                lowpoint[static_cast<std::size_t>(right_high)] <
                lowpoint[static_cast<std::size_t>(left_high)])){
                reference[static_cast<std::size_t>(edge)] = left_high;
            }else{
                reference[static_cast<std::size_t>(edge)] = right_high;
            }
        }
    }

    bool integrate_testing_edge(
        int vertex,
        std::size_t position,
        int edge
    ){
        if(lowpoint[static_cast<std::size_t>(edge)] >=
           height[static_cast<std::size_t>(vertex)]){
            return true;
        }
        const int parent = parent_edge[static_cast<std::size_t>(vertex)];
        if(position == 0){
            lowpoint_edge[static_cast<std::size_t>(parent)] =
                lowpoint_edge[static_cast<std::size_t>(edge)];
            return true;
        }
        return add_constraints(edge, parent);
    }

    bool test_component(int root){
        conflict_stack.clear();
        std::vector<TestingFrame> stack{{root, 0, -1, 0}};
        while(!stack.empty()){
            TestingFrame& frame = stack.back();
            if(frame.pending_edge != -1){
                const int edge = frame.pending_edge;
                const std::size_t position = frame.pending_position;
                frame.pending_edge = -1;
                if(!integrate_testing_edge(frame.vertex, position, edge)){
                    return false;
                }
                continue;
            }
            if(frame.next == outgoing[static_cast<std::size_t>(frame.vertex)].size()){
                const int parent = parent_edge[static_cast<std::size_t>(frame.vertex)];
                if(parent != -1) remove_back_edges(parent);
                stack.pop_back();
                continue;
            }
            const std::size_t position = frame.next;
            const int edge =
                outgoing[static_cast<std::size_t>(frame.vertex)][frame.next++];
            stack_bottom[static_cast<std::size_t>(edge)] = conflict_stack.size();
            const int next_vertex = edges[static_cast<std::size_t>(edge)].second;
            if(parent_edge[static_cast<std::size_t>(next_vertex)] == edge){
                frame.pending_edge = edge;
                frame.pending_position = position;
                stack.push_back({next_vertex, 0, -1, 0});
            }else{
                lowpoint_edge[static_cast<std::size_t>(edge)] = edge;
                conflict_stack.push_back({{}, {edge, edge}});
                if(!integrate_testing_edge(frame.vertex, position, edge)){
                    return false;
                }
            }
        }
        return true;
    }


    // Resolve the relative sides of the LR constraints, then place the
    // two directed incidences of each edge in cyclic lists at its ends.
    std::vector<std::vector<int>> build_embedding(const std::vector<int>& roots){
        std::vector<int> path;
        for(std::size_t e = 0; e < edges.size(); ++e){
            int current = static_cast<int>(e);
            while(reference[current] != -1){
                path.push_back(current);
                current = reference[current];
            }
            while(!path.empty()){
                const int edge = path.back();
                path.pop_back();
                side[edge] *= side[reference[edge]];
                reference[edge] = -1;
            }
        }
        std::vector<int> order;
        order.reserve(edges.size());
        for(std::size_t e = 0; e < edges.size(); ++e){
            order.push_back(static_cast<int>(e));
        }
        radix_sort_unsigned_64(order, [&](int e){
            const std::int64_t depth =
                static_cast<std::int64_t>(side[e]) * nesting_depth[e];
            return static_cast<std::uint64_t>(depth) ^ (std::uint64_t{1} << 63);
        });
        for(auto& list: outgoing) list.clear();
        for(const int e: order) outgoing[edges[e].first].push_back(e);

        const std::size_t none = std::numeric_limits<std::size_t>::max();
        std::vector<std::size_t> first(vertex_count, none);
        std::vector<std::size_t> next(2 * edges.size(), none);
        std::vector<std::size_t> previous(2 * edges.size(), none);
        std::vector<std::size_t> left(vertex_count, none), right(vertex_count, none);
        auto insert = [&](int v, std::size_t dart, std::size_t after){
            if(first[v] == none){
                first[v] = next[dart] = previous[dart] = dart;
                return;
            }
            const bool at_front = after == none;
            if(at_front) after = previous[first[v]];
            const std::size_t before = next[after];
            next[after] = previous[before] = dart;
            previous[dart] = after;
            next[dart] = before;
            if(at_front) first[v] = dart;
        };
        for(int v = 0; v < vertex_count; ++v){
            std::size_t last = none;
            for(const int e: outgoing[v]){
                const std::size_t dart = 2 * static_cast<std::size_t>(e);
                insert(v, dart, last);
                last = dart;
            }
        }
        struct Frame{
            int vertex;
            std::size_t position;
        };
        std::vector<Frame> stack;
        for(const int root: roots){
            stack.push_back({root, 0});
            while(!stack.empty()){
                Frame& frame = stack.back();
                const int v = frame.vertex;
                if(frame.position == outgoing[v].size()){
                    stack.pop_back();
                    continue;
                }
                const int e = outgoing[v][frame.position++];
                const int w = edges[e].second;
                const std::size_t dart = 2 * static_cast<std::size_t>(e);
                if(parent_edge[w] == e){
                    insert(w, dart + 1, none);
                    left[v] = right[v] = dart;
                    stack.push_back({w, 0});
                }else if(side[e] == 1){
                    insert(w, dart + 1, right[w]);
                }else{
                    insert(w, dart + 1, previous[left[w]]);
                    left[w] = dart + 1;
                }
            }
        }
        std::vector<std::vector<int>> result(vertex_count);
        for(int v = 0; v < vertex_count; ++v){
            if(first[v] == none) continue;
            std::size_t dart = first[v];
            do{
                const Edge& e = edges[dart / 2];
                result[v].push_back(dart % 2 == 0 ? e.second : e.first);
                dart = next[dart];
            }while(dart != first[v]);
        }
        return result;
    }

public:
    LeftRightPlanarity(
        int vertex_count_,
        const std::vector<std::pair<int, int>>& input_edges
    ) : vertex_count(vertex_count_),
        adjacency(static_cast<std::size_t>(vertex_count)),
        outgoing(static_cast<std::size_t>(vertex_count)),
        height(static_cast<std::size_t>(vertex_count), -1),
        parent_edge(static_cast<std::size_t>(vertex_count), -1){
        std::vector<std::uint64_t> unique_edges;
        unique_edges.reserve(input_edges.size());
        for(const auto [first, second]: input_edges){
            if(first < 0 || vertex_count <= first ||
               second < 0 || vertex_count <= second)[[unlikely]]{
                throw std::invalid_argument("planarity test: invalid edge endpoint");
            }
            if(first == second) continue;
            const std::uint32_t low = static_cast<std::uint32_t>(
                std::min(first, second)
            );
            const std::uint32_t high = static_cast<std::uint32_t>(
                std::max(first, second)
            );
            unique_edges.push_back(
                (static_cast<std::uint64_t>(low) << 32) | high
            );
        }
        radix_sort_unsigned_64(
            unique_edges,
            [](std::uint64_t edge){ return edge; }
        );
        unique_edges.erase(
            std::unique(unique_edges.begin(), unique_edges.end()),
            unique_edges.end()
        );
        if(unique_edges.size() >
           static_cast<std::size_t>(std::numeric_limits<int>::max())){
            throw std::length_error("planarity test: too many edges");
        }
        edges.resize(unique_edges.size());
        std::size_t edge_index = 0;
        for(const std::uint64_t encoded: unique_edges){
            const int first = static_cast<int>(encoded >> 32);
            const int second = static_cast<int>(encoded & 0xffffffffULL);
            edges[edge_index] = {first, second};
            adjacency[static_cast<std::size_t>(first)].emplace_back(
                second, static_cast<int>(edge_index)
            );
            adjacency[static_cast<std::size_t>(second)].emplace_back(
                first, static_cast<int>(edge_index)
            );
            ++edge_index;
        }
        const std::size_t edge_count = edges.size();
        oriented.assign(edge_count, 0);
        lowpoint.assign(edge_count, 0);
        second_lowpoint.assign(edge_count, 0);
        nesting_depth.assign(edge_count, 0);
        reference.assign(edge_count, -1);
        side.assign(edge_count, 1);
        lowpoint_edge.assign(edge_count, -1);
        stack_bottom.assign(edge_count, 0);
    }

    bool run(std::vector<std::vector<int>>* embedding = nullptr){
        if(vertex_count > 2){
            const std::uint64_t planar_edge_limit =
                3ULL * static_cast<std::uint64_t>(vertex_count) - 6ULL;
            if(edges.size() > planar_edge_limit) return false;
        }
        std::vector<int> roots;
        for(int vertex = 0; vertex < vertex_count; ++vertex){
            if(height[static_cast<std::size_t>(vertex)] == -1){
                roots.push_back(vertex);
                orient_component(vertex);
            }
        }
        struct OrderedEdge{
            std::uint64_t key;
            int edge;
        };
        std::vector<OrderedEdge> ordered;
        ordered.reserve(edges.size());
        for(std::size_t edge = 0; edge < edges.size(); ++edge){
            ordered.push_back({
                (static_cast<std::uint64_t>(
                    static_cast<std::uint32_t>(edges[edge].first)
                ) << 32) | nesting_depth[edge],
                static_cast<int>(edge),
            });
        }
        radix_sort_unsigned_64(
            ordered,
            [](const OrderedEdge& edge){ return edge.key; }
        );
        for(auto& edge_list: outgoing) edge_list.clear();
        for(const OrderedEdge& entry: ordered){
            outgoing[static_cast<std::size_t>(
                edges[static_cast<std::size_t>(entry.edge)].first
            )].push_back(entry.edge);
        }
        for(const int root: roots){
            if(!test_component(root)) return false;
        }
        if(embedding != nullptr) *embedding = build_embedding(roots);
        return true;
    }
};

} // namespace planarity_test_internal

inline bool is_planar_graph(
    int vertex_count,
    const std::vector<std::pair<int, int>>& edges
){
    if(vertex_count < 0)[[unlikely]]{
        throw std::invalid_argument("planarity test: negative vertex count");
    }
    return planarity_test_internal::LeftRightPlanarity(
        vertex_count, edges
    ).run();
}


// The cyclic neighbor order describes a plane embedding of the simple
// graph obtained by discarding loops and merging parallel edges.
inline std::optional<std::vector<std::vector<int>>> planar_embedding(
    int vertex_count,
    const std::vector<std::pair<int, int>>& edges
){
    if(vertex_count < 0)[[unlikely]]{
        throw std::invalid_argument("planarity test: negative vertex count");
    }
    std::vector<std::vector<int>> embedding;
    if(!planarity_test_internal::LeftRightPlanarity(
        vertex_count, edges
    ).run(&embedding)) return std::nullopt;
    return embedding;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SPECIALIZED_STRUCTURAL_ANALYSIS_PLANARITY_TEST_HPP_INCLUDED
