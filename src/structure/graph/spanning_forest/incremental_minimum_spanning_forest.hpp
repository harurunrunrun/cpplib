#ifndef CPPLIB_SRC_STRUCTURE_GRAPH_SPANNING_FOREST_INCREMENTAL_MINIMUM_SPANNING_FOREST_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_GRAPH_SPANNING_FOREST_INCREMENTAL_MINIMUM_SPANNING_FOREST_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "../../array/static_or_vector.hpp"
#include "../../dsu/basic/dsu.hpp"
#include "../../tree/dynamic_forest/link_cut_tree.hpp"

template<class Weight>
struct IncrementalMinimumSpanningForestPathEntry{
    Weight weight{};
    int edge = -1;
};

template<class Weight>
struct IncrementalMinimumSpanningForestMaximumMonoid{
    using S = IncrementalMinimumSpanningForestPathEntry<Weight>;

    constexpr S op(const S& left, const S& right) const{
        if(left.weight < right.weight) return right;
        if(right.weight < left.weight) return left;
        return left.edge < right.edge ? right : left;
    }

    constexpr S e() const{
        return {std::numeric_limits<Weight>::lowest(), -1};
    }
};

namespace link_cut_tree_internal{

template<class Weight>
inline constexpr bool stores_reverse_aggregate<IncrementalMinimumSpanningForestMaximumMonoid<Weight>> = false;

} // namespace link_cut_tree_internal

template<class Weight, int MAX_VERTICES = -1, int MAX_EDGES = -1>
class IncrementalMinimumSpanningForest{
    static_assert(MAX_VERTICES == -1 || MAX_VERTICES > 0);
    static_assert(MAX_EDGES == -1 || MAX_EDGES > 0);
    static_assert(std::numeric_limits<Weight>::is_specialized);

    static constexpr int MAX_FOREST_EDGES = MAX_VERTICES < 0 || MAX_EDGES < 0
        ? MAX_EDGES : std::min(MAX_EDGES, MAX_VERTICES - 1);
    static_assert(MAX_VERTICES < 0 || MAX_FOREST_EDGES < 0
        || MAX_VERTICES <= std::numeric_limits<int>::max() - MAX_FOREST_EDGES);

    using Entry = IncrementalMinimumSpanningForestPathEntry<Weight>;
    static constexpr auto maximum_monoid = link_cut_tree_internal::PathAggregateOnly<
        IncrementalMinimumSpanningForestMaximumMonoid<Weight>>{};
    using Forest = LinkCutTree<maximum_monoid, (MAX_VERTICES < 0 || MAX_EDGES < 0
        ? -1 : MAX_VERTICES + MAX_FOREST_EDGES)>;
    static constexpr bool tracks_threshold = std::is_integral_v<Weight>;
    static constexpr int small_vertex_limit = MAX_VERTICES < 0 ? 16 : std::min(MAX_VERTICES, 16);

    struct SmallForest{
        struct EdgeOnPath{
            int from = -1, to = -1;
            Entry value = maximum_monoid.e();
        };

        int vertices;
        std::array<unsigned, small_vertex_limit> neighbors{};
        std::vector<Entry> edges;
        Entry heaviest = maximum_monoid.e();

        explicit SmallForest(int count): vertices(count), edges(count * count){}

        int index(int first, int second) const{ return first * vertices + second; }
        static unsigned bit(int vertex){ return 1U << vertex; }

        void insert(int first, int second, const Entry& edge){
            neighbors[first] |= bit(second);
            neighbors[second] |= bit(first);
            edges[index(first, second)] = edges[index(second, first)] = edge;
            heaviest = maximum_monoid.op(heaviest, edge);
        }

        void erase(int first, int second){
            neighbors[first] &= ~bit(second);
            neighbors[second] &= ~bit(first);
            if(edges[index(first, second)].edge == heaviest.edge){
                heaviest = maximum_monoid.e();
                for(int vertex = 0; vertex < vertices; ++vertex){
                    const auto current = bit(vertex);
                    unsigned others = neighbors[vertex] & ~(current | (current - 1));
                    while(others){
                        const int next = std::countr_zero(others);
                        heaviest = maximum_monoid.op(heaviest, edges[index(vertex, next)]);
                        others &= others - 1;
                    }
                }
            }
        }

        EdgeOnPath maximum_on_path(int first, int second) const{
            const unsigned target = bit(second);
            if(neighbors[first] & target) return {first, second, edges[index(first, second)]};

            std::array<int, small_vertex_limit> parent;
            unsigned pending = bit(first), visited = pending;
            while(pending && !(visited & target)){
                const int vertex = std::countr_zero(pending);
                pending &= pending - 1;
                unsigned next = neighbors[vertex] & ~visited;
                pending |= next;
                visited |= next;
                while(next){
                    parent[std::countr_zero(next)] = vertex;
                    next &= next - 1;
                }
            }
            EdgeOnPath maximum;
            if(!(visited & target)) return maximum;
            for(int vertex = second; vertex != first; vertex = parent[vertex]){
                const int previous = parent[vertex];
                const auto& edge = edges[index(vertex, previous)];
                if(maximum_monoid.op(maximum.value, edge).edge == edge.edge){
                    maximum = {vertex, previous, edge};
                }
            }
            return maximum;
        }
    };

    struct ThresholdConnectivity{
        std::optional<Weight> threshold;
        std::unique_ptr<DSU<MAX_VERTICES>> components;
    };
    struct EmptyConnectivity{};

    int vertex_count_ = 0;
    int edge_count_ = 0;
    DSU<MAX_VERTICES> components_;
    std::optional<Forest> forest_;
    cpplib_detail::StaticOrVector<int, MAX_EDGES> edge_nodes_{};
    [[no_unique_address]] std::conditional_t<tracks_threshold,
        ThresholdConnectivity, EmptyConnectivity> light_edges_;
    [[no_unique_address]] std::conditional_t<tracks_threshold,
        std::optional<SmallForest>, EmptyConnectivity> small_forest_;

    static int check_vertex_count(int vertex_count){
        if(vertex_count < 0 || (MAX_VERTICES >= 0 && MAX_VERTICES < vertex_count))[[unlikely]]{
            throw std::invalid_argument(
                "incremental minimum spanning forest size is out of range"
            );
        }
        return vertex_count;
    }

    static int storage_size(int vertex_count){
        if constexpr(MAX_EDGES < 0) return vertex_count;
        const int forest_edges = std::min(MAX_EDGES, std::max(0, vertex_count - 1));
        return cpplib_detail::checked_int_size(static_cast<std::size_t>(vertex_count) + forest_edges);
    }

    void check_vertex(int vertex) const{
        if(vertex < 0 || vertex_count_ <= vertex)[[unlikely]]{
            throw std::out_of_range(
                "incremental minimum spanning forest vertex is out of range"
            );
        }
    }

    int create_edge_node(){
        const int active_edges = vertex_count_ - components_.groups();
        const int node = cpplib_detail::checked_int_size(static_cast<std::size_t>(vertex_count_) + active_edges);
        if constexpr(MAX_EDGES < 0) forest_->add_vertex(maximum_monoid.e());
        return node;
    }

    bool already_connected_by_light_edges(int first, int second, const Weight& weight){
        if constexpr(tracks_threshold){
            if(!light_edges_.threshold) light_edges_.threshold = weight;
            if(*light_edges_.threshold < weight){
                if(!light_edges_.components){
                    // Until the first heavier edge, both graphs have the same connectivity.
                    light_edges_.components = std::make_unique<DSU<MAX_VERTICES>>(components_);
                }
                return light_edges_.components->same(first, second);
            }
        }
        return false;
    }

    int add_small_edge(int first, int second, int edge, const Weight& weight){
        if(components_.groups() == 1 && !(weight < small_forest_->heaviest.weight)) return edge;
        const auto maximum = small_forest_->maximum_on_path(first, second);
        if(maximum.value.edge < 0){
            components_.merge(first, second);
        }else{
            if(!(weight < maximum.value.weight)) return edge;
            small_forest_->erase(maximum.from, maximum.to);
            edge_nodes_[maximum.value.edge] = -1;
        }
        small_forest_->insert(first, second, Entry{weight, edge});
        edge_nodes_[edge] = vertex_count_;  // A nonnegative marker indicates membership in this representation.
        return maximum.value.edge;
    }

public:
    explicit IncrementalMinimumSpanningForest(int vertex_count):
        vertex_count_(check_vertex_count(vertex_count)),
        components_(vertex_count_){
        if constexpr(tracks_threshold){
            if(vertex_count_ <= small_vertex_limit){
                if(vertex_count_ >= 2) small_forest_.emplace(vertex_count_);
                return;
            }
        }
        forest_.emplace(storage_size(vertex_count_));
    }

    int vertex_count() const{
        return vertex_count_;
    }

    int edge_count() const{
        return edge_count_;
    }

    int component_count() const{
        return components_.groups();
    }

    bool contains_edge(int edge) const{
        if(edge < 0 || edge_count_ <= edge)[[unlikely]]{
            throw std::out_of_range(
                "incremental minimum spanning forest edge is out of range"
            );
        }
        return edge_nodes_[edge] != -1;
    }

    int add_edge(int first, int second, const Weight& weight){
        check_vertex(first);
        check_vertex(second);
        if(edge_count_ == MAX_EDGES)[[unlikely]]{
            throw std::length_error(
                "incremental minimum spanning forest edge capacity exceeded"
            );
        }
        const int edge = edge_count_;
        const int next_count = cpplib_detail::checked_int_size(static_cast<std::size_t>(edge) + 1);
        edge_nodes_.ensure(next_count);
        edge_nodes_[edge] = -1;
        if constexpr(tracks_threshold){
            if(small_forest_ && first != second){
                const int discarded = add_small_edge(first, second, edge, weight);
                edge_count_ = next_count;
                return discarded;
            }
        }
        int discarded_edge = edge;
        if(first != second && !already_connected_by_light_edges(first, second, weight)){
            if(!components_.same(first, second)){
                const int node = create_edge_node();
                forest_->link_through_isolated_vertex(first, node, second, Entry{weight, edge});
                edge_nodes_[edge] = node;
                components_.merge(first, second);
                discarded_edge = -1;
            }else{
                const Entry maximum = forest_->path_prod(first, second);
                if(maximum.edge < 0)[[unlikely]]{
                    throw std::logic_error(
                        "incremental minimum spanning forest path has no edge"
                    );
                }
                if(weight < maximum.weight){
                    const int node = edge_nodes_[maximum.edge];
                    if(!forest_->replace_exposed_middle_vertex(node, second, Entry{weight, edge}))[[unlikely]]{
                        throw std::logic_error(
                            "incremental minimum spanning forest replacement invariant failed"
                        );
                    }
                    edge_nodes_[maximum.edge] = -1;
                    edge_nodes_[edge] = node;
                    discarded_edge = maximum.edge;
                }
            }
            if constexpr(tracks_threshold){
                if(light_edges_.components && weight <= *light_edges_.threshold){
                    light_edges_.components->merge(first, second);
                }
            }
        }
        edge_count_ = next_count;
        return discarded_edge;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_GRAPH_SPANNING_FOREST_INCREMENTAL_MINIMUM_SPANNING_FOREST_HPP_INCLUDED
