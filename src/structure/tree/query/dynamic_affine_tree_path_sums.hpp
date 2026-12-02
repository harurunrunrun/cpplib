#ifndef CPPLIB_SRC_STRUCTURE_TREE_QUERY_DYNAMIC_AFFINE_TREE_PATH_SUMS_HPP_INCLUDED
#define CPPLIB_SRC_STRUCTURE_TREE_QUERY_DYNAMIC_AFFINE_TREE_PATH_SUMS_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>
#include "../../../algorithm/tree/decomposition/heavy_light_decomposition.hpp"
#include "../../../algorithm/tree/dynamic_programming/affine_path_sums.hpp"

// Dynamic rerooting DP on a fixed tree. Both traversal directions of an edge
// use the same affine map. Multipliers may be zero: no inversion is needed.
template<class T>
class DynamicAffineTreePathSums{
    struct Affine{
        T multiplier{1}, addend{};
        Affine after(const Affine& inner) const{
            return {multiplier * inner.multiplier, multiplier * inner.addend + addend};
        }
    };
    struct Aggregate{ Affine down, up; };
    struct Chain{ std::size_t offset, base; };
    int n;
    HeavyLightDecomposition hld;
    std::vector<T> values, light, mass, subtree_mass;
    std::vector<AffineTreeEdge<T>> edges;
    std::vector<int> parent_edge, edge_child, heavy, chain_id;
    std::vector<std::size_t> chain_offsets{0};
    std::vector<Aggregate> tree;
    static Aggregate combine(const Aggregate& l, const Aggregate& r){
        return {l.down.after(r.down), r.up.after(l.up)};
    }
    Aggregate make(int v) const{
        int h = heavy[v];
        if(h == -1) return {{T{}, light[v]}, {}};
        const auto& e = edges[parent_edge[h]];
        return {{e.multiplier, light[v] + e.addend * subtree_mass[h]},
                {e.multiplier, e.multiplier * light[v] + e.addend * (subtree_mass[0] - subtree_mass[h])}};
    }
    Chain chain(int head) const{
        const int id = chain_id[head];
        const auto offset = chain_offsets[id];
        return {offset, (chain_offsets[id + 1] - offset) / 2};
    }
    void set(int v, int head, Chain location){
        const auto [offset, base] = location;
        std::size_t p = base + (hld.in(v) - hld.in(head));
        tree[offset + p] = make(v);
        while((p >>= 1) != 0){
            tree[offset + p] = combine(tree[offset + 2 * p], tree[offset + 2 * p + 1]);
        }
    }
    Affine up_prefix(int head, int v) const{
        const auto [offset, base] = chain(head);
        Affine result;
        for(std::size_t r = base + (hld.in(v) - hld.in(head)); r > 1; r >>= 1){
            if(r & 1) result = result.after(tree[offset + --r].up);
        }
        return result;
    }
    T down(int v) const{
        const int h = hld.head(v);
        const auto [offset, base] = chain(h);
        if(v == h) return tree[offset + 1].down.addend;
        std::size_t p = base + (hld.in(v) - hld.in(h));
        Affine result = tree[offset + p].down;
        for(; p > 1; p >>= 1){
            if((p & 1) == 0) result = result.after(tree[offset + p + 1].down);
        }
        return result.addend;
    }
    void propagate(int v){
        while(true){
            const int h = hld.head(v);
            const Chain location = chain(h);
            const T old = tree[location.offset + 1].down.addend;
            set(v, h, location);
            int p = hld.parent(h); if(p == -1) break;
            const T& now = tree[location.offset + 1].down.addend;
            light[p] += edges[parent_edge[h]].multiplier * (now - old); v = p;
        }
    }
    void check_vertex(int v) const{ if(v < 0 || v >= n) throw std::out_of_range("dynamic affine tree vertex"); }
public:
    DynamicAffineTreePathSums(const std::vector<T>& a, const std::vector<AffineTreeEdge<T>>& initial_edges,
                             const std::vector<T>& vertex_mass = {}):
        n(static_cast<int>(a.size())), hld(n), values(a), light(a),
        mass(vertex_mass.empty() ? std::vector<T>(a.size(), T{1}) : vertex_mass), subtree_mass(mass),
        edges(initial_edges), parent_edge(n, -1), edge_child(edges.size()), heavy(n, -1), chain_id(n){
        if(mass.size() != a.size()) throw std::invalid_argument("dynamic affine tree mass size");
        if(static_cast<int>(edges.size()) != (n ? n-1 : 0)) throw std::invalid_argument("dynamic affine tree edge count");
        for(const auto& e: edges) hld.add_edge(e.u, e.v);
        hld.build();
        for(int e = 0; e < static_cast<int>(edges.size()); ++e){
            int v = hld.parent(edges[e].u) == edges[e].v ? edges[e].u : edges[e].v;
            parent_edge[v] = e; edge_child[e] = v;
            int p = hld.parent(v); if(hld.head(p) == hld.head(v)) heavy[p] = v;
        }
        for(int begin = 0; begin < n;){
            const int h = hld[begin];
            int end = begin + 1;
            for(int v = heavy[h]; v != -1; v = heavy[v]) ++end;
            chain_id[h] = static_cast<int>(chain_offsets.size()) - 1;
            const auto base = std::bit_ceil(static_cast<std::size_t>(end - begin));
            chain_offsets.push_back(chain_offsets.back() + 2 * base);
            begin = end;
        }
        tree.resize(chain_offsets.back());
        std::vector<T> dp(n);
        for(int v = 0; v < n; ++v) dp[v] = light[v] = a[v] * mass[v];
        for(int i = n - 1; i > 0; --i){
            int v = hld[i], p = hld.parent(v); const auto& e = edges[parent_edge[v]];
            const T contribution = e.multiplier * dp[v] + e.addend * subtree_mass[v];
            dp[p] += contribution; if(heavy[p] != v) light[p] += contribution;
            subtree_mass[p] += subtree_mass[v];
        }
        for(int begin = 0; begin < n;){
            const int h = hld[begin];
            const auto [offset, base] = chain(h);
            std::size_t leaf = offset + base;
            for(int v = h; v != -1; v = heavy[v]){
                tree[leaf++] = make(v);
                ++begin;
            }
            for(std::size_t p = base - 1; p > 0; --p){
                tree[offset + p] = combine(tree[offset + 2 * p], tree[offset + 2 * p + 1]);
            }
        }
    }
    int size() const{ return n; }
    void vertex_set(int v, const T& x){
        check_vertex(v); light[v] += mass[v] * (x - values[v]); values[v] = x; propagate(v);
    }
    void edge_set(int id, const T& multiplier, const T& addend){
        if(id < 0 || id >= static_cast<int>(edges.size())) throw std::out_of_range("dynamic affine tree edge");
        const int v = edge_child[id], p = hld.parent(v);
        if(heavy[p] != v) light[p] += (multiplier - edges[id].multiplier) * down(v)
                                      + (addend - edges[id].addend) * subtree_mass[v];
        edges[id].multiplier = multiplier; edges[id].addend = addend; propagate(p);
    }
    T path_sum(int root = 0) const{
        check_vertex(root);
        // 軽辺を越えるたびに部分木の頂点数は少なくとも半分になる。
        std::array<int, std::numeric_limits<unsigned>::digits> chain_ends;
        int count = 0;
        for(int v = root; v != -1; v = hld.parent(hld.head(v))) chain_ends[count++] = v;
        T outside{};
        int previous = -1;
        while(count > 0){
            const int v = chain_ends[--count], h = hld.head(v);
            if(previous != -1){
                const auto& e = edges[parent_edge[h]];
                const T excluding = outside + down(previous) - e.multiplier * down(h) - e.addend * subtree_mass[h];
                outside = e.multiplier * excluding + e.addend * (subtree_mass[0] - subtree_mass[h]);
            }
            if(h != v){
                const auto transform = up_prefix(h, v);
                outside = transform.multiplier * outside + transform.addend;
            }
            previous = v;
        }
        return outside + down(root);
    }
};

#endif  // CPPLIB_SRC_STRUCTURE_TREE_QUERY_DYNAMIC_AFFINE_TREE_PATH_SUMS_HPP_INCLUDED
