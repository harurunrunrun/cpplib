#ifndef CPPLIB_SRC_ALGORITHM_MATCHING_FLOW_ADAPTIVE_CORE_COST_SCALING_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATCHING_FLOW_ADAPTIVE_CORE_COST_SCALING_HPP_INCLUDED

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <functional>
#include <limits>
#include <numeric>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

namespace adaptive_cost_scaling_detail {
// Optimize an already feasible integral flow without changing its balances.
struct Core {
    using Wide = __int128;
    using Cap = long long;
    struct Arc { Wide cost; Cap cap; int from, to; };
    struct Part { std::vector<int> vertices, edges; };
    struct Adjacency { std::vector<int> offset, ids; };
    struct Budget { Wide out = 0, in = 0, max = 0; };

    int n;
    Wide scale;
    std::vector<Arc> arcs;
    std::vector<Wide> price, negative_out, negative_in, excess;
    std::vector<int> position, cursor;

    explicit Core(int n) : n(n), scale(Wide(n) + 1), price(n),
        negative_out(n), negative_in(n), excess(n), position(n), cursor(n) {}

    int add_edge(int u, int v, Cap forward, Cap reverse, Cap cost) {
        assert(u != v && forward >= 0 && reverse >= 0);
        int id = static_cast<int>(arcs.size());
        Wide c = Wide(cost) * scale;
        arcs.push_back({c, forward, u, v});
        arcs.push_back({-c, reverse, v, u});
        return id;
    }

    Wide reduced(int id) const {
        const auto& a = arcs[id];
        return a.cost + price[a.from] - price[a.to];
    }
    void push(int id, Cap amount) {
        auto& a = arcs[id];
        a.cap -= amount;
        arcs[id ^ 1].cap += amount;
        excess[a.from] -= amount;
        excess[a.to] += amount;
    }
    Budget budget(const Part& part) {
        for (int u : part.vertices) negative_out[u] = negative_in[u] = 0;
        Budget b;
        for (int id : part.edges) {
            Wide r = reduced(id);
            if (r > 0) { id ^= 1; r = -r; }
            const auto& a = arcs[id];
            if (r >= 0 || !a.cap) continue;
            negative_out[a.from] = std::max(negative_out[a.from], -r);
            negative_in[a.to] = std::max(negative_in[a.to], -r);
            b.max = std::max(b.max, -r);
        }
        for (int u : part.vertices) {
            b.out += negative_out[u];
            b.in += negative_in[u];
        }
        return b;
    }
    bool prune(Part& part, const Budget& b) {
        auto end = std::remove_if(part.edges.begin(), part.edges.end(), [&](int id) {
            Wide r = reduced(id);
            if (r < 0) { id ^= 1; r = -r; }
            const auto& a = arcs[id];
            return a.cap && !arcs[id ^ 1].cap &&
                r > std::min(b.out - negative_out[a.from], b.in - negative_in[a.to]);
        });
        bool changed = end != part.edges.end();
        part.edges.erase(end, part.edges.end());
        return changed;
    }
    Adjacency adjacency(const Part& part) {
        int k = static_cast<int>(part.vertices.size());
        Adjacency g;
        g.offset.resize(k + 1);
        g.ids.resize(part.edges.size() * 2);
        for (int i = 0; i < k; ++i) position[part.vertices[i]] = i;
        for (int id : part.edges) {
            ++g.offset[position[arcs[id].from] + 1];
            ++g.offset[position[arcs[id].to] + 1];
        }
        std::partial_sum(g.offset.begin(), g.offset.end(), g.offset.begin());
        auto next = g.offset;
        for (int id : part.edges) {
            g.ids[next[position[arcs[id].from]]++] = id;
            g.ids[next[position[arcs[id].to]]++] = id ^ 1;
        }
        return g;
    }
    // Iterative Kosaraju on the residual arcs; reuse the paired CSR for both passes.
    std::vector<Part> split(const Part& part, const Adjacency& g) {
        int k = static_cast<int>(part.vertices.size());
        std::vector<int> order, stack, component(k, -1), next = g.offset;
        std::vector<unsigned char> seen(k);
        order.reserve(k); stack.reserve(k);
        for (int root = 0; root < k; ++root) if (!seen[root]) {
            seen[root] = 1; stack.push_back(root);
            while (!stack.empty()) {
                int u = stack.back();
                if (next[u] == g.offset[u + 1]) {
                    order.push_back(u); stack.pop_back(); continue;
                }
                int id = g.ids[next[u]++], v = position[arcs[id].to];
                if (arcs[id].cap && !seen[v]) { seen[v] = 1; stack.push_back(v); }
            }
        }
        int count = 0;
        for (auto it = order.rbegin(); it != order.rend(); ++it) if (component[*it] < 0) {
            component[*it] = count; stack.push_back(*it);
            while (!stack.empty()) {
                int u = stack.back(); stack.pop_back();
                for (int i = g.offset[u]; i < g.offset[u + 1]; ++i) {
                    int id = g.ids[i], v = position[arcs[id].to];
                    if (arcs[id ^ 1].cap && component[v] < 0) {
                        component[v] = count; stack.push_back(v);
                    }
                }
            }
            ++count;
        }
        if (count == 1) return {};
        std::vector<Part> parts(count);
        for (int i = 0; i < k; ++i) parts[component[i]].vertices.push_back(part.vertices[i]);
        for (int id : part.edges) {
            int u = component[position[arcs[id].from]], v = component[position[arcs[id].to]];
            if (u == v) parts[u].edges.push_back(id);
        }
        return parts;
    }
    // Reverse multi-source shortest paths from deficits, with nonnegative length r+eps.
    void global_price(const Part& part, const Adjacency& g, Wide eps) {
        const Wide inf = Wide(1) << 125;
        std::vector<Wide> dist(part.vertices.size(), inf);
        using Node = std::pair<Wide, int>;
        std::priority_queue<Node, std::vector<Node>, std::greater<Node>> heap;
        for (int u : part.vertices) if (excess[u] < 0) {
            dist[position[u]] = 0; heap.emplace(0, u);
        }
        Wide farthest = 0;
        while (!heap.empty()) {
            auto [d, u] = heap.top(); heap.pop();
            int i = position[u];
            if (dist[i] != d) continue;
            farthest = std::max(farthest, d);
            for (int j = g.offset[i]; j < g.offset[i + 1]; ++j) {
                int id = g.ids[j] ^ 1;
                const auto& a = arcs[id];
                if (!a.cap) continue;
                Wide length = reduced(id) + eps;
                assert(length >= 0);
                Wide nd = d + length;
                auto& dv = dist[position[a.from]];
                if (nd < dv) { dv = nd; heap.emplace(nd, a.from); }
            }
        }
        for (int u : part.vertices) {
            int i = position[u];
            price[u] -= dist[i] == inf ? farthest : dist[i];
            cursor[u] = g.offset[i];
        }
    }
    void refine(const Part& part, const Adjacency& g, Wide eps, bool use_global) {
        for (int id : part.edges) {
            Wide r = reduced(id);
            if (r > 0) { id ^= 1; r = -r; }
            if (r < 0 && arcs[id].cap) push(id, arcs[id].cap);
        }
        std::queue<int> active;
        for (int u : part.vertices) {
            cursor[u] = g.offset[position[u]];
            if (excess[u] > 0) active.push(u);
        }
        std::size_t work = 0, threshold = 4 * g.ids.size();
        bool updated = false;
        while (!active.empty()) {
            int u = active.front(); active.pop();
            int end = g.offset[position[u] + 1];
            while (excess[u] > 0) {
                if (use_global && !updated && part.vertices.size() >= 32 &&
                    part.edges.size() / part.vertices.size() >= 4 && work >= threshold) {
                    global_price(part, g, eps); updated = true;
                }
                if (cursor[u] == end) {
                    Wide best = Wide(1) << 125;
                    int best_pos = -1;
                    for (int i = g.offset[position[u]]; i < end; ++i) {
                        int id = g.ids[i]; ++work;
                        if (!arcs[id].cap) continue;
                        Wide r = reduced(id);
                        if (r < best) { best = r; best_pos = i; }
                    }
                    if (best_pos < 0) throw std::logic_error("active vertex has no residual arc");
                    if (best >= 0) price[u] -= best + eps;
                    cursor[u] = best_pos;
                    continue;
                }
                int id = g.ids[cursor[u]]; ++work;
                const auto& a = arcs[id];
                if (!a.cap || reduced(id) >= 0) { ++cursor[u]; continue; }
                int v = a.to;
                Cap amount = static_cast<Cap>(std::min<Wide>(excess[u], a.cap));
                if (excess[v] <= 0 && excess[v] + amount > 0) active.push(v);
                push(id, amount);
                if (!arcs[id].cap) ++cursor[u];
            }
        }
    }
    void solve(bool use_global = true) {
        Part initial;
        initial.vertices.resize(n);
        std::iota(initial.vertices.begin(), initial.vertices.end(), 0);
        for (int id = 0; id < static_cast<int>(arcs.size()); id += 2) initial.edges.push_back(id);
        std::vector<Part> pending;
        pending.push_back(std::move(initial));
        while (!pending.empty()) {
            Part part = std::move(pending.back()); pending.pop_back();
            Adjacency g;
            bool rebuild = true;
            while (!part.edges.empty()) {
                Budget b = budget(part);
                if (std::min(b.out, b.in) < scale) break;
                if (prune(part, b)) rebuild = true;
                if (part.edges.empty()) break;
                if (rebuild) {
                    g = adjacency(part);
                    auto children = split(part, g);
                    if (!children.empty()) {
                        for (auto& child : children) if (!child.edges.empty())
                            pending.push_back(std::move(child));
                        break;
                    }
                    rebuild = false;
                    b = budget(part);
                    if (std::min(b.out, b.in) < scale) break;
                }
                refine(part, g, (b.max + 3) / 4, use_global);
            }
        }
    }
};
} // namespace adaptive_cost_scaling_detail

#endif  // CPPLIB_SRC_ALGORITHM_MATCHING_FLOW_ADAPTIVE_CORE_COST_SCALING_HPP_INCLUDED
