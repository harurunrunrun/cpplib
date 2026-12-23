#ifndef CPPLIB_SRC_ALGORITHM_MATCHING_GENERAL_GABOW_MATCHING_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATCHING_GENERAL_GABOW_MATCHING_HPP_INCLUDED

#include <algorithm>
#include <array>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

#include "incremental_tree_set_union_internal.hpp"

struct GabowMatchingResult{
    int cardinality;
    std::vector<int> mate;
};

namespace gabow_matching_detail{

inline constexpr int unlimited = std::numeric_limits<int>::max();

struct Edge{
    int from, to;
};

class Solver{
    int n;
    std::vector<std::size_t> offset;
    std::vector<int> neighbor, mate;
    using TreeSets = general_matching_detail::IncrementalTreeSetUnion;

    std::vector<int> dual, positive_base, first_leaf, next_leaf;
    std::vector<Edge> route, selected, lift_stack;

    // Build a maximal matching, giving scarce neighbors priority. Each degree
    // decreases monotonically and enters each of the four buckets at most once.
    int seed_matching(){
        constexpr std::size_t cutoff = 4;
        std::array<std::vector<int>, cutoff + 1> buckets;
        std::vector<std::size_t> degree(n);
        for(int v = 0; v < n; ++v){
            degree[v] = offset[v + 1] - offset[v];
            if(degree[v] <= cutoff) buckets[degree[v]].push_back(v);
        }
        int cardinality = 0, cursor = 0;
        while(cardinality < n / 2){
            int u = -1;
            for(std::size_t d = 1; d <= cutoff; ++d){
                auto& bucket = buckets[d];
                while(!bucket.empty() && degree[bucket.back()] != d) bucket.pop_back();
                if(!bucket.empty()){
                    u = bucket.back();
                    bucket.pop_back();
                    break;
                }
            }
            if(u == -1){
                while(cursor < n && degree[cursor] == 0) ++cursor;
                if(cursor == n) break;
                u = cursor++;
            }
            int partner = -1;
            for(auto i = offset[u]; i < offset[u + 1]; ++i){
                const int v = neighbor[i];
                if(degree[v] && (partner == -1 || degree[v] < degree[partner])){
                    partner = v;
                    if(degree[v] == 1) break;
                }
            }
            mate[u] = partner;
            mate[partner] = u;
            ++cardinality;
            degree[u] = degree[partner] = 0;
            for(int x: {u, partner}){
                for(auto i = offset[x]; i < offset[x + 1]; ++i){
                    const int v = neighbor[i];
                    if(degree[v] == 0) continue;
                    if(--degree[v] && degree[v] <= cutoff) buckets[degree[v]].push_back(v);
                }
            }
        }
        return cardinality;
    }

    // Expose a leaf in a positive blossom. The recorded grow edge or
    // contraction bridge splits its even path to the base into two arms.
    void expose(int v){
        int base = positive_base[v];
        while(true){
            while(v != base){
                const auto edge = route[v];
                selected.push_back(edge);
                if(edge.to != mate[v]) lift_stack.push_back({edge.to, mate[v]});
                v = edge.from;
            }
            if(lift_stack.empty()) return;
            const auto next = lift_stack.back();
            lift_stack.pop_back();
            v = next.from;
            base = next.to;
        }
    }

    void select_edge(int u, int v){
        selected.push_back({u, v});
        expose(u);
        expose(v);
    }


    // Edmonds search with weight 2 on matching edges and 0 elsewhere.
    // At clock t, outer vertices have y = dual[v] - t and inner vertices
    // have y = dual[v] + t. Only a change of label updates the intercept.
    bool find_shortest(TreeSets& sets, int clock_limit){
        // Clock t first permits augmenting paths with 2*t - 1 edges.
        const int limit = std::min(n / 2, clock_limit);
        int stop = limit + 1;
        int clock = 0;
        dual.assign(n, 1);
        route.assign(n, {-1, -1});
        // tree[v] is n if unseen, the free root if outer, or its bitwise
        // complement if inner. Depth refers to the original grow forest.
        std::vector<int> tree(n, n), depth(n, 0);
        std::vector<int> grow_at(n, limit + 1);
        sets.reset(n);
        for(int v = 0; v < n; ++v){
            if(mate[v] != -1) continue;
            tree[v] = v;
            sets.grow(n, v);
        }

        std::vector<std::vector<Edge>> events;
        auto scan = [&](int x){
            const int base = sets.find(x);
            for(std::size_t i = offset[x]; i < offset[x + 1]; ++i){
                const int y = neighbor[i];
                if(y == mate[x] || tree[y] < 0) continue;
                int time;
                if(tree[y] == n){
                    // With an unseen endpoint, the edge loses one unit of slack
                    // per tick. Its weight is zero and its unseen dual is one.
                    if(dual[x] >= stop - 1) continue;
                    time = dual[x] + 1;
                    // The first such edge grows y. If its mate grows first,
                    // scanning y as a new outer vertex examines all its edges.
                    if(time >= grow_at[y]) continue;
                    grow_at[y] = time;
                }else{
                    // Both intercepts have the same parity.
                    time = dual[x] + (dual[y] - dual[x]) / 2;
                    if(time < clock || time >= stop) continue;
                    if(tree[x] != tree[y]){
                        // The edge and the paths to different free roots
                        // already certify an augmentation at this clock.
                        stop = time;
                        if(stop == clock) return;
                        continue;
                    }
                    if(sets.find(y) == base) continue;
                }
                if(static_cast<std::size_t>(time) >= events.size()){
                    events.resize(static_cast<std::size_t>(time) + 1);
                }
                events[time].push_back({x, y});
            }
        };
        for(int v = 0; v < n; ++v){
            if(mate[v] == -1) scan(v);
        }

        std::vector<Edge> absorbed;
        std::size_t positive_count = 0;
        for(clock = 0; clock <= limit; ++clock){
            // A blossom acquires a positive dual only after its creation clock.
            positive_count = absorbed.size();
            if(clock == stop || static_cast<std::size_t>(clock) >= events.size()) break;
            while(clock < stop && !events[clock].empty()){
                const auto event = events[clock].back();
                events[clock].pop_back();
                const int x = event.from, y = event.to;
                if(tree[y] == n){
                    const int v = mate[y];
                    tree[y] = ~tree[x];
                    tree[v] = tree[x];
                    depth[y] = depth[x] + 1;
                    depth[v] = depth[y] + 1;
                    dual[y] = 1 - clock;
                    dual[v] = 1 + clock;
                    route[v] = {x, y};
                    sets.grow(x, y);
                    sets.grow(y, v);
                    scan(v);
                    continue;
                }
                // A formerly unseen endpoint may have changed its label since
                // insertion. Its newly scheduled event uses the new deadline.
                if(tree[y] < 0 || tree[x] != tree[y]
                        || dual[x] + (dual[y] - dual[x]) / 2 != clock) continue;
                int left = sets.find(x), right = sets.find(y);
                const auto begin = absorbed.size();
                // Bases are ancestors in the forest of grow edges. Lift the
                // deeper base so every lifted pair belongs to this odd cycle.
                while(left != right){
                    const bool lift_left = depth[left] >= depth[right];
                    int& base = lift_left ? left : right;
                    const int inner = mate[base];
                    const int parent = sets.find(route[base].from);
                    route[inner] = lift_left ? Edge{y, x} : Edge{x, y};
                    sets.link(base);
                    sets.link(inner);
                    absorbed.push_back({base, parent});
                    absorbed.push_back({inner, parent});
                    base = parent;
                }
                // Scan after the entire cycle is contracted. Its former inner
                // vertices each become outer exactly once.
                for(auto i = begin + 1; i < absorbed.size(); i += 2){
                    const int v = absorbed[i].from;
                    tree[v] = tree[x];
                    dual[v] += 2 * clock;
                    scan(v);
                }
            }
            if(clock == stop) break;
            std::vector<Edge>().swap(events[clock]);
        }
        if(stop > limit) return false;
        positive_base.resize(n);
        for(int v = 0; v < n; ++v){
            positive_base[v] = v;
            if(tree[v] != n) dual[v] += tree[v] < 0 ? stop : -stop;
        }
        // Replay only contractions strictly before the shortest-path clock.
        // The absorbing parent can itself have been absorbed later.
        while(positive_count > 0){
            const auto edge = absorbed[--positive_count];
            positive_base[edge.from] = positive_base[edge.to];
        }
        return true;
    }

    struct DfsFrame{
        int vertex;
        int leaf;
        std::size_t cursor;
    };

    DfsFrame start_scan(int vertex) const{
        const int leaf = first_leaf[vertex];
        return {vertex, leaf, offset[leaf]};
    }

    // The quotient is implicit. Each leaf scans its original adjacency at most once.
    bool next_tight_edge(DfsFrame& frame, Edge& edge) const{
        while(frame.leaf != -1){
            const int u = frame.leaf;
            const std::size_t end = offset[u + 1];
            while(frame.cursor != end){
                const int v = neighbor[frame.cursor++];
                if(dual[u] == -dual[v] && mate[u] != v){
                    edge = {u, v};
                    return true;
                }
            }
            frame.leaf = next_leaf[u];
            if(frame.leaf != -1) frame.cursor = offset[frame.leaf];
        }
        return false;
    }

    // Collect the new matching edges on the even alternating path from vertex to base.
    // For a grow edge the second subpath is empty. A blossom bridge needs both arms.
    void select_dfs_path(int vertex, int base, const std::vector<Edge>& dfs_route,
            std::vector<std::pair<int, int>>& pending){
        pending.emplace_back(vertex, base);
        while(!pending.empty()){
            auto [v, stop] = pending.back();
            pending.pop_back();
            while(v != stop){
                const Edge edge = dfs_route[v];
                select_edge(edge.from, edge.to);
                const int arm = positive_base[edge.to];
                const int partner = positive_base[mate[v]];
                if(arm != partner) pending.emplace_back(arm, partner);
                v = positive_base[edge.from];
            }
        }
    }

    int pack_paths(TreeSets& sets){
        constexpr int unseen = -1, linked = -2, endpoint = -3;
        std::vector<int> order(n, unseen);
        std::vector<Edge> dfs_route(n);
        std::vector<DfsFrame> stack;
        std::vector<std::pair<int, int>> pending;
        sets.reset(n);
        int clock = 0, count = 0;
        auto base_of = [&](int v){ return order[v] == linked ? sets.find(v) : v; };
        for(int root = 0; root < n; ++root){
            if(mate[root] != -1 || order[root] != unseen) continue;
            sets.grow(n, root);
            order[root] = ++clock;
            stack.push_back(start_scan(root));
            while(!stack.empty()){
                const int x = stack.back().vertex;
                Edge edge;
                if(!next_tight_edge(stack.back(), edge)){
                    stack.pop_back();
                    continue;
                }
                const int y = positive_base[edge.to];
                if(order[y] == unseen){
                    if(mate[y] == -1){
                        select_edge(edge.from, edge.to);
                        select_dfs_path(x, root, dfs_route, pending);
                        order[y] = endpoint;
                        ++count;
                        stack.clear();
                    }else{
                        const int z = positive_base[mate[y]];
                        sets.grow(x, y);
                        sets.grow(y, z);
                        order[y] = 0;
                        order[z] = ++clock;
                        dfs_route[z] = edge;
                        stack.push_back(start_scan(z));
                    }
                    continue;
                }
                int descendant = base_of(y);
                if(order[descendant] <= 0) continue;
                const int ancestor = base_of(x);
                if(order[descendant] <= order[ancestor]) continue;
                // The later outer base is a descendant. Push its branch bottom-up:
                // after the whole blossom is linked the DFS visits it top-down.
                while(descendant != ancestor){
                    const int inner = positive_base[mate[descendant]];
                    const int parent = base_of(positive_base[dfs_route[descendant].from]);
                    sets.link(descendant);
                    sets.link(inner);
                    order[descendant] = order[inner] = linked;
                    dfs_route[inner] = edge;
                    stack.push_back(start_scan(inner));
                    descendant = parent;
                }
            }
        }
        return count;
    }


public:
    Solver(int count, const std::vector<Edge>& edges, const std::vector<int>& index)
        : n(count), offset(static_cast<std::size_t>(n) + 1), mate(n, -1){
        if(edges.size() > neighbor.max_size() / 2){
            throw std::length_error("GabowMatching adjacency is too large");
        }
        for(const auto& e: edges){
            ++offset[index[e.from] + 1];
            ++offset[index[e.to] + 1];
        }
        for(int v = 0; v < n; ++v) offset[v + 1] += offset[v];
        auto cursor = offset;
        neighbor.resize(offset.back());
        for(const auto& e: edges){
            const int u = index[e.from], v = index[e.to];
            neighbor[cursor[u]++] = v;
            neighbor[cursor[v]++] = u;
        }
    }

    // Internal warm start: the CSR is symmetric, and initial is a valid
    // matching on exactly these vertices. Continue without reseeding.
    Solver(std::vector<std::size_t> offsets, std::vector<int> neighbors,
           std::vector<int> initial)
        : n(static_cast<int>(initial.size())), offset(std::move(offsets)),
          neighbor(std::move(neighbors)), mate(std::move(initial)){}

    GabowMatchingResult solve(int clock_limit, int phase_limit){
        int count = seed_matching();
        advance(count, clock_limit, phase_limit);
        return {count, std::move(mate)};
    }

    // Each phase starts with a fresh search. Between calls the caller
    // may augment the matching, updating count to reflect the change.
    std::vector<int>& matching(){ return mate; }

    // True iff we reached the phase limit below the trivial upper bound.
    bool advance(int& count, int clock_limit, int phase_limit){
        if(count == n / 2) return false;
        TreeSets sets(n + 1);
        while(count < n / 2 && phase_limit > 0 && find_shortest(sets, clock_limit)){
            first_leaf.assign(n, -1);
            next_leaf.resize(n);
            for(int v = 0; v < n; ++v){
                const int base = positive_base[v];
                next_leaf[v] = first_leaf[base];
                first_leaf[base] = v;
            }
            selected.clear();
            const int added = pack_paths(sets);
            if(added == 0) throw std::logic_error("GabowMatching: empty shortest-path phase");
            // All paths are vertex-disjoint. Delay writes until every path has
            // been lifted against the matching used to construct this phase.
            for(const auto& edge: selected){
                mate[edge.from] = edge.to;
                mate[edge.to] = edge.from;
            }
            count += added;
            --phase_limit;
        }
        return !phase_limit && count < n / 2;
    }
};

class Graph{
    int n_;
    std::vector<Edge> edges_;

public:
    explicit Graph(int vertex_count): n_(vertex_count){
        if(n_ < 0) throw std::runtime_error("GabowMatching: negative vertex count");
        if(n_ == std::numeric_limits<int>::max()){
            throw std::length_error("GabowMatching: vertex count is too large");
        }
    }

    int vertex_count() const noexcept{ return n_; }
    std::size_t edge_count() const noexcept{ return edges_.size(); }

    void check_endpoints(int u, int v) const{
        if(u < 0 || u >= n_ || v < 0 || v >= n_){
            throw std::runtime_error("GabowMatching::add_edge: vertex out of range");
        }
    }

    void add_edge(int u, int v){
        check_endpoints(u, v);
        if(u != v) edges_.push_back({u, v});
    }

    GabowMatchingResult solve(int clock_limit, int phase_limit) const{
        std::vector<int> result(n_, -1);
        int active = 0, count = 0;
        // Use the input order before allocating adjacency. -2 marks a vertex
        // with an incident edge that this first greedy pass has not matched.
        for(const auto& [u, v]: edges_){
            if(result[u] == -1){ result[u] = -2; ++active; }
            if(result[v] == -1){ result[v] = -2; ++active; }
            if(result[u] < 0 && result[v] < 0){
                result[u] = v;
                result[v] = u;
                if(++count == n_ / 2) break;
            }
        }
        const int missing = active / 2 - count;
        // When few paths remain in a dense graph, try a length-three repair
        // before building CSR. Contact[v] names a free neighbor of v at the
        // time it was scanned; recheck it before flipping a matched edge.
        if(missing > 0 && static_cast<std::size_t>(missing) <= edges_.size() / n_){
            std::vector<int> contact(n_, -1);
            for(const auto& edge: edges_){
                int root = edge.from, v = edge.to;
                if(result[root] >= 0) std::swap(root, v);
                if(result[root] >= 0 || result[v] < 0) continue;
                const int w = result[v], other = contact[w];
                if(other < 0 || other == root || result[other] >= 0){
                    contact[v] = root;
                    continue;
                }
                result[root] = v;
                result[v] = root;
                result[w] = other;
                result[other] = w;
                if(++count == active / 2) break;
            }
        }
        if(count == active / 2){
            if(active % 2) std::replace(result.begin(), result.end(), -2, -1);
            return {count, std::move(result)};
        }
        // Compact isolated vertices out of all subsequent phases. Reuse the
        // result array as the mapping from input vertex to compact vertex.
        std::vector<int> original;
        original.reserve(active);
        for(int v = 0; v < n_; ++v){
            if(result[v] == -1) continue;
            result[v] = static_cast<int>(original.size());
            original.push_back(v);
        }
        Solver solver(active, edges_, result);
        auto compact = solver.solve(clock_limit, phase_limit);
        for(int v = 0; v < active; ++v){
            const int partner = compact.mate[v];
            result[original[v]] = partner == -1 ? -1 : original[partner];
        }
        return {compact.cardinality, std::move(result)};
    }
};

}  // namespace gabow_matching_detail

class GabowMatching{
    gabow_matching_detail::Graph graph_;

public:
    explicit GabowMatching(int vertex_count): graph_(vertex_count){}

    int vertex_count() const noexcept{ return graph_.vertex_count(); }
    std::size_t edge_count() const noexcept{ return graph_.edge_count(); }
    void add_edge(int u, int v){ graph_.add_edge(u, v); }

    GabowMatchingResult solve() const{
        using gabow_matching_detail::unlimited;
        return graph_.solve(unlimited, unlimited);
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_MATCHING_GENERAL_GABOW_MATCHING_HPP_INCLUDED
