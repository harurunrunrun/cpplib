#ifndef CPPLIB_SRC_STRUCTURE_GRAPH_SPANNING_FOREST_INCREMENTAL_MINIMUM_SPANNING_FOREST_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_GRAPH_SPANNING_FOREST_INCREMENTAL_MINIMUM_SPANNING_FOREST_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>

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
    static constexpr auto maximum_monoid =
        IncrementalMinimumSpanningForestMaximumMonoid<Weight>{};
    using Forest = LinkCutTree<maximum_monoid, (MAX_VERTICES < 0 || MAX_EDGES < 0
        ? -1 : MAX_VERTICES + MAX_FOREST_EDGES)>;

    int vertex_count_ = 0;
    int edge_count_ = 0;
    DSU<MAX_VERTICES> components_;
    Forest forest_;
    cpplib_detail::StaticOrVector<int, MAX_EDGES> edge_nodes_{};
    cpplib_detail::StaticOrVector<std::pair<int, int>, MAX_FOREST_EDGES> endpoints_{};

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
        endpoints_.ensure(static_cast<std::size_t>(active_edges) + 1);
        if constexpr(MAX_EDGES < 0) forest_.add_vertex(maximum_monoid.e());
        return node;
    }

    void attach_edge(int edge, int node, int first, int second, const Weight& weight){
        forest_.set(node, Entry{weight, edge});
        if(!forest_.link(first, node) || !forest_.link(node, second))[[unlikely]]{
            throw std::logic_error(
                "incremental minimum spanning forest link invariant failed"
            );
        }
        endpoints_[node - vertex_count_] = {first, second};
        edge_nodes_[edge] = node;
    }

    int detach_edge(int edge){
        const int node = edge_nodes_[edge];
        const auto [first, second] = endpoints_[node - vertex_count_];
        if(!forest_.cut(first, node) || !forest_.cut(node, second))[[unlikely]]{
            throw std::logic_error(
                "incremental minimum spanning forest cut invariant failed"
            );
        }
        edge_nodes_[edge] = -1;
        return node;
    }

public:
    explicit IncrementalMinimumSpanningForest(int vertex_count):
        vertex_count_(check_vertex_count(vertex_count)),
        components_(vertex_count_),
        forest_(storage_size(vertex_count_)){}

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
        int discarded_edge = edge;
        if(first != second){
            if(!components_.same(first, second)){
                attach_edge(edge, create_edge_node(), first, second, weight);
                components_.merge(first, second);
                discarded_edge = -1;
            }else{
                const Entry maximum = forest_.path_prod(first, second);
                if(maximum.edge < 0)[[unlikely]]{
                    throw std::logic_error(
                        "incremental minimum spanning forest path has no edge"
                    );
                }
                if(weight < maximum.weight){
                    attach_edge(edge, detach_edge(maximum.edge), first, second, weight);
                    discarded_edge = maximum.edge;
                }
            }
        }
        edge_count_ = next_count;
        return discarded_edge;
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_GRAPH_SPANNING_FOREST_INCREMENTAL_MINIMUM_SPANNING_FOREST_HPP_INCLUDED
