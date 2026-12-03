#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SPECIALIZED_STRUCTURAL_ANALYSIS_TREE_DECOMPOSITION_WIDTH_TWO_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SPECIALIZED_STRUCTURAL_ANALYSIS_TREE_DECOMPOSITION_WIDTH_TWO_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <cstddef>
#include <deque>
#include <memory>
#include <stdexcept>
#include <unordered_set>
#include <utility>
#include <vector>

struct TreeDecompositionWidthTwoResult{
    bool valid = false;
    std::vector<std::vector<int>> bags;
    std::vector<std::pair<int, int>> tree_edges;

    int width() const noexcept{
        if(!valid || bags.empty()) return valid ? -1 : 0;
        std::size_t maximum = 0;
        for(const auto& bag: bags) maximum = std::max(maximum, bag.size());
        return static_cast<int>(maximum) - 1;
    }
};

namespace tree_decomposition_width_two_detail{

class Neighbors{
    std::array<int, 4> small{};
    int small_size = 0;
    std::unique_ptr<std::unordered_set<int>> large;

public:
    std::size_t size() const{ return large ? large->size() : static_cast<std::size_t>(small_size); }

    void insert(int vertex){
        if(large){
            large->insert(vertex);
            return;
        }
        const auto end = small.begin() + small_size;
        if(std::find(small.begin(), end, vertex) != end) return;
        if(small_size < static_cast<int>(small.size())){
            small[small_size++] = vertex;
            return;
        }
        large = std::make_unique<std::unordered_set<int>>(small.begin(), end);
        large->insert(vertex);
    }

    void erase(int vertex){
        if(large){
            large->erase(vertex);
            return;
        }
        const auto end = small.begin() + small_size;
        const auto found = std::find(small.begin(), end, vertex);
        if(found != end) *found = small[--small_size];
    }

    // Called after verifying that the degree is at most two.
    std::array<int, 2> separator() const{
        std::array<int, 2> result{-1, -1};
        if(large) std::copy(large->begin(), large->end(), result.begin());
        else std::copy_n(small.begin(), small_size, result.begin());
        if(result[1] >= 0 && result[1] < result[0]) std::swap(result[0], result[1]);
        return result;
    }
};

}  // namespace tree_decomposition_width_two_detail

inline TreeDecompositionWidthTwoResult tree_decomposition_width_two(
    int vertex_count,
    const std::vector<std::pair<int, int>>& edges
){
    if(vertex_count < 0)[[unlikely]]{
        throw std::invalid_argument(
            "tree_decomposition_width_two: negative vertex count"
        );
    }
    using tree_decomposition_width_two_detail::Neighbors;
    std::vector<Neighbors> adjacency(
        static_cast<std::size_t>(vertex_count)
    );
    for(const auto& [first, second]: edges){
        if(first < 0 || vertex_count <= first ||
           second < 0 || vertex_count <= second || first == second)[[unlikely]]{
            throw std::invalid_argument(
                "tree_decomposition_width_two: invalid edge"
            );
        }
        adjacency[static_cast<std::size_t>(first)].insert(second);
        adjacency[static_cast<std::size_t>(second)].insert(first);
    }

    std::deque<int> candidates;
    for(int vertex = 0; vertex < vertex_count; ++vertex){
        if(adjacency[static_cast<std::size_t>(vertex)].size() <= 2){
            candidates.push_back(vertex);
        }
    }
    std::vector<unsigned char> removed(
        static_cast<std::size_t>(vertex_count), 0
    );
    std::vector<int> order;
    std::vector<std::array<int, 2>> later_neighbors;
    order.reserve(static_cast<std::size_t>(vertex_count));
    later_neighbors.reserve(static_cast<std::size_t>(vertex_count));

    while(!candidates.empty()){
        const int vertex = candidates.front();
        candidates.pop_front();
        if(removed[static_cast<std::size_t>(vertex)] ||
           adjacency[static_cast<std::size_t>(vertex)].size() > 2){
            continue;
        }
        const auto neighbors = adjacency[static_cast<std::size_t>(vertex)].separator();
        order.push_back(vertex);
        later_neighbors.push_back(neighbors);
        removed[static_cast<std::size_t>(vertex)] = 1;

        for(const int neighbor: neighbors){
            if(neighbor >= 0) adjacency[static_cast<std::size_t>(neighbor)].erase(vertex);
        }
        adjacency[static_cast<std::size_t>(vertex)] = Neighbors{};
        if(neighbors[1] >= 0){
            adjacency[static_cast<std::size_t>(neighbors[0])].insert(neighbors[1]);
            adjacency[static_cast<std::size_t>(neighbors[1])].insert(neighbors[0]);
        }
        for(const int neighbor: neighbors){
            if(neighbor >= 0 && adjacency[static_cast<std::size_t>(neighbor)].size() <= 2){
                candidates.push_back(neighbor);
            }
        }
    }

    if(order.size() != static_cast<std::size_t>(vertex_count)){
        return {};
    }

    TreeDecompositionWidthTwoResult result;
    result.valid = true;
    result.bags.resize(static_cast<std::size_t>(vertex_count));
    std::vector<int> position(static_cast<std::size_t>(vertex_count));
    for(int index = 0; index < vertex_count; ++index){
        position[static_cast<std::size_t>(order[static_cast<std::size_t>(index)])] = index;
        auto& bag = result.bags[static_cast<std::size_t>(index)];
        const auto& separator = later_neighbors[static_cast<std::size_t>(index)];
        bag.reserve(1 + (separator[0] >= 0) + (separator[1] >= 0));
        bag.push_back(order[static_cast<std::size_t>(index)]);
        for(int neighbor: separator) if(neighbor >= 0) bag.push_back(neighbor);
        std::sort(bag.begin(), bag.end());
    }

    std::vector<int> component_roots;
    for(int index = 0; index < vertex_count; ++index){
        const auto& separator = later_neighbors[static_cast<std::size_t>(index)];
        if(separator[0] < 0){
            component_roots.push_back(index);
            continue;
        }
        int parent = position[static_cast<std::size_t>(separator[0])];
        if(separator[1] >= 0){
            parent = std::min(
                parent,
                position[static_cast<std::size_t>(separator[1])]
            );
        }
        result.tree_edges.emplace_back(index, parent);
    }
    for(std::size_t index = 1; index < component_roots.size(); ++index){
        result.tree_edges.emplace_back(
            component_roots[index - 1], component_roots[index]
        );
    }
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SPECIALIZED_STRUCTURAL_ANALYSIS_TREE_DECOMPOSITION_WIDTH_TWO_HPP_INCLUDED
