// competitive-verifier: STANDALONE

#include <algorithm>
#include <bit>
#include <cstddef>
#include <limits>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../src/algorithm/matching/general/gabow_matching.hpp"

namespace{

using Edge = std::pair<int, int>;

void require(bool condition, const char* message){
    if(!condition) throw std::runtime_error(message);
}

void check_result(int n, const std::vector<Edge>& edges, int expected,
                  const GabowMatchingResult& result){
    require(result.mate.size() == static_cast<std::size_t>(n), "wrong mate size");
    require(result.cardinality == expected, "suboptimal matching");
    std::vector<bool> has_edge(n);
    for(const auto& [u, v]: edges){
        if(u != v && result.mate[u] == v) has_edge[u] = has_edge[v] = true;
    }
    int pairs = 0;
    for(int u = 0; u < n; ++u){
        const int v = result.mate[u];
        if(v == -1) continue;
        require(0 <= v && v < n && u != v, "invalid endpoint");
        require(result.mate[v] == u && has_edge[u], "invalid matching edge");
        if(u < v) ++pairs;
    }
    require(pairs == expected, "mate and cardinality disagree");
}

void check_graph(int n, const std::vector<Edge>& edges, int expected){
    GabowMatching graph(n);
    for(const auto& [u, v]: edges) graph.add_edge(u, v);
    check_result(n, edges, expected, graph.solve());
}

// Enumerate the choices for the least remaining vertex of each subset.
int subset_oracle(int n, const std::vector<Edge>& edges){
    std::vector<unsigned> neighbors(n);
    for(const auto& [u, v]: edges){
        neighbors[u] |= 1U << v;
        neighbors[v] |= 1U << u;
    }
    std::vector<int> best(1U << n);
    for(unsigned mask = 1; mask < best.size(); ++mask){
        const int u = std::countr_zero(mask);
        const unsigned rest = mask & (mask - 1);
        best[mask] = best[rest];
        for(unsigned choices = rest & neighbors[u]; choices; choices &= choices - 1){
            const unsigned v_bit = choices & -choices;
            best[mask] = std::max(best[mask], 1 + best[rest ^ v_bit]);
        }
    }
    return best.back();
}

void test_small_graphs(){
    for(int n = 0; n <= 6; ++n){
        std::vector<Edge> possible;
        for(int u = 0; u < n; ++u){
            for(int v = u + 1; v < n; ++v) possible.emplace_back(u, v);
        }
        for(unsigned mask = 0; mask < (1U << possible.size()); ++mask){
            std::vector<Edge> edges;
            for(unsigned bits = mask; bits; bits &= bits - 1){
                edges.push_back(possible[std::countr_zero(bits)]);
            }
            check_graph(n, edges, subset_oracle(n, edges));
        }
    }
    std::mt19937 rng(170303998);
    for(int trial = 0; trial < 500; ++trial){
        const int n = 7 + static_cast<int>(rng() % 8);
        const unsigned density = rng() % 101;
        std::vector<Edge> edges;
        for(int u = 0; u < n; ++u){
            for(int v = u; v < n; ++v){
                if(rng() % 100 < density){
                    edges.emplace_back(u, v);
                    if(rng() % 8 == 0) edges.emplace_back(v, u);
                }
            }
        }
        std::shuffle(edges.begin(), edges.end(), rng);
        check_graph(n, edges, subset_oracle(n, edges));
    }
}

void test_odd_components(){
    // Deleting the five hubs leaves 31 disjoint triangles. Each hub can
    // match one extra vertex, and the other 26 triangles retain a free vertex.
    constexpr int triangles = 31, hubs = 5;
    std::vector<Edge> edges;
    for(int i = 0; i < triangles; ++i){
        const int base = 3 * i;
        edges.emplace_back(base, base + 1);
        edges.emplace_back(base + 1, base + 2);
        edges.emplace_back(base + 2, base);
        for(int j = 0; j < hubs; ++j){
            edges.emplace_back(base + (i + j) % 3, 3 * triangles + j);
        }
    }
    check_graph(3 * triangles + hubs, edges, triangles + hubs);
}

void test_blossom_lifting(){
    // Each component is a triangle and a 7-cycle with one bridge. Every
    // perfect matching uses the bridge. The two edge orders exercise lifting
    // in the weighted search and in the subsequent tight-edge DFS.
    std::vector<Edge> edges;
    auto cycle = [&](int start, int size){
        for(int i = 0; i < size; ++i){
            edges.emplace_back(start + i, start + (i + 1) % size);
        }
    };
    for(int base: {0, 10}){
        cycle(base, 3);
        cycle(base + 3, 7);
        edges.emplace_back(base, base + 4);
    }
    for(int base: {20, 30}){
        cycle(base, 7);
        cycle(base + 7, 3);
        edges.emplace_back(base + 3, base + 9);
        edges.emplace_back(base + 7, base + 8);  // Parallel triangle edge.
    }
    check_graph(40, edges, 20);
}

void test_nested_odd_cycles(){
    // Each three-edge ear adds a matched pair to the preceding odd cycle.
    // The final triangle and the fan are both odd. A perfect matching must
    // cross their bridge, which forces the matching through every layer.
    constexpr int layers = 2048;
    std::vector<Edge> edges;
    for(int i = 0; i < layers; ++i) edges.emplace_back(2 * i, 2 * i + 1);
    const int root = 2 * layers;
    for(int i = 0; i < layers; ++i){
        edges.emplace_back(i == 0 ? root : 2 * i - 1, 2 * i);
        edges.emplace_back(2 * i + 1, root);
    }
    edges.emplace_back(2 * layers - 1, root + 1);
    edges.emplace_back(root + 1, root + 2);
    edges.emplace_back(root + 2, root + 3);
    edges.emplace_back(root + 3, root + 1);
    check_graph(root + 4, edges, layers + 2);
}

void test_contracts(){
    bool rejected = false;
    try{ GabowMatching invalid(-1); }
    catch(const std::runtime_error&){ rejected = true; }
    require(rejected, "negative vertex count accepted");
    rejected = false;
    try{ GabowMatching invalid(std::numeric_limits<int>::max()); }
    catch(const std::length_error&){ rejected = true; }
    require(rejected, "unrepresentable vertex count accepted");

    GabowMatching graph(4);
    for(const auto& [u, v]: std::vector<Edge>{{-1, -1}, {4, 4}, {1, -1}, {4, 1}}){
        rejected = false;
        try{ graph.add_edge(u, v); }
        catch(const std::runtime_error&){ rejected = true; }
        require(rejected, "out-of-range edge accepted");
    }
    graph.add_edge(1, 1);
    graph.add_edge(1, 2);
    graph.add_edge(2, 1);
    require(graph.vertex_count() == 4 && graph.edge_count() == 2, "wrong metadata");
    const auto& view = graph;
    check_result(4, {{1, 2}}, 1, view.solve());
    check_result(4, {{1, 2}}, 1, view.solve());
    graph.add_edge(0, 1);
    graph.add_edge(2, 3);
    check_result(4, {{1, 2}, {0, 1}, {2, 3}}, 2, view.solve());
}

}  // namespace

int main(){
    test_contracts();
    test_small_graphs();
    test_odd_components();
    test_blossom_lifting();
    test_nested_odd_cycles();
}
