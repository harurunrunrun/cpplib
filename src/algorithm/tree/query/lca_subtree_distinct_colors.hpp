#ifndef CPPLIB_SRC_ALGORITHM_TREE_QUERY_LCA_SUBTREE_DISTINCT_COLORS_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_TREE_QUERY_LCA_SUBTREE_DISTINCT_COLORS_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../decomposition/euler_tour.hpp"
#include "../../../structure/range_query/aggregation/sparse_table.hpp"
#include "../../../structure/types/monoid/common_monoids.hpp"

template<class Color, int MAX_SIZE = -1>
struct LcaSubtreeDistinctColors{
private:
    int _n;
    std::vector<Color> colors;
    std::unique_ptr<TreeEulerTour<MAX_SIZE>> tour;
    static constexpr MinMonoid<int> minimum{};
    SparseTable<minimum> parent_minimum;
    using Counts = cpplib_detail::StaticOrVector<int, MAX_SIZE>;
    std::unique_ptr<Counts> distinct;

    // For preorder indices i < j, the parents of i+1,...,j include
    // their LCA and all lie in its subtree.
    int lca_index(int i, int j) const{
        if(i == j) return i;
        return parent_minimum.prod(std::min(i, j), std::max(i, j));
    }

    void subtract_duplicates(Counts& counts) const{
        // A color appearing k times in a subtree has exactly k-1 consecutive
        // pairs in preorder whose LCA is also in that subtree.
        const auto record = [&](int i, int& last){
            if(last >= 0) --counts[lca_index(last, i)];
            last = i;
        };
        if(_n <= 1) return;
        if constexpr(std::is_integral_v<Color> && sizeof(Color) <= sizeof(std::uint64_t)){
            const auto [lo, hi] = std::minmax_element(colors.begin(), colors.end());
            const auto base = static_cast<std::uint64_t>(*lo);
            const auto width = static_cast<std::uint64_t>(*hi) - base;
            if(width < static_cast<std::uint64_t>(_n)){
                std::vector<int> last(static_cast<std::size_t>(width) + 1, -1);
                for(int i = 0; i < _n; ++i){
                    const auto key = static_cast<std::uint64_t>(colors[tour->preorder_vertex(i)]);
                    record(i, last[key - base]);
                }
                return;
            }
        }
        std::unordered_map<Color, int> last;
        last.reserve(std::min(_n, 4096));
        for(int i = 0; i < _n; ++i){
            auto it = last.try_emplace(colors[tour->preorder_vertex(i)], -1).first;
            record(i, it->second);
        }
    }

public:
    explicit LcaSubtreeDistinctColors(const std::vector<Color>& vertex_colors):
        _n(cpplib_detail::checked_int_size(vertex_colors.size())), colors(vertex_colors),
        tour(std::make_unique<TreeEulerTour<MAX_SIZE>>(_n)){}

    void add_edge(int left, int right){
        tour->add_edge(left, right);
        distinct.reset();
    }

    void build(int root){
        tour->build(root);
        distinct.reset();
        std::vector<int> parents(static_cast<std::size_t>(std::max(0, _n - 1)));
        for(int i = 1; i < _n; ++i){
            parents[i - 1] = tour->tin(tour->parent(tour->preorder_vertex(i)));
        }
        parent_minimum = SparseTable<minimum>(parents);

        auto counts = std::make_unique<Counts>(static_cast<std::size_t>(_n));
        std::fill_n(counts->begin(), _n, 1);
        subtract_duplicates(*counts);
        for(int i = _n - 1; i > 0; --i) (*counts)[parents[i - 1]] += (*counts)[i];
        distinct = std::move(counts);
    }

    int count_at_lca_subtree(int left, int right) const{
        if(!distinct) throw std::runtime_error("library assertion fault: not built (count_at_lca_subtree).");
        if(left < 0 || left >= _n || right < 0 || right >= _n)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (lca).");
        }
        return (*distinct)[lca_index(tour->tin(left), tour->tin(right))];
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_TREE_QUERY_LCA_SUBTREE_DISTINCT_COLORS_HPP_INCLUDED
