#ifndef CPPLIB_SRC_APPROXIMATE_GRAPH_PLANAR_VERTEX_COVER_HPP_INCLUDED
#define CPPLIB_SRC_APPROXIMATE_GRAPH_PLANAR_VERTEX_COVER_HPP_INCLUDED

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../algorithm/graph/specialized/structural_analysis/planarity_test.hpp"
#include "detail/undirected_graph.hpp"

namespace approximate::graph {
namespace detail {

inline constexpr std::size_t no_baker_node = std::numeric_limits<std::size_t>::max();

struct BakerDart {
    int from;
    int to;
    std::size_t next;
    std::size_t reverse = no_baker_node;
};

struct BakerBag {
    std::vector<int> vertices;
    std::vector<std::size_t> neighbors;
    std::size_t parent = no_baker_node;
    unsigned parent_bits = 0;
    unsigned own_bits = 0;
    std::vector<std::size_t> cost;
    std::vector<unsigned> choice;
};

inline unsigned baker_project(unsigned mask, unsigned positions){
    unsigned result = 0;
    unsigned bit = 1;
    while(positions != 0){
        const unsigned low = positions & (0U - positions);
        if(mask & low) result |= bit;
        positions ^= low;
        bit <<= 1;
    }
    return result;
}

// Solve a band exactly. Its auxiliary root has a spanning tree of depth
// at most three. Root edges are used only to construct the decomposition.
inline std::vector<bool> baker_solve_band(
    const std::vector<std::pair<int, int>>& edges,
    const std::vector<int>& tree_parent
){
    const int root = static_cast<int>(tree_parent.size()) - 1;
    const auto embedding = planar_embedding(root + 1, edges);
    if(!embedding) throw std::logic_error("Baker band is not planar");

    // Each dart labels a triangle obtained by putting a new center into
    // its face. The center is joined to each boundary corner, including
    // repeated corners of non-simple facial walks.
    std::vector<BakerDart> darts;
    for(int v = 0; v <= root; ++v){
        const auto& neighbors = (*embedding)[v];
        const std::size_t begin = darts.size();
        for(std::size_t i = 0; i < neighbors.size(); ++i){
            darts.push_back({v, neighbors[i], begin + (i + 1) % neighbors.size()});
        }
    }
    if(darts.empty()) return std::vector<bool>(root, false);

    std::vector<std::size_t> ordered;
    ordered.reserve(darts.size());
    for(std::size_t d = 0; d < darts.size(); ++d) ordered.push_back(d);
    planarity_test_internal::radix_sort_unsigned_64(ordered, [&](std::size_t d){
        const auto [u, v] = std::minmax(darts[d].from, darts[d].to);
        return (static_cast<std::uint64_t>(u) << 32) | static_cast<std::uint32_t>(v);
    });
    for(std::size_t i = 0; i < ordered.size(); i += 2){
        const auto a = ordered[i], b = ordered[i + 1];
        darts[a].reverse = b;
        darts[b].reverse = a;
    }

    std::vector<BakerBag> bags(darts.size());
    auto link = [&](std::size_t a, std::size_t b){
        bags[a].neighbors.push_back(b);
        bags[b].neighbors.push_back(a);
    };
    std::vector<bool> visited(darts.size(), false);
    std::size_t face_count = 0;
    for(std::size_t first = 0; first < darts.size(); ++first){
        if(visited[first]) continue;
        ++face_count;
        const int anchor = darts[first].from;
        std::size_t previous = no_baker_node;
        std::size_t d = first;
        do{
            if(visited[d]) throw std::logic_error("invalid facial walk");
            visited[d] = true;
            // Add the root paths of the triangle's three corners.
            // The face center's parent is the anchor; the auxiliary
            // vertices themselves are not part of the optimization.
            auto& vertices = bags[d].vertices;
            for(int v: {darts[d].from, darts[d].to, anchor}){
                while(v != root){
                    vertices.push_back(v);
                    v = tree_parent[v];
                }
            }
            std::sort(vertices.begin(), vertices.end());
            vertices.erase(std::unique(vertices.begin(), vertices.end()), vertices.end());
            // All spokes except the anchor spoke are non-tree edges.
            // Their dual edges form a path through the face's triangles.
            if(previous != no_baker_node) link(previous, d);
            previous = d;
            d = darts[darts[d].reverse].next;
        }while(d != first);
    }
    if(face_count + tree_parent.size() != darts.size() / 2 + 2){
        throw std::logic_error("Baker embedding violates Euler's formula");
    }
    // The dual edges complementary to the spanning tree form a tree.
    for(std::size_t d = 0; d < darts.size(); ++d){
        const auto& edge = darts[d];
        if(d > edge.reverse) continue;
        if(tree_parent[edge.from] == edge.to || tree_parent[edge.to] == edge.from){
            continue;
        }
        link(d, edge.reverse);
    }

    std::vector<std::size_t> traversal{0};
    bags[0].parent = 0;
    for(std::size_t i = 0; i < traversal.size(); ++i){
        const std::size_t p = traversal[i];
        for(const std::size_t c: bags[p].neighbors){
            if(c == bags[p].parent) continue;
            if(bags[c].parent != no_baker_node){
                throw std::logic_error("Baker dual cotree contains a cycle");
            }
            bags[c].parent = p;
            traversal.push_back(c);
            const auto& a = bags[p].vertices;
            const auto& b = bags[c].vertices;
            for(std::size_t x = 0, y = 0; x < a.size() && y < b.size();){
                if(a[x] < b[y]) ++x;
                else if(b[y] < a[x]) ++y;
                else{
                    bags[c].parent_bits |= 1U << x++;
                    bags[c].own_bits |= 1U << y++;
                }
            }
        }
    }
    if(traversal.size() != bags.size()){
        throw std::logic_error("Baker dual cotree is disconnected");
    }

    // Count a selected vertex only at the highest bag that contains it.
    // Every original edge is checked in each of its incident triangles.
    // Child states are minimized by their projection onto the intersection.
    const std::size_t inf = std::numeric_limits<std::size_t>::max() / 4;
    for(auto it = traversal.rbegin(); it != traversal.rend(); ++it){
        const std::size_t d = *it;
        auto& bag = bags[d];
        const unsigned count = 1U << bag.vertices.size();
        unsigned required = 0;
        if(darts[d].from != root && darts[d].to != root){
            for(const int v: {darts[d].from, darts[d].to}){
                const auto pos = std::lower_bound(
                    bag.vertices.begin(), bag.vertices.end(), v
                ) - bag.vertices.begin();
                required |= 1U << pos;
            }
        }
        bag.cost.assign(count, inf);
        for(unsigned mask = 0; mask < count; ++mask){
            if(required == 0 || (mask & required) != 0){
                bag.cost[mask] = std::popcount(mask & ~bag.own_bits);
            }
        }
        for(const std::size_t c: bag.neighbors){
            if(c == bag.parent) continue;
            auto& child = bags[c];
            const unsigned projections = 1U << std::popcount(child.own_bits);
            std::vector<std::size_t> best(projections, inf);
            child.choice.assign(projections, 0);
            for(unsigned mask = 0; mask < child.cost.size(); ++mask){
                const unsigned projected = baker_project(mask, child.own_bits);
                if(child.cost[mask] < best[projected]){
                    best[projected] = child.cost[mask];
                    child.choice[projected] = mask;
                }
            }
            for(unsigned mask = 0; mask < count; ++mask){
                const auto add = best[baker_project(mask, child.parent_bits)];
                if(bag.cost[mask] == inf || add == inf) bag.cost[mask] = inf;
                else bag.cost[mask] += add;
            }
            std::vector<std::size_t>().swap(child.cost);
        }
    }

    std::vector<bool> selected(root, false);
    std::vector<unsigned> masks(bags.size());
    masks[0] = static_cast<unsigned>(std::min_element(
        bags[0].cost.begin(), bags[0].cost.end()
    ) - bags[0].cost.begin());
    for(const std::size_t d: traversal){
        const auto& bag = bags[d];
        if(d != 0){
            masks[d] = bag.choice[baker_project(masks[bag.parent], bag.parent_bits)];
        }
        for(std::size_t i = 0; i < bag.vertices.size(); ++i){
            if((masks[d] >> i) & 1U) selected[bag.vertices[i]] = true;
        }
    }
    return selected;
}

}  // namespace detail

// Baker's shifting scheme for unweighted planar minimum vertex cover.
// Returns the selected vertex indices in increasing order.
[[nodiscard]] inline std::vector<std::size_t> baker_planar_vertex_cover(
    std::size_t vertex_count,
    const std::vector<std::pair<std::size_t, std::size_t>>& edges
){
    if(vertex_count >= static_cast<std::size_t>(std::numeric_limits<int>::max())){
        throw std::length_error("Baker vertex cover: too many vertices");
    }
    const int n = static_cast<int>(vertex_count);
    std::vector<bool> forced(n, false);
    std::vector<std::pair<int, int>> simple;
    simple.reserve(edges.size());
    for(const auto& [u, v]: edges){
        detail::validate_endpoint(vertex_count, u);
        detail::validate_endpoint(vertex_count, v);
        if(u == v) forced[u] = true;
        else simple.emplace_back(static_cast<int>(std::min(u, v)),
                                 static_cast<int>(std::max(u, v)));
    }
    planarity_test_internal::radix_sort_unsigned_64(simple, [](const auto& edge){
        return (static_cast<std::uint64_t>(edge.first) << 32)
            | static_cast<std::uint32_t>(edge.second);
    });
    simple.erase(std::unique(simple.begin(), simple.end()), simple.end());
    if(!is_planar_graph(n, simple)){
        throw std::invalid_argument("Baker vertex cover requires a planar graph");
    }

    std::vector<std::vector<int>> adjacency(n);
    for(const auto& [u, v]: simple){
        if(forced[u] || forced[v]) continue;
        adjacency[u].push_back(v);
        adjacency[v].push_back(u);
    }
    std::vector<int> depth(n, -1), parent(n, -1);
    std::vector<std::vector<int>> layers;
    std::vector<int> queue;
    for(int v = 0; v < n; ++v){
        if(depth[v] != -1 || adjacency[v].empty()) continue;
        depth[v] = 0;
        queue.clear();
        queue.push_back(v);
        for(std::size_t i = 0; i < queue.size(); ++i){
            const int u = queue[i];
            const int d = depth[u];
            if(static_cast<std::size_t>(d) == layers.size()) layers.emplace_back();
            layers[d].push_back(u);
            for(const int w: adjacency[u]){
                if(depth[w] != -1) continue;
                depth[w] = d + 1;
                parent[w] = u;
                queue.push_back(w);
            }
        }
    }

    std::vector<std::size_t> answer;
    std::vector<int> local_id(n, -1);
    for(int shift = 0; shift < 2; ++shift){
        std::vector<bool> selected = forced;
        if(!layers.empty()){
            const int last = static_cast<int>(layers.size()) - 1;
            int low = 0, high = std::min(last, 2 - shift);
            for(;;){
                std::vector<int> vertices;
                for(int d = low; d <= high; ++d){
                    for(const int v: layers[d]){
                        local_id[v] = static_cast<int>(vertices.size());
                        vertices.push_back(v);
                    }
                }
                const int root = static_cast<int>(vertices.size());
                std::vector<int> tree_parent(root + 1, root);
                std::vector<std::pair<int, int>> band_edges;
                for(const int v: vertices){
                    const int id = local_id[v];
                    if(depth[v] == low) band_edges.emplace_back(id, root);
                    else tree_parent[id] = local_id[parent[v]];
                    for(const int w: adjacency[v]){
                        if(v < w && low <= depth[w] && depth[w] <= high){
                            band_edges.emplace_back(id, local_id[w]);
                        }
                    }
                }
                const auto cover = detail::baker_solve_band(band_edges, tree_parent);
                for(std::size_t i = 0; i < cover.size(); ++i){
                    if(cover[i]) selected[vertices[i]] = true;
                }
                if(high == last) break;
                low = high;
                high = std::min(last, low + 2);
            }
        }
        std::vector<std::size_t> candidate;
        for(int v = 0; v < n; ++v){
            if(selected[v]) candidate.push_back(static_cast<std::size_t>(v));
        }
        if(shift == 0 || candidate.size() < answer.size()) answer = std::move(candidate);
    }
    return answer;
}

}  // namespace approximate::graph

#endif  // CPPLIB_SRC_APPROXIMATE_GRAPH_PLANAR_VERTEX_COVER_HPP_INCLUDED
