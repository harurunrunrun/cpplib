// competitive-verifier: STANDALONE

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../src/approximate/graph/planar_vertex_cover.hpp"

namespace {

// Independently check that a small rotation system contains exactly the
// input edges and that each nontrivial component satisfies Euler's formula.
bool check_embedding(
    int n,
    const std::vector<std::pair<int, int>>& edges
){
    const auto embedding = planar_embedding(n, edges);
    if(!embedding) return false;
    std::vector<std::vector<int>> expected(n);
    for(const auto& [u, v]: edges){
        if(u == v) continue;
        expected[u].push_back(v);
        expected[v].push_back(u);
    }
    int m = 0;
    for(int u = 0; u < n; ++u){
        auto& row = expected[u];
        std::sort(row.begin(), row.end());
        row.erase(std::unique(row.begin(), row.end()), row.end());
        auto actual = (*embedding)[u];
        std::sort(actual.begin(), actual.end());
        if(actual != row) return false;
        m += static_cast<int>(row.size());
    }
    m /= 2;
    int active = 0, components = 0;
    std::vector<bool> seen(n, false);
    for(int u = 0; u < n; ++u){
        if(expected[u].empty()) continue;
        ++active;
        if(seen[u]) continue;
        ++components;
        std::vector<int> queue{u};
        seen[u] = true;
        for(std::size_t i = 0; i < queue.size(); ++i){
            for(int v: expected[queue[i]]){
                if(!seen[v]){
                    seen[v] = true;
                    queue.push_back(v);
                }
            }
        }
    }
    std::vector<std::vector<bool>> visited(n, std::vector<bool>(n, false));
    int faces = 0;
    for(int u = 0; u < n; ++u){
        for(int v: (*embedding)[u]){
            if(visited[u][v]) continue;
            ++faces;
            int a = u, b = v;
            do{
                if(visited[a][b]) return false;
                visited[a][b] = true;
                const auto& row = (*embedding)[b];
                const auto pos = std::find(row.begin(), row.end(), a);
                if(pos == row.end()) return false;
                const int c = row[(pos - row.begin() + 1) % row.size()];
                a = b;
                b = c;
            }while(a != u || b != v);
        }
    }
    return active - m + faces == 2 * components;
}

bool verify(
    std::size_t n,
    const std::vector<std::pair<std::size_t, std::size_t>>& edges,
    long long optimum
){
    using approximate::graph::baker_planar_vertex_cover;
    try{
        const auto cover = baker_planar_vertex_cover(n, edges);
        if(optimum < 0) return false;
        if(!std::is_sorted(cover.begin(), cover.end())) return false;
        std::vector<bool> selected(n, false);
        for(auto v: cover){
            if(v >= n || selected[v]) return false;
            selected[v] = true;
        }
        for(const auto& [u, v]: edges){
            if(!selected[u] && !selected[v]) return false;
        }
        const auto size = static_cast<long long>(cover.size());
        if(size < optimum || 2 * size > 3 * optimum) return false;
        if(n <= 64){
            std::vector<std::pair<int, int>> simple;
            for(const auto& [u, v]: edges){
                simple.emplace_back(static_cast<int>(u), static_cast<int>(v));
            }
            if(!check_embedding(static_cast<int>(n), simple)) return false;
        }
        return true;
    }catch(const std::out_of_range&){
        return optimum == -2;
    }catch(const std::invalid_argument&){
        return optimum == -1;
    }
}

}  // namespace

int main(){
    std::size_t queries;
    if(!(std::cin >> queries)) return 1;
    for(std::size_t i = 0; i < queries; ++i){
        std::size_t n, m;
        long long optimum;
        if(!(std::cin >> n >> m >> optimum)) return 1;
        std::vector<std::pair<std::size_t, std::size_t>> edges(m);
        for(auto& [u, v]: edges){
            if(!(std::cin >> u >> v)) return 1;
        }
        if(!verify(n, edges, optimum)){
            std::cerr << "Baker cover verification failed at case " << i << '\n';
            return 1;
        }
    }
    std::cout << "OK\n";
}
