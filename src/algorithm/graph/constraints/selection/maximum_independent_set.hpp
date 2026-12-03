#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_CONSTRAINTS_SELECTION_MAXIMUM_INDEPENDENT_SET_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_CONSTRAINTS_SELECTION_MAXIMUM_INDEPENDENT_SET_HPP_INCLUDED

#include <stdexcept>
#include <vector>
#include "maximum_clique.hpp"

inline std::vector<int> maximum_independent_set(const std::vector<std::vector<int>>& graph){
    const int n = static_cast<int>(graph.size());
    if(graph.size() <= maximum_clique_internal::word_bits){
        using maximum_clique_internal::Word;
        auto adjacent = maximum_clique_internal::adjacency_masks(graph,
            "library assertion fault: range violation (maximum_independent_set).",
            "library assertion fault: graph must be undirected (maximum_independent_set).");
        const Word mask = n == maximum_clique_internal::word_bits ? ~Word(0) : (Word(1) << n) - 1;
        for(int vertex = 0; vertex < n; ++vertex){
            adjacent[vertex] = mask & ~(adjacent[vertex] | (Word(1) << vertex));
        }
        return maximum_clique_internal::solve_masks(adjacent, n);
    }
    std::vector<std::vector<char>> adjacent(static_cast<std::size_t>(n), std::vector<char>(static_cast<std::size_t>(n), 0));
    for(int v = 0; v < n; v++){
        for(int to: graph[static_cast<std::size_t>(v)]){
            if(to < 0 || n <= to)[[unlikely]]{
                throw std::runtime_error("library assertion fault: range violation (maximum_independent_set).");
            }
            if(to != v) adjacent[static_cast<std::size_t>(v)][static_cast<std::size_t>(to)] = 1;
        }
    }
    for(int i = 0; i < n; i++){
        for(int j = 0; j < n; j++){
            if(adjacent[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] !=
               adjacent[static_cast<std::size_t>(j)][static_cast<std::size_t>(i)])[[unlikely]]{
                throw std::runtime_error("library assertion fault: graph must be undirected (maximum_independent_set).");
            }
        }
    }

    std::vector<std::vector<int>> complement(static_cast<std::size_t>(n));
    for(int i = 0; i < n; i++){
        for(int j = i + 1; j < n; j++){
            if(!adjacent[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)]){
                complement[static_cast<std::size_t>(i)].push_back(j);
                complement[static_cast<std::size_t>(j)].push_back(i);
            }
        }
    }
    return maximum_clique(complement);
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_CONSTRAINTS_SELECTION_MAXIMUM_INDEPENDENT_SET_HPP_INCLUDED
