#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_CONSTRAINTS_COLORING_BIPARTITE_EDGE_COLORING_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_CONSTRAINTS_COLORING_BIPARTITE_EDGE_COLORING_HPP_INCLUDED

#include <algorithm>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

struct BipartiteEdgeColoringEdge{
    int left;
    int right;
};

struct BipartiteEdgeColoringResult{
    int color_count;
    std::vector<int> color;
};

namespace bipartite_edge_coloring_internal{

struct RegularEdge{
    int left;
    int right;
    int original_id;
};

struct PackedVertices{
    int count;
    std::vector<int> id;
};

inline PackedVertices pack_vertices(
    const std::vector<int>& degree,
    int capacity
){
    PackedVertices result{0, std::vector<int>(degree.size(), -1)};
    int current = -1;
    int current_degree = 0;
    for(int vertex = 0; vertex < static_cast<int>(degree.size()); ++vertex){
        const int value = degree[static_cast<std::size_t>(vertex)];
        if(value == 0) continue;
        if(current == -1 || current_degree > capacity - value){
            current = result.count++;
            current_degree = 0;
        }
        result.id[static_cast<std::size_t>(vertex)] = current;
        current_degree += value;
    }
    return result;
}

class RegularBipartiteEdgeColoring{
    int part_size;
    const std::vector<RegularEdge>& edges;
    std::vector<int>& answer;
    std::vector<unsigned char> selected;

    std::pair<std::vector<int>, std::vector<int>> split_even(
        const std::vector<int>& edge_ids,
        int degree
    ) const{
        const int vertex_count = 2 * part_size;
        if(static_cast<std::size_t>(part_size) * degree != edge_ids.size())[[unlikely]]{
            throw std::logic_error("library internal fault: non-regular bipartite graph.");
        }
        std::vector<int> adjacency(2 * edge_ids.size());
        std::vector<int> position(static_cast<std::size_t>(vertex_count));
        for(int local = 0; local < static_cast<int>(edge_ids.size()); ++local){
            const auto& edge = edges[edge_ids[local]];
            const int right = part_size + edge.right;
            adjacency[static_cast<std::size_t>(edge.left) * degree + position[edge.left]++] = local;
            adjacency[static_cast<std::size_t>(right) * degree + position[right]++] = local;
        }
        for(int value: position){
            if(value != degree)[[unlikely]]{
                throw std::logic_error("library internal fault: non-regular bipartite graph.");
            }
        }
        std::fill(position.begin(), position.end(), 0);

        std::vector<unsigned char> used(edge_ids.size());
        std::vector<int> first, second;
        first.reserve(edge_ids.size() / 2);
        second.reserve(edge_ids.size() / 2);
        for(int start = 0; start < vertex_count; ++start){
            int vertex = start;
            bool odd = false;
            while(true){
                const auto base = static_cast<std::size_t>(vertex) * degree;
                int& next = position[vertex];
                while(next < degree && used[adjacency[base + next]]) ++next;
                if(next == degree){
                    if(vertex != start || odd)[[unlikely]]{
                        throw std::logic_error("library internal fault: invalid Euler circuit.");
                    }
                    break;
                }

                const int local = adjacency[base + next++];
                used[local] = 1;
                const int id = edge_ids[local];
                // Every maximal walk closes at its start and has even length.
                (odd ? second : first).push_back(id);
                odd = !odd;
                const auto& edge = edges[id];
                vertex = vertex == edge.left ? part_size + edge.right : edge.left;
            }
        }
        return {std::move(first), std::move(second)};
    }

    std::vector<int> perfect_matching(
        const std::vector<int>& edge_ids,
        int degree
    ) const{
        std::vector<int> adjacency(edge_ids.size());
        std::vector<int> filled(static_cast<std::size_t>(part_size));
        for(int local_edge = 0;
            local_edge < static_cast<int>(edge_ids.size()); ++local_edge){
            const int global_edge = edge_ids[static_cast<std::size_t>(local_edge)];
            const int left = edges[static_cast<std::size_t>(global_edge)].left;
            adjacency[static_cast<std::size_t>(
                left * degree + filled[static_cast<std::size_t>(left)]++
            )] = global_edge;
        }
        for(int value: filled){
            if(value != degree)[[unlikely]]{
                throw std::logic_error(
                    "library internal fault: non-regular bipartite graph."
                );
            }
        }

        std::vector<int> left_match(static_cast<std::size_t>(part_size), -1);
        std::vector<int> right_match(static_cast<std::size_t>(part_size), -1);
        std::vector<int> matching_edge(
            static_cast<std::size_t>(part_size), -1
        );
        int matching_size = 0;
        for(int left = 0; left < part_size; ++left){
            for(int position = 0; position < degree; ++position){
                const int id = adjacency[left * degree + position];
                const int right = edges[id].right;
                if(right_match[right] != -1) continue;
                left_match[left] = right;
                right_match[right] = left;
                matching_edge[left] = id;
                ++matching_size;
                break;
            }
        }
        if(matching_size == part_size) return matching_edge;

        std::vector<int> distance(static_cast<std::size_t>(part_size));
        std::vector<int> queue;
        queue.reserve(static_cast<std::size_t>(part_size));
        std::vector<int> next_edge(static_cast<std::size_t>(part_size));
        std::vector<int> left_stack;
        std::vector<int> transition_edge;

        while(matching_size < part_size){
            std::fill(distance.begin(), distance.end(), -1);
            queue.clear();
            for(int left = 0; left < part_size; ++left){
                if(left_match[static_cast<std::size_t>(left)] == -1){
                    distance[static_cast<std::size_t>(left)] = 0;
                    queue.push_back(left);
                }
            }
            int shortest = std::numeric_limits<int>::max();
            for(std::size_t head = 0; head < queue.size(); ++head){
                const int left = queue[head];
                if(distance[static_cast<std::size_t>(left)] + 1 > shortest){
                    continue;
                }
                for(int position = 0; position < degree; ++position){
                    const int global_edge = adjacency[left * degree + position];
                    const int right = edges[
                        static_cast<std::size_t>(global_edge)
                    ].right;
                    const int next_left = right_match[
                        static_cast<std::size_t>(right)
                    ];
                    if(next_left == -1){
                        shortest = std::min(
                            shortest,
                            distance[static_cast<std::size_t>(left)] + 1
                        );
                    }else if(distance[static_cast<std::size_t>(next_left)] == -1){
                        distance[static_cast<std::size_t>(next_left)] =
                            distance[static_cast<std::size_t>(left)] + 1;
                        queue.push_back(next_left);
                    }
                }
            }
            if(shortest == std::numeric_limits<int>::max())[[unlikely]]{
                throw std::logic_error(
                    "library internal fault: perfect matching was not found."
                );
            }
            std::fill(next_edge.begin(), next_edge.end(), 0);

            for(int root = 0; root < part_size; ++root){
                if(left_match[static_cast<std::size_t>(root)] != -1 ||
                   distance[static_cast<std::size_t>(root)] != 0){
                    continue;
                }
                left_stack.clear();
                transition_edge.clear();
                left_stack.push_back(root);
                bool augmented = false;
                while(!left_stack.empty() && !augmented){
                    const int left = left_stack.back();
                    bool advanced = false;
                    int& position = next_edge[static_cast<std::size_t>(left)];
                    while(position < degree){
                        const int global_edge = adjacency[left * degree + position++];
                        const int right = edges[
                            static_cast<std::size_t>(global_edge)
                        ].right;
                        const int next_left = right_match[
                            static_cast<std::size_t>(right)
                        ];
                        if(next_left == -1){
                            if(distance[static_cast<std::size_t>(left)] + 1 !=
                               shortest){
                                continue;
                            }
                            left_match[static_cast<std::size_t>(left)] = right;
                            right_match[static_cast<std::size_t>(right)] = left;
                            matching_edge[static_cast<std::size_t>(left)] =
                                global_edge;
                            for(int index =
                                    static_cast<int>(transition_edge.size()) - 1;
                                index >= 0; --index){
                                const int parent_left = left_stack[
                                    static_cast<std::size_t>(index)
                                ];
                                const int parent_edge = transition_edge[
                                    static_cast<std::size_t>(index)
                                ];
                                const int parent_right = edges[
                                    static_cast<std::size_t>(parent_edge)
                                ].right;
                                left_match[static_cast<std::size_t>(parent_left)] =
                                    parent_right;
                                right_match[static_cast<std::size_t>(parent_right)] =
                                    parent_left;
                                matching_edge[
                                    static_cast<std::size_t>(parent_left)
                                ] = parent_edge;
                            }
                            augmented = true;
                            ++matching_size;
                            break;
                        }
                        if(distance[static_cast<std::size_t>(next_left)] ==
                               distance[static_cast<std::size_t>(left)] + 1 &&
                           distance[static_cast<std::size_t>(next_left)] <
                               shortest){
                            transition_edge.push_back(global_edge);
                            left_stack.push_back(next_left);
                            advanced = true;
                            break;
                        }
                    }
                    if(augmented || advanced) continue;
                    distance[static_cast<std::size_t>(left)] = -1;
                    left_stack.pop_back();
                    if(!transition_edge.empty()) transition_edge.pop_back();
                }
            }
        }
        return matching_edge;
    }

    void color_regular(
        std::vector<int> edge_ids,
        int degree,
        int offset
    ){
        if(degree == 1){
            for(int edge_id: edge_ids){
                const int original = edges[
                    static_cast<std::size_t>(edge_id)
                ].original_id;
                if(original != -1){
                    answer[static_cast<std::size_t>(original)] = offset;
                }
            }
            return;
        }
        if(degree % 2 == 0){
            auto [first, second] = split_even(edge_ids, degree);
            std::vector<int>().swap(edge_ids);
            color_regular(std::move(first), degree / 2, offset);
            color_regular(
                std::move(second), degree / 2, offset + degree / 2
            );
            return;
        }

        const std::vector<int> matching = perfect_matching(edge_ids, degree);
        for(int edge_id: matching){
            selected[static_cast<std::size_t>(edge_id)] = 1;
            const int original = edges[
                static_cast<std::size_t>(edge_id)
            ].original_id;
            if(original != -1){
                answer[static_cast<std::size_t>(original)] = offset;
            }
        }
        const auto remaining = std::remove_if(edge_ids.begin(), edge_ids.end(), [&](int id){
            return selected[id] != 0;
        });
        edge_ids.erase(remaining, edge_ids.end());
        for(int edge_id: matching) selected[static_cast<std::size_t>(edge_id)] = 0;
        color_regular(std::move(edge_ids), degree - 1, offset + 1);
    }

public:
    RegularBipartiteEdgeColoring(
        int part_size_,
        const std::vector<RegularEdge>& edges_,
        std::vector<int>& answer_
    ):
        part_size(part_size_), edges(edges_), answer(answer_),
        selected(edges_.size()){}

    void solve(int degree){
        std::vector<int> edge_ids(edges.size());
        std::iota(edge_ids.begin(), edge_ids.end(), 0);
        color_regular(std::move(edge_ids), degree, 0);
    }
};

} // namespace bipartite_edge_coloring_internal

inline BipartiteEdgeColoringResult bipartite_edge_coloring(
    int left_size,
    int right_size,
    const std::vector<BipartiteEdgeColoringEdge>& input_edges
){
    constexpr const char* message =
        "library assertion fault: range violation "
        "(bipartite_edge_coloring).";
    if(left_size < 0 || right_size < 0
        || input_edges.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))[[unlikely]]{
        throw std::runtime_error(message);
    }
    std::vector<int> left_degree(static_cast<std::size_t>(left_size));
    std::vector<int> right_degree(static_cast<std::size_t>(right_size));
    int maximum_degree = 0;
    for(const auto& edge: input_edges){
        if(edge.left < 0 || left_size <= edge.left ||
           edge.right < 0 || right_size <= edge.right)[[unlikely]]{
            throw std::runtime_error(message);
        }
        maximum_degree = std::max(
            maximum_degree,
            ++left_degree[static_cast<std::size_t>(edge.left)]
        );
        maximum_degree = std::max(
            maximum_degree,
            ++right_degree[static_cast<std::size_t>(edge.right)]
        );
    }

    BipartiteEdgeColoringResult result{
        maximum_degree, std::vector<int>(input_edges.size(), -1)
    };
    if(maximum_degree == 0) return result;
    if(maximum_degree == 1){
        std::fill(result.color.begin(), result.color.end(), 0);
        return result;
    }
    if(input_edges.size() == static_cast<std::size_t>(maximum_degree)){
        std::iota(result.color.begin(), result.color.end(), 0);
        return result;
    }

    auto packed_left = bipartite_edge_coloring_internal::pack_vertices(
        left_degree, maximum_degree
    );
    auto packed_right = bipartite_edge_coloring_internal::pack_vertices(
        right_degree, maximum_degree
    );
    const int part_size = std::max(packed_left.count, packed_right.count);
    const long long regular_edge_count =
        static_cast<long long>(part_size) * maximum_degree;
    if(regular_edge_count > std::numeric_limits<int>::max())[[unlikely]]{
        throw std::runtime_error(message);
    }

    std::vector<int> packed_left_degree(
        static_cast<std::size_t>(part_size)
    );
    std::vector<int> packed_right_degree(
        static_cast<std::size_t>(part_size)
    );
    std::vector<bipartite_edge_coloring_internal::RegularEdge> edges;
    edges.reserve(static_cast<std::size_t>(regular_edge_count));
    for(int edge_id = 0;
        edge_id < static_cast<int>(input_edges.size()); ++edge_id){
        const auto& edge = input_edges[static_cast<std::size_t>(edge_id)];
        const int left = packed_left.id[static_cast<std::size_t>(edge.left)];
        const int right = packed_right.id[static_cast<std::size_t>(edge.right)];
        edges.push_back({left, right, edge_id});
        ++packed_left_degree[static_cast<std::size_t>(left)];
        ++packed_right_degree[static_cast<std::size_t>(right)];
    }

    int left = 0;
    int right = 0;
    while(left < part_size && right < part_size){
        while(left < part_size &&
              packed_left_degree[static_cast<std::size_t>(left)] ==
                  maximum_degree){
            ++left;
        }
        while(right < part_size &&
              packed_right_degree[static_cast<std::size_t>(right)] ==
                  maximum_degree){
            ++right;
        }
        if(left == part_size || right == part_size) break;
        const int count = std::min(
            maximum_degree -
                packed_left_degree[static_cast<std::size_t>(left)],
            maximum_degree -
                packed_right_degree[static_cast<std::size_t>(right)]
        );
        for(int copy = 0; copy < count; ++copy){
            edges.push_back({left, right, -1});
        }
        packed_left_degree[static_cast<std::size_t>(left)] += count;
        packed_right_degree[static_cast<std::size_t>(right)] += count;
    }
    if(static_cast<long long>(edges.size()) != regular_edge_count)[[unlikely]]{
        throw std::logic_error(
            "library internal fault: regularization failed."
        );
    }

    bipartite_edge_coloring_internal::RegularBipartiteEdgeColoring solver(
        part_size, edges, result.color
    );
    solver.solve(maximum_degree);
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_CONSTRAINTS_COLORING_BIPARTITE_EDGE_COLORING_HPP_INCLUDED
