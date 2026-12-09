#ifndef CPPLIB_SRC_APPROXIMATE_GRAPH_PRUNED_GENERAL_MATCHING_HPP_INCLUDED
#define CPPLIB_SRC_APPROXIMATE_GRAPH_PRUNED_GENERAL_MATCHING_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include "../../algorithm/matching/general/gabow_matching.hpp"

namespace approximate::graph{

enum class MatchingPruning { short_paths, few_phases, neighbor_prefix };

class PrunedGeneralMatching{
    static constexpr int prefix_width = 16;

    struct Vertex{
        int row = -1;
        unsigned char used = 0;
        bool matched = false;
    };

    gabow_matching_detail::Graph graph_;
    MatchingPruning pruning_;
    std::size_t input_edges_ = 0;
    int greedy_size_ = 0;
    std::vector<Vertex> vertices_;
    std::vector<std::array<int, prefix_width>> rows_;

    bool nominates(const Vertex& v, int to) const{
        if(v.used == prefix_width) return false;
        if(v.used == 0) return true;
        const auto first = rows_[v.row].begin();
        return std::find(first, first + v.used, to) == first + v.used;
    }

    void prepare_row(Vertex& v){
        if(v.row != -1) return;
        rows_.emplace_back();
        v.row = static_cast<int>(rows_.size() - 1);
    }

    void add_prefix_edge(int u, int v){
        // Once the full-input greedy matching saturates the vertex bound,
        // its edges in graph_ witness optimality for every subsequent input.
        if(vertices_.empty()){
            vertices_.resize(vertex_count());
            input_edges_ = 0;
            greedy_size_ = 0;
        }
        if(greedy_size_ == vertex_count() / 2) return;
        auto& a = vertices_[u];
        auto& b = vertices_[v];
        const bool take = !a.matched && !b.matched;
        const bool from_u = nominates(a, v), from_v = nominates(b, u);
        if(!take && !from_u && !from_v) return;

        // Allocate before committing either nomination or greedy decision.
        if(from_u) prepare_row(a);
        if(from_v) prepare_row(b);
        graph_.add_edge(u, v);
        if(from_u) rows_[a.row][a.used++] = v;
        if(from_v) rows_[b.row][b.used++] = u;
        if(take){
            a.matched = b.matched = true;
            ++greedy_size_;
        }
    }

public:
    explicit PrunedGeneralMatching(int vertex_count, MatchingPruning pruning)
        : graph_(vertex_count), pruning_(pruning){
        if(pruning != MatchingPruning::short_paths && pruning != MatchingPruning::few_phases
                && pruning != MatchingPruning::neighbor_prefix){
            throw std::invalid_argument("PrunedGeneralMatching: unknown pruning mode");
        }
    }

    int vertex_count() const noexcept{ return graph_.vertex_count(); }

    std::size_t edge_count() const noexcept{
        return pruning_ == MatchingPruning::neighbor_prefix && !vertices_.empty()
            ? input_edges_ : graph_.edge_count();
    }

    void add_edge(int u, int v){
        if(pruning_ != MatchingPruning::neighbor_prefix){
            graph_.add_edge(u, v);
            return;
        }
        graph_.check_endpoints(u, v);
        if(u == v) return;
        add_prefix_edge(u, v);
        ++input_edges_;
    }

    GabowMatchingResult solve() const{
        using gabow_matching_detail::unlimited;
        const int clock_limit = pruning_ == MatchingPruning::short_paths ? 32 : unlimited;
        const int phase_limit = pruning_ == MatchingPruning::few_phases ? 4 : unlimited;
        return graph_.solve(clock_limit, phase_limit);
    }
};

}  // namespace approximate::graph

#endif  // CPPLIB_SRC_APPROXIMATE_GRAPH_PRUNED_GENERAL_MATCHING_HPP_INCLUDED
