#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SOURCE_BELLMAN_FORD_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SOURCE_BELLMAN_FORD_HPP_INCLUDED

#include <algorithm>
#include <limits>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../connectivity/strongly_connected/strongly_connected_components.hpp"

template<class T>
struct BellmanFordEdge{
    int from;
    int to;
    T cost;
};

template<class T>
struct BellmanFordResult{
    std::vector<T> dist;
    std::vector<int> parent;
    std::vector<char> reachable;
    std::vector<char> negative;
    bool has_negative_cycle = false;
};

template<class T>
BellmanFordResult<T> bellman_ford(
    int n,
    const std::vector<BellmanFordEdge<T>>& edges,
    int source,
    T inf = std::numeric_limits<T>::max() / 4
){
    if(n < 0 || source < 0 || n <= source)[[unlikely]]{
        throw std::runtime_error("library assertion fault: range violation (bellman_ford).");
    }
    for(const auto& e: edges){
        if(e.from < 0 || n <= e.from || e.to < 0 || n <= e.to)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (bellman_ford).");
        }
    }

    BellmanFordResult<T> result;
    result.dist.assign(static_cast<std::size_t>(n), inf);
    result.parent.assign(static_cast<std::size_t>(n), -1);
    result.reachable.assign(static_cast<std::size_t>(n), 0);
    result.negative.assign(static_cast<std::size_t>(n), 0);
    result.dist[static_cast<std::size_t>(source)] = T(0);
    result.reachable[static_cast<std::size_t>(source)] = 1;

    using Edge = BellmanFordEdge<T>;
    const auto relax = [&](const Edge& e, bool apply){
        if(!result.reachable[e.from]) return false;
        const T candidate = result.dist[e.from] + e.cost;
        if(result.reachable[e.to] && !(candidate < result.dist[e.to])) return false;
        if(apply){
            result.reachable[e.to] = 1;
            result.dist[e.to] = candidate;
            result.parent[e.to] = e.from;
        }
        return true;
    };

    // Alternate directions so a chain ordered either way converges quickly.
    // A fixed budget keeps this preliminary work linear.
    constexpr int quick_passes = 16;
    for(int pass = 0; pass < std::min(n - 1, quick_passes); ++pass){
        bool updated = false;
        if(pass % 2 == 0){
            for(const auto& e: edges) updated |= relax(e, true);
        }else{
            for(auto it = edges.rbegin(); it != edges.rend(); ++it){
                updated |= relax(*it, true);
            }
        }
        if(!updated) return result;
    }
    if(std::none_of(edges.begin(), edges.end(), [&](const Edge& e){
        return relax(e, false);
    })) return result;

    std::vector<std::vector<int>> graph(static_cast<std::size_t>(n));
    for(const auto& e: edges) graph[e.from].push_back(e.to);
    // Each affected vertex is queued only once, even across multiple cycles.
    std::vector<int> queue;
    const auto propagate = [&](int start){
        result.has_negative_cycle = true;
        const auto mark = [&](int v){
            if(result.negative[v]) return;
            result.reachable[v] = result.negative[v] = 1;
            queue.push_back(v);
        };
        queue.clear();
        mark(start);
        for(std::size_t head = 0; head < queue.size(); ++head){
            for(int to: graph[queue[head]]) mark(to);
        }
    };

    if(n - 1 <= quick_passes){
        // The initial scans already covered every simple path.
        for(const auto& e: edges){
            if(!result.negative[e.to] && relax(e, false)) propagate(e.to);
        }
        return result;
    }

    // A cycle of strict predecessor updates already certifies a negative
    // cycle. Catch it before doing more work inside a large component.
    std::vector<int> owner(graph.size(), -1);
    for(int start = 0; start < n; ++start){
        int v = start;
        while(v != -1 && owner[v] == -1){
            owner[v] = start;
            v = result.parent[v];
        }
        if(v != -1 && owner[v] == start && !result.negative[v]) propagate(v);
    }

    if(result.negative[source]) return result;

    const auto scc = strongly_connected_components(graph);
    std::vector<std::vector<const Edge*>> internal(graph.size());
    std::vector<std::vector<const Edge*>> exits(scc.groups.size());
    std::vector<char> has_negative_edge(scc.groups.size(), 0);
    for(const auto& e: edges){
        const int id = scc.id[e.from];
        if(id != scc.id[e.to]){
            exits[id].push_back(&e);
        }else{
            internal[e.from].push_back(&e);
            if(e.cost < T(0)) has_negative_edge[id] = 1;
        }
    }

    // Component IDs are topologically ordered. All incoming distances
    // from earlier components are final when we process this group.
    std::vector<int> active, next;
    std::vector<char> queued(graph.size(), 0);
    for(int id = scc.id[source]; id < scc.count; ++id){
        const auto& group = scc.groups[id];
        if(result.negative[group.front()]) continue;
        active.clear();
        for(int v: group){
            if(result.reachable[v]) active.push_back(v);
        }
        if(active.empty()) continue;
        if(has_negative_edge[id]){
            // Revisit only tails whose distance improved. At pass k a
            // strict improvement in a k-vertex SCC proves a negative cycle.
            for(std::size_t pass = 0; !active.empty(); ++pass){
                const bool check_only = pass + 1 == group.size();
                next.clear();
                for(int v: active) queued[v] = 0;
                for(int v: active){
                    for(const Edge* e: internal[v]){
                        if(!relax(*e, !check_only)) continue;
                        if(check_only){
                            propagate(e->to);
                            break;
                        }
                        if(queued[e->to]) continue;
                        queued[e->to] = 1;
                        next.push_back(e->to);
                    }
                    if(result.negative[v]) break;
                }
                active.swap(next);
            }
            if(result.negative[group.front()]) continue;
        }else if(group.size() > 1){
            // Multi-source Dijkstra, with at most one entry per vertex.
            std::set<std::pair<T, int>> pending;
            for(int v: active) pending.emplace(result.dist[v], v);
            while(!pending.empty()){
                const int v = pending.begin()->second;
                pending.erase(pending.begin());
                for(const Edge* e: internal[v]){
                    const int to = e->to;
                    const T previous = result.dist[to];
                    if(!relax(*e, true)) continue;
                    pending.erase({previous, to});
                    pending.emplace(result.dist[to], to);
                }
            }
        }
        for(const Edge* e: exits[id]) relax(*e, true);
    }
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_SOURCE_BELLMAN_FORD_HPP_INCLUDED
