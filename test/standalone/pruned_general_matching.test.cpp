// competitive-verifier: STANDALONE

#include <algorithm>
#include <array>
#include <bit>
#include <limits>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../src/approximate/graph/pruned_general_matching.hpp"

namespace{

using approximate::graph::MatchingPruning;
using approximate::graph::PrunedGeneralMatching;
using Edge = std::pair<int, int>;

constexpr std::array modes{
    MatchingPruning::short_paths,
    MatchingPruning::few_phases,
    MatchingPruning::neighbor_prefix
};

struct Graph{
    int n;
    std::vector<Edge> edges;
};

void require(bool ok, const char* message){
    if(!ok) throw std::runtime_error(message);
}

void check_result(const Graph& graph, const auto& result, int expected){
    require(result.mate.size() == static_cast<std::size_t>(graph.n), "wrong mate size");
    require(result.cardinality == expected, "unexpected cardinality");
    std::vector<bool> present(graph.n);
    for(const auto& [u, v]: graph.edges){
        if(u != v && result.mate[u] == v) present[u] = present[v] = true;
    }
    int pairs = 0;
    for(int u = 0; u < graph.n; ++u){
        const int v = result.mate[u];
        if(v == -1) continue;
        require(0 <= v && v < graph.n && u != v, "invalid mate");
        require(result.mate[v] == u && present[u], "invalid matching edge");
        if(u < v) ++pairs;
    }
    require(pairs == expected, "mate disagrees with cardinality");
}

void check(const Graph& graph, std::array<int, 3> expected){
    const auto nonloops = std::count_if(graph.edges.begin(), graph.edges.end(),
        [](const Edge& e){ return e.first != e.second; });
    for(std::size_t i = 0; i < modes.size(); ++i){
        PrunedGeneralMatching solver(graph.n, modes[i]);
        for(const auto& [u, v]: graph.edges) solver.add_edge(u, v);
        require(solver.edge_count() == static_cast<std::size_t>(nonloops),
            "edge_count must include pruned and parallel input edges");
        check_result(graph, solver.solve(), expected[i]);
    }
}

void append_odd_cycle_pair(Graph& graph, int left_size, int right_size){
    const int left = graph.n, right = left + left_size;
    for(const auto& [start, size]: {Edge{left, left_size}, Edge{right, right_size}}){
        for(int i = 0; i < size; ++i){
            graph.edges.emplace_back(start + i, start + (i + 1) % size);
        }
    }
    graph.edges.emplace_back(left, right + 1);
    graph.n += left_size + right_size;
}

void test_path_and_phase_limits(){
    // Every perfect matching uses the bridge. The initial free vertices must
    // take the even arc on each odd cycle before crossing it.
    Graph boundary{0, {}};
    append_odd_cycle_pair(boundary, 31, 33);  // Augmenting path of length 63.
    check(boundary, {32, 32, 32});
    Graph longer{0, {}};
    append_odd_cycle_pair(longer, 33, 33);    // Length 65.
    check(longer, {32, 33, 33});

    Graph phases{0, {}};
    for(int size: {5, 7, 9, 11}) append_odd_cycle_pair(phases, size, size);
    check(phases, {32, 32, 32});
    // One path per component. Five different shortest lengths need five phases.
    append_odd_cycle_pair(phases, 13, 13);
    check(phases, {45, 44, 45});
}

void test_neighbor_limit(){
    // Two K17s. A perfect matching must use the sole bridge (0,17).
    Graph cliques{34, {}};
    for(int start: {0, 17}){
        for(int u = 0; u < 17; ++u){
            for(int v = u + 1; v < 17; ++v) cliques.edges.emplace_back(start + u, start + v);
        }
    }
    cliques.edges.emplace_back(0, 17);  // Seventeenth neighbor at both ends.
    check(cliques, {17, 17, 16});

    // Leave a slot at only the right endpoint. Parallel copies use one slot.
    Graph one_slot = cliques;
    const auto dropped = std::find(one_slot.edges.begin(), one_slot.edges.end(), Edge{17, 33});
    one_slot.edges.erase(dropped);
    one_slot.edges.insert(one_slot.edges.begin(), 20, Edge{17, 18});
    check(one_slot, {17, 17, 17});

    // If both bridge endpoints stay free, first-fit accepts even a late bridge.
    Graph greedy{34, {}};
    for(int start: {0, 17}){
        for(int u = 1; u < 17; u += 2) greedy.edges.emplace_back(start + u, start + u + 1);
    }
    greedy.edges.insert(greedy.edges.end(), cliques.edges.begin(), cliques.edges.end());
    check(greedy, {17, 17, 17});
}

int subset_optimum(const Graph& graph){
    std::vector<unsigned> adjacent(graph.n);
    for(const auto& [u, v]: graph.edges){
        adjacent[u] |= 1U << v;
        adjacent[v] |= 1U << u;
    }
    std::vector<int> dp(1U << graph.n);
    for(unsigned mask = 1; mask < dp.size(); ++mask){
        const int u = std::countr_zero(mask);
        const auto rest = mask & (mask - 1);
        dp[mask] = dp[rest];
        for(auto choices = adjacent[u] & rest; choices; choices &= choices - 1){
            dp[mask] = std::max(dp[mask], 1 + dp[rest ^ (choices & -choices)]);
        }
    }
    return dp.back();
}

void test_small_graphs(){
    // At n <= 12 every neighbor fits, every augmenting path fits, and a
    // maximal matching needs at most three more augmentations.
    std::mt19937 rng(170303998);
    for(int n = 0; n <= 12; ++n){
        Graph input{n, {}};
        for(int trial = 0; trial < 80; ++trial){
            input.edges.clear();
            const auto density = rng() % 101;
            for(int u = 0; u < n; ++u){
                for(int v = u; v < n; ++v){
                    if(rng() % 100 >= density) continue;
                    input.edges.emplace_back(u, v);
                    if(rng() % 3 == 0) input.edges.emplace_back(v, u);
                }
            }
            std::shuffle(input.edges.begin(), input.edges.end(), rng);
            const int optimum = subset_optimum(input);
            check(input, {optimum, optimum, optimum});
        }
    }
}

void test_api(){
    bool invalid_mode_rejected = false;
    try{ PrunedGeneralMatching invalid(1, static_cast<MatchingPruning>(99)); }
    catch(const std::invalid_argument&){ invalid_mode_rejected = true; }
    require(invalid_mode_rejected, "unknown pruning mode accepted");
    for(const auto mode: modes){
        bool rejected = false;
        try{ PrunedGeneralMatching invalid(-1, mode); }
        catch(const std::runtime_error&){ rejected = true; }
        require(rejected, "negative vertex count accepted");
        rejected = false;
        try{ PrunedGeneralMatching invalid(std::numeric_limits<int>::max(), mode); }
        catch(const std::length_error&){ rejected = true; }
        require(rejected, "unrepresentable vertex count accepted");

        PrunedGeneralMatching solver(4, mode);
        for(const auto& [u, v]: {Edge{-1, -1}, Edge{4, 4}, Edge{0, 4}}){
            rejected = false;
            try{ solver.add_edge(u, v); }
            catch(const std::runtime_error&){ rejected = true; }
            require(rejected, "out-of-range endpoint accepted");
        }
        Graph input{4, {{0, 0}, {1, 2}, {2, 1}}};
        for(const auto& [u, v]: input.edges) solver.add_edge(u, v);
        require(solver.vertex_count() == 4 && solver.edge_count() == 2, "incorrect counts");
        const auto& view = solver;
        check_result(input, view.solve(), 1);
        check_result(input, view.solve(), 1);
        for(const auto& [u, v]: {Edge{0, 1}, Edge{2, 3}}){
            solver.add_edge(u, v);
            input.edges.emplace_back(u, v);
        }
        check_result(input, view.solve(), 2);
    }
}

}  // namespace

int main(){
    test_path_and_phase_limits();
    test_neighbor_limit();
    test_small_graphs();
    test_api();
}
