#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_CONSTRAINTS_SELECTION_MAXIMUM_CLIQUE_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_CONSTRAINTS_SELECTION_MAXIMUM_CLIQUE_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace maximum_clique_internal{

using Word = std::uint64_t;
constexpr int word_bits = 64;
using Masks = std::array<Word, word_bits>;

inline Masks adjacency_masks(
    const std::vector<std::vector<int>>& graph,
    const char* range_error,
    const char* directed_error
){
    const int n = static_cast<int>(graph.size());
    Masks adjacent{};
    for(int vertex = 0; vertex < n; ++vertex){
        for(int to: graph[vertex]){
            if(to < 0 || n <= to)[[unlikely]] throw std::runtime_error(range_error);
            if(to != vertex) adjacent[vertex] |= Word(1) << to;
        }
    }
    for(int vertex = 0; vertex < n; ++vertex){
        for(Word neighbors = adjacent[vertex]; neighbors != 0; neighbors &= neighbors - 1){
            const int to = std::countr_zero(neighbors);
            if(((adjacent[to] >> vertex) & 1U) == 0)[[unlikely]]{
                throw std::runtime_error(directed_error);
            }
        }
    }
    return adjacent;
}

inline std::vector<int> solve_masks(const Masks& adjacent, int n){
    const Word full = n == word_bits ? ~Word(0) : (Word(1) << n) - 1;
    Word best = 0;
    int best_size = 0;
    const auto expand = [&](auto&& self, Word candidates, Word clique, int size) -> void{
        if(size + std::popcount(candidates) <= best_size) return;
        std::array<int, word_bits> order, bounds;
        int count = 0;
        int color = 0;
        // Take one independent color class at a time to bound the remaining clique.
        for(Word remaining = candidates; remaining != 0;){
            ++color;
            for(Word choices = remaining; choices != 0;){
                const int vertex = std::countr_zero(choices);
                remaining ^= Word(1) << vertex;
                choices &= remaining & ~adjacent[vertex];
                order[count] = vertex;
                bounds[count++] = color;
            }
        }
        while(count > 0){
            --count;
            if(size + bounds[count] <= best_size) return;
            const int vertex = order[count];
            const Word bit = Word(1) << vertex;
            candidates ^= bit;
            const Word next = candidates & adjacent[vertex];
            if(next != 0){
                self(self, next, clique | bit, size + 1);
            }else if(best_size < size + 1){
                best = clique | bit;
                best_size = size + 1;
            }
        }
    };
    expand(expand, full, 0, 0);
    std::vector<int> result;
    result.reserve(best_size);
    for(; best != 0; best &= best - 1) result.push_back(std::countr_zero(best));
    return result;
}

struct Solver{
    int n;
    std::vector<std::vector<char>> adjacent;
    std::vector<int> clique;
    std::vector<int> best;

    void color_sort(std::vector<int>& vertices, std::vector<int>& colors){
        std::vector<int> order;
        std::vector<int> color_bound;
        std::vector<int> remaining = vertices;
        int color = 0;
        while(!remaining.empty()){
            color++;
            std::vector<int> next_remaining;
            std::vector<int> independent;
            for(int v: remaining){
                bool ok = true;
                for(int u: independent){
                    if(adjacent[static_cast<std::size_t>(v)][static_cast<std::size_t>(u)]){
                        ok = false;
                        break;
                    }
                }
                if(ok){
                    independent.push_back(v);
                    order.push_back(v);
                    color_bound.push_back(color);
                }else{
                    next_remaining.push_back(v);
                }
            }
            remaining.swap(next_remaining);
        }
        vertices.swap(order);
        colors.swap(color_bound);
    }

    void expand(std::vector<int> vertices, std::vector<int> colors){
        while(!vertices.empty()){
            if(static_cast<int>(clique.size()) + colors.back() <= static_cast<int>(best.size())) return;
            int v = vertices.back();
            vertices.pop_back();
            colors.pop_back();
            clique.push_back(v);

            std::vector<int> next_vertices;
            for(int u: vertices){
                if(adjacent[static_cast<std::size_t>(v)][static_cast<std::size_t>(u)]){
                    next_vertices.push_back(u);
                }
            }
            if(next_vertices.empty()){
                if(best.size() < clique.size()) best = clique;
            }else{
                std::vector<int> next_colors;
                color_sort(next_vertices, next_colors);
                expand(next_vertices, next_colors);
            }
            clique.pop_back();
        }
    }
};

} // namespace maximum_clique_internal

inline std::vector<int> maximum_clique(const std::vector<std::vector<int>>& graph){
    const int n = static_cast<int>(graph.size());
    if(graph.size() <= maximum_clique_internal::word_bits){
        const auto adjacent = maximum_clique_internal::adjacency_masks(graph,
            "library assertion fault: range violation (maximum_clique).",
            "library assertion fault: graph must be undirected (maximum_clique).");
        return maximum_clique_internal::solve_masks(adjacent, n);
    }
    maximum_clique_internal::Solver solver;
    solver.n = n;
    solver.adjacent.assign(static_cast<std::size_t>(n), std::vector<char>(static_cast<std::size_t>(n), 0));
    for(int v = 0; v < n; v++){
        for(int to: graph[static_cast<std::size_t>(v)]){
            if(to < 0 || n <= to)[[unlikely]]{
                throw std::runtime_error("library assertion fault: range violation (maximum_clique).");
            }
            if(to != v){
                solver.adjacent[static_cast<std::size_t>(v)][static_cast<std::size_t>(to)] = 1;
            }
        }
    }
    for(int i = 0; i < n; i++){
        for(int j = 0; j < n; j++){
            if(solver.adjacent[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] !=
               solver.adjacent[static_cast<std::size_t>(j)][static_cast<std::size_t>(i)])[[unlikely]]{
                throw std::runtime_error("library assertion fault: graph must be undirected (maximum_clique).");
            }
        }
    }

    std::vector<int> vertices(static_cast<std::size_t>(n));
    for(int i = 0; i < n; i++) vertices[static_cast<std::size_t>(i)] = i;
    std::vector<int> colors;
    solver.color_sort(vertices, colors);
    solver.expand(vertices, colors);
    std::sort(solver.best.begin(), solver.best.end());
    return solver.best;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_CONSTRAINTS_SELECTION_MAXIMUM_CLIQUE_HPP_INCLUDED
