#ifndef CPPLIB_SRC_APPROXIMATE_GRAPH_RANDOMIZED_GENERAL_MATCHING_HPP_INCLUDED
#define CPPLIB_SRC_APPROXIMATE_GRAPH_RANDOMIZED_GENERAL_MATCHING_HPP_INCLUDED

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../algorithm/matching/general/gabow_matching.hpp"

namespace approximate::graph{

struct RandomizedGeneralMatchingResult{
    int cardinality;
    std::vector<int> mate;
};

namespace randomized_matching_detail{

using Edges = std::vector<std::pair<int, int>>;
using Vec = std::vector<int>;
inline constexpr int exact_limit = 4096;

// One new seed per call. A caller may also pass an explicit seed to solve().
inline std::uint64_t fresh_seed(){
    static thread_local std::mt19937_64 generator([]{
        std::random_device rd;
        const auto tick = std::chrono::steady_clock::now().time_since_epoch().count();
        return (std::uint64_t(rd()) << 32) ^ rd() ^ std::uint64_t(tick);
    }());
    return generator();
}

class Random{
    std::uint64_t state;
public:
    explicit Random(std::uint64_t seed): state(seed){}
    int below(int n){
        std::uint64_t z = (state += 0x9e3779b97f4a7c15ULL);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        z ^= z >> 31;
        return int(((z >> 32) * n) >> 32);
    }
    void shuffle(Vec& a, int first, int end){
        for(int i = end - first; i > 1; --i)
            std::swap(a[first + i - 1], a[first + below(i)]);
    }
};

class Solver{
    int n;
    Random random;
    Vec off, adj, mate, roots;
    int active = 0;

    // Try to cover a whole component by even cycles. Each vertex needs
    // two distinct neighbors. No matching edges are committed on failure.
    struct Links{
        int degree = -1, a = -1, b = -1;
        int other(int prev) const{ return a ^ b ^ prev; }
        void select(int x, int y, Vec& todo){
            if(a < 0) a = y;
            else{
                b = y;
                todo.push_back(x);
            }
        }
    };
    using Rows = std::vector<Links>;

    static bool join_tips(int x, int y, Rows& link, Vec& todo){
        if(link[x].b >= 0 || link[y].b >= 0) return false;
        link[x].select(x,y,todo);
        link[y].select(y,x,todo);
        return true;
    }
    // The strict cover needs two neighbors everywhere. For a partial
    // cover also accept path ends and leave saturated neighbors alone.
    template<bool partial>
    bool propagate(Rows& link, Vec& todo, int& open){
        while(!todo.empty()){
            int x = todo.back();
            todo.pop_back();
            auto& s = link[x];
            if(!s.degree) continue;
            bool take = s.b < 0;
            for(int j = off[x]; j < off[x+1]; ++j){
                int y = adj[j];
                if(!link[y].degree || s.a == y || s.b == y) continue;
                if(take && join_tips(x,y,link,todo)) continue;
                if(!partial && take) return false;
                --link[y].degree;
                if(!partial && link[y].degree < 2) return false;
                if(link[y].degree == 2) todo.push_back(y);
            }
            if(!partial && s.b < 0) return false;
            s.degree = 0;
            --open;
        }
        return true;
    }

    // x is an endpoint, so the walk cannot enter a cycle.
    static int path_length(int x, const Rows& link){
        int prev = x, cur = link[x].a, len = 1;
        while(link[cur].b >= 0){
            int next = link[cur].other(prev);
            prev = cur;
            cur = next;
            ++len;
        }
        return len;
    }

    bool cover(const Vec& component, Rows& link, Vec& todo){
        int open = int(component.size());
        if(!propagate<false>(link,todo,open)) return false;
        if(open){
            // Try joining endpoints, preferring a long forced path.
            // Each path is walked at most twice, once from either end.
            int best = 0, u = -1, v = -1, alt = -1;
            for(int x: component){
                if(link[x].degree != 3 || link[x].a < 0) continue;
                int y = -1, z = -1;
                for(int j = off[x]; j < off[x+1]; ++j){
                    int w = adj[j];
                    if(w == link[x].a || !link[w].degree || link[w].a < 0) continue;
                    if(y < 0) y = w;
                    else if(w != y) z = w;
                }
                if(y < 0) continue;
                int len = path_length(x,link);
                if(len > best){ best = len; u = x; v = y; alt = z; }
            }
            if(u < 0) return false;
            if(!join_tips(u,v,link,todo) || !propagate<false>(link,todo,open) || open){
                // There is at most one other choice at a degree-three tip.
                if(alt < 0) return false;
                todo.clear();
                open = int(component.size());
                for(int x: component){
                    link[x] = {off[x+1]-off[x]};
                    if(link[x].degree == 2) todo.push_back(x);
                }
                if(!join_tips(u,alt,link,todo) || !propagate<false>(link,todo,open) || open) return false;
            }
        }
        // Reuse the zeroed counts as tentative partners plus one.
        for(int x: component){
            if(link[x].degree) continue;
            int p = x, q = link[x].a;
            do{
                if(link[q].degree) return false;  // odd cycle
                link[p].degree = q+1;
                link[q].degree = p+1;
                p = link[q].other(p);
                q = link[p].other(q);
            }while(p != x);
        }
        for(int x: component) mate[x] = link[x].degree-1;
        return true;
    }

    // Keep useful paths when a few missing edges or extra chords
    // obstruct a complete even-cycle cover. The CSR is simple here.
    void seed_paths(){
        Rows link(n);
        Vec todo;
        int open = n;
        for(int x = 0; x < n; ++x){
            link[x].degree = off[x+1]-off[x];
            if(link[x].degree == 2) todo.push_back(x);
        }
        for(int x = 0; x < n; ++x)
            if(link[x].degree == 1) todo.push_back(x);
        propagate<true>(link,todo,open);
        // Count path lengths in buckets. A path is walked at most once
        // from each end per round. Recheck a tip after every propagation.
        Vec head(n,-1), next(n);
        for(int round = 0; round < 3; ++round){
            int longest = 0;
            for(int x = n-1; x >= 0; --x){
                if(link[x].degree != 3 || link[x].a < 0) continue;
                int len = path_length(x,link);
                longest = std::max(longest,len);
                next[x] = head[len];
                head[len] = x;
            }
            if(!longest) break;
            for(int len = longest; len > 0; --len){
                for(int x = head[len]; x >= 0; x = next[x]){
                    if(link[x].degree != 3) continue;
                    for(int j = off[x]; j < off[x+1]; ++j){
                        int y = adj[j];
                        if(link[x].a == y || !link[y].degree || link[y].a < 0) continue;
                        if(join_tips(x,y,link,todo)) propagate<true>(link,todo,open);
                        break;
                    }
                }
                head[len] = -1;
            }
        }
        // Start at the ends of open paths, then traverse the cycles.
        for(int pass = 0; pass < 2; ++pass){
            for(int root = 0; root < n; ++root){
                if(!pass && link[root].b >= 0) continue;
                int prev = -1, x = root;
                while(x >= 0 && mate[x] < 0){
                    int y = link[x].a == prev ? link[x].b : link[x].a;
                    if(y < 0 || mate[y] >= 0) break;
                    mate[x] = y;
                    mate[y] = x;
                    prev = y;
                    x = link[y].other(x);
                }
            }
        }
        for(int x = 0; x < n; ++x){
            for(int j = off[x]; j < off[x+1] && mate[x] < 0; ++j){
                int y = adj[j];
                if(mate[y] >= 0) continue;
                mate[x] = y;
                mate[y] = x;
            }
        }
    }

    // Only for building the alternative matching on a simple graph.
    // No cycle uses a bridge. Removing these edges isolates cycle covers
    // from pendant trees and odd blocks, even when there are no leaves.
    void strip_bridges(){
        Vec from(n,-1), in(n,-1), low(n), next = off;
        int time = 0;
        for(int root = 0; root < n; ++root){
            if(in[root] >= 0) continue;
            int x = root;
            in[x] = low[x] = time++;
            while(x >= 0){
                if(next[x] == off[x+1]){
                    int p = from[x];
                    if(p >= 0) low[p] = std::min(low[p],low[x]);
                    x = p;
                    continue;
                }
                int y = adj[next[x]++];
                if(y == from[x]) continue;
                if(in[y] >= 0) low[x] = std::min(low[x],in[y]);
                else{
                    from[y] = x;
                    in[y] = low[y] = time++;
                    x = y;
                }
            }
        }
        int end = 0;
        for(int x = 0; x < n; ++x){
            int start = off[x];
            off[x] = end;
            for(int j = start; j < off[x+1]; ++j){
                int y = adj[j];
                if(from[y] == x && low[y] > in[x]) continue;
                if(from[x] == y && low[x] > in[y]) continue;
                adj[end++] = y;
            }
        }
        off[n] = end;
    }

    int seed_cycles(){
        Rows link(n);
        Vec component, todo;
        component.reserve(active);
        todo.reserve(active);
        int count = 0;
        for(int s = 0; s < n; ++s){
            if(link[s].degree >= 0 || off[s+1]-off[s] != 2) continue;
            component.assign(1, s);
            link[s].degree = 2;
            todo.clear();
            bool leaf = false;
            for(std::size_t k = 0; k < component.size(); ++k){
                int x = component[k];
                leaf |= link[x].degree == 1;
                if(link[x].degree == 2) todo.push_back(x);
                for(int i = off[x]; i < off[x+1]; ++i){
                    int y = adj[i];
                    if(link[y].degree >= 0) continue;
                    link[y].degree = off[y+1]-off[y];
                    component.push_back(y);
                }
            }
            if(!leaf && component.size()%2 == 0 && cover(component, link, todo))
                count += int(component.size()/2);
        }
        if(!count || 2*count == active) return count;
        // Only whole components were solved. No surviving row has an
        // edge to a covered vertex.
        int end = 0;
        for(int x = 0; x < n; ++x){
            int start = off[x];
            off[x] = end;
            if(mate[x] >= 0) continue;
            for(int j = start; j < off[x+1]; ++j) adj[end++] = adj[j];
        }
        off[n] = end;
        return count;
    }

    // Replace a chain with an even number of degree-two vertices by one
    // edge. Walk it from both ends, changing only the endpoint incidences.
    // A pure cycle has no such endpoint and is left to the degree buckets.
    Vec chains;
    void suppress(){
        int removed = 0;
        auto degree = [&](int v){ return off[v+1] - off[v]; };
        for(int x = 0; x < n; ++x){
            if(degree(x) == 2) continue;
            for(int i = off[x]; i < off[x+1]; ++i){
                int first = adj[i];
                if(degree(first) != 2) continue;
                int v = first, prev = x, len = 0;
                while(degree(v) == 2){
                    int w = adj[off[v]] ^ adj[off[v]+1] ^ prev;
                    prev = v;
                    v = w;
                    ++len;
                }
                if(len % 2) continue;
                adj[i] = v;
                if(mate[first] != -1) continue;
                chains.push_back(len);
                chains.push_back(x);
                prev = x;
                for(v = first; degree(v) == 2; ){
                    chains.push_back(v);
                    mate[v] = -2;
                    int w = adj[off[v]] ^ adj[off[v]+1] ^ prev;
                    prev = v;
                    v = w;
                }
                chains.push_back(v);
                removed += len;
            }
        }
        if(!removed) return;
        Vec seen(n, -1);
        int end = 0;
        for(int x = 0; x < n; ++x){
            int start = off[x];
            off[x] = end;
            if(mate[x] == -2){ mate[x] = -1; continue; }
            for(int i = start; i < off[x+1]; ++i){
                int v = adj[i];
                if(x == v || seen[v] == x) continue;
                seen[v] = x;
                adj[end++] = v;
            }
        }
        off[n] = end;
    }
    int lift(){
        int gain = 0;
        for(std::size_t k = 0; k < chains.size(); ){
            int len = chains[k++];
            int x = chains[k], y = chains[k+len+1];
            // Multiple chains may induce the same edge. Only the first
            // one that uses the edge consumes the two endpoints.
            bool take = mate[x] == y;
            for(int j = take ? 0 : 1; j <= len; j += 2){
                int u = chains[k+j], v = chains[k+j+1];
                mate[u] = v;
                mate[v] = u;
            }
            k += len+2;
            gain += len/2;
        }
        return gain;
    }

    // Long paths and isolated padding can disguise a small instance.
    // Only use mate as an index after confirming the reduced size.
    int compact_exact(){
        Vec vertices;
        for(int x = 0; x < n; ++x){
            if(off[x] == off[x+1]) continue;
            if(int(vertices.size()) == exact_limit) return -1;
            vertices.push_back(x);
        }
        int size = int(vertices.size());
        GabowMatching solver(size);
        for(int i = 0; i < size; ++i) mate[vertices[i]] = i;
        for(int x: vertices){
            for(int j = off[x]; j < off[x+1]; ++j){
                int y = adj[j];
                if(x < y) solver.add_edge(mate[x],mate[y]);
            }
        }
        auto result = solver.solve();
        for(int i = 0; i < size; ++i){
            int v = result.mate[i];
            mate[vertices[i]] = v < 0 ? -1 : vertices[v];
        }
        return result.cardinality;
    }

    // Build an independent set I of local degree minima.
    // Try matching its neighbors into I. Propagate any
    // unsaturated neighbor back through these pairs, deleting from I
    // until its whole neighborhood is matched into the remaining I.
    int crown(const Vec& degree, const Vec& order, int high){
        Vec head(high+1, -1), next(n), bad, bucket(n), size(n);
        std::vector<unsigned char> side(n);
        // Hashes suggest candidates and their priority. Independence
        // and the matched neighborhood are checked on actual edges.
        const std::uint64_t salt = random.below(std::numeric_limits<int>::max()) + 1ULL;
        for(int x: order){
            if(!degree[x]) continue;
            bool least = true, tied = false;
            std::uint64_t signature = 0;
            for(int i = off[x]; i < off[x+1]; ++i){
                std::uint64_t t = (salt + std::uint64_t(adj[i])) * 0x9e3779b97f4a7c15ULL;
                signature += (t ^ (t >> 27)) * 0x94d049bb133111ebULL;
                if(degree[x] > degree[adj[i]]){ least = false; break; }
                tied |= degree[x] == degree[adj[i]];
            }
            if(!least) continue;
            side[x] = tied ? 3 : 1;
            bucket[x] = int(signature % n);
            ++size[bucket[x]];
        }
        for(int x: order){
            // Allow tied minima when a group could cover its whole
            // neighborhood. Always check independence, even on a hash hit.
            if(side[x] == 3){
                side[x] = size[bucket[x]] >= degree[x];
                if(side[x]){
                    for(int j = off[x]; j < off[x+1]; ++j){
                        if(side[adj[j]] == 1){ side[x] = 0; break; }
                    }
                }
            }
            if(!side[x]) continue;
            int d = degree[x];
            next[x] = head[d];
            head[d] = x;
        }
        int pairs = 0;
        auto match_bucket = [&](int d, bool priority){
            for(int x = head[d]; x >= 0; x = next[x]){
                if((size[bucket[x]] >= d) != priority) continue;
                for(int i = off[x]; i < off[x+1]; ++i){
                    int y = adj[i];
                    side[y] = 2;
                    if(mate[x] < 0 && mate[y] < 0){
                        mate[x] = y;
                        mate[y] = x;
                        ++pairs;
                    }
                }
            }
        };
        for(int d = high; d > 0; --d) match_bucket(d, true);
        for(int d = high; d > 0; --d) match_bucket(d, false);
        for(int x = 0; x < n; ++x)
            if(side[x] == 2 && mate[x] < 0) bad.push_back(x);
        for(std::size_t k = 0; k < bad.size(); ++k){
            int x = bad[k];
            for(int i = off[x]; i < off[x+1]; ++i){
                int y = adj[i];
                if(side[y] != 1) continue;
                side[y] = 0;
                if(mate[y] >= 0){
                    bad.push_back(mate[y]);
                    mate[mate[y]] = -1;
                    mate[y] = -1;
                    --pairs;
                }
            }
        }
        return pairs;
    }

    // For large low-degree inputs a stack is cheaper than maintaining
    // doubly linked degree buckets. Each live degree reaches one at most
    // once. Randomize the starting vertex of the circular fallback scan.
    int light_seed(int& upper){
        std::vector<signed char> degree(n);
        Vec stack(n);
        // For larger rows, randomize in CSR order to keep writes sequential.
        const bool eager = off[n] > 4LL*n;
        if(eager){
            for(int x = 0; x < n; ++x){
                int d = off[x+1]-off[x];
                if(d >= 2) std::swap(adj[off[x]], adj[off[x]+random.below(d)]);
            }
        }
        int top = 0, next = random.below(n);
        for(int x = 0; x < n; ++x){
            degree[x] = static_cast<signed char>(off[x+1] - off[x]);
            stack[top] = x;
            top += degree[x] == 1;
        }
        auto erase = [&](int x){
            for(int i = off[x]; i < off[x+1]; ++i){
                int v = adj[i];
                // A deleted vertex stays nonpositive. Each incidence
                // decrements it at most once, and the input degree is <= 127.
                if(--degree[v] == 1) stack[top++] = v;
            }
        };
        int count = 0, left = n;
        // A leaf can always be matched to its sole neighbor. Isolates
        // created before the first arbitrary choice tighten the bound.
        while(top || left){
            int x;
            if(top) x = stack[--top];
            else{
                if(left == n){
                    int live = active;
                    if(count){
                        live = 0;
                        for(auto d: degree) live += d > 0;
                    }
                    upper = count + live/2;
                    if(!live) break;
                }
                x = next;
                if(++next == n) next = 0;
                --left;
            }
            if(degree[x] <= 0) continue;
            int j = off[x];
            if(!eager && degree[x] > 1) std::swap(adj[j], adj[j+random.below(off[x+1]-j)]);
            while(degree[adj[j]] <= 0) ++j;
            int y = adj[j];
            mate[x] = y;
            mate[y] = x;
            ++count;
            bool leaf = degree[x] == 1;
            degree[x] = degree[y] = 0;
            if(!leaf) erase(x);
            erase(y);
        }
        return count;
    }

    // Intrusive degree buckets. Each live incidence is deleted once.
    // A bucket decrease lowers the lower bound by at most one.
    int seed(){
        Vec degree(n), order(n);
        int high = 0;
        for(int x = 0; x < n; ++x){
            degree[x] = off[x+1] - off[x];
            high = std::max(high, degree[x]);
        }
        std::iota(order.begin(), order.end(), 0);
        random.shuffle(order, 0, n);
        int count = crown(degree, order, high);
        Vec head(high+1, -1), next(n), prev(n);
        int low = high+1;
        auto insert = [&](int x){
            int d = degree[x];
            if(!d) return;
            low = std::min(low, d);
            next[x] = head[d];
            if(head[d] >= 0) prev[head[d]] = x;
            head[d] = x;
            prev[x] = -1;
        };
        auto erase = [&](int x){
            if(prev[x] >= 0) next[prev[x]] = next[x];
            else head[degree[x]] = next[x];
            if(next[x] >= 0) prev[next[x]] = prev[x];
        };
        if(count){
            for(int x = 0; x < n; ++x){
                if(mate[x] >= 0){
                    degree[x] = 0;
                    continue;
                }
                for(int j = off[x]; j < off[x+1]; ++j)
                    degree[x] -= mate[adj[j]] >= 0;
            }
        }
        for(int x: order) insert(x);
        for(;;){
            while(low <= high && head[low] < 0) ++low;
            if(low > high) return count;
            int x = head[low], y = -1;
            for(int i = off[x]; i < off[x+1]; ++i){
                int v = adj[i];
                if(degree[v] && (y < 0 || degree[v] < degree[y])){
                    y = v;
                    if(degree[v] == low) break;
                }
            }
            assert(y >= 0);
            erase(x);
            erase(y);
            mate[x] = y;
            mate[y] = x;
            ++count;
            degree[x] = degree[y] = 0;
            for(int u: {x, y}){
                for(int i = off[u]; i < off[u+1]; ++i){
                    int v = adj[i];
                    if(degree[v]){
                        erase(v);
                        --degree[v];
                        insert(v);
                    }
                }
            }
        }
    }

    // Positive/negative labels indicate an outer/inner vertex. The
    // magnitude identifies the root. Only outer vertices have a base.
    Vec label, parent, pred, bridge, queue;
    std::vector<unsigned char> used;
    Edges joins, pending;
    int tail = 0;
    bool light = false, try_cycles = false, direct = false;

    int base(int x){
        while(parent[x] >= 0){
            int p = parent[x];
            if(parent[p] < 0) return p;
            x = parent[x] = parent[p];
        }
        return x;
    }
    void push(int x, int tree){
        label[x] = tree;
        parent[x] = -1 - tail;
        queue[tail++] = x;
    }
    // Shrink along the arm with the later discovery number. Each step
    // promotes one inner vertex and stores its oriented expansion edge.
    void shrink(int x, int y){
        int a = base(x), b = base(y);
        while(a != b){
            if(parent[a] > parent[b]){
                std::swap(a, b);
                std::swap(x, y);
            }
            const int i = mate[a], up = base(pred[a]);
            assert(i >= 0 && label[i] == -label[x]);
            pred[i] = ~x;
            bridge[i] = y;
            label[i] = label[x];
            queue[tail++] = i;
            parent[i] = parent[a] = up;
            a = up;
        }
    }
    // Redirect x towards y, leaving mate[y] for the caller. A negative
    // predecessor splits a blossom path into two arms. Unwind iteratively.
    void flip(int x, int y){
        for(;;){
            int old = mate[x];
            mate[x] = y;
            if(old < 0 || mate[old] != x){
                if(pending.empty()) return;
                x = pending.back().first;
                y = pending.back().second;
                pending.pop_back();
            }else if(pred[x] >= 0){
                x = pred[x];
                y = old;
                mate[y] = x;
            }else{
                int a = ~pred[x], b = bridge[x];
                pending.emplace_back(b, a);
                x = a;
                y = b;
            }
        }
    }
    void grow(int x, int y, int tree){
        int z = mate[y];
        label[y] = -tree;
        pred[z] = x;
        push(z, tree);
    }

    static constexpr int hub_limit = 512;
    static constexpr int degree_limit = 4;

    // Remove the hubs (degree > 4). Hide each remaining two-vertex
    // component behind its matched edge. Keep all other nonisolated
    // vertices explicit, including low-degree vertices near the hubs.
    int small_core(){
        auto hub = [&](int x){ return off[x+1] - off[x] > degree_limit; };
        auto only_neighbor = [&](int x){
            int y = -1;
            for(int j = off[x]; j < off[x+1]; ++j){
                int z = adj[j];
                if(hub(z)) continue;
                if(y >= 0 && y != z) return -1;
                y = z;
            }
            return y;
        };
        Vec core;
        for(int x = 0; x < n; ++x) if(hub(x)) core.push_back(x);
        const int h = int(core.size());
        Edges pairs;
        for(int x = 0; x < n; ++x){
            if(hub(x) || off[x] == off[x+1]) continue;
            int y = only_neighbor(x);
            if(y >= 0 && only_neighbor(y) == x){
                if(x < y) pairs.emplace_back(x,y);
            }else{
                core.push_back(x);
                if(core.size() > 9*hub_limit) return -1;
            }
        }

        Vec id(n, -1);
        for(int i = 0; i < int(core.size()); ++i) id[core[i]] = i;
        auto match = [&](int x, int y){ mate[x] = y; mate[y] = x; };
        int count = int(pairs.size());
        // Greedily take explicit edges, then length-three augmentations.
        // A hidden pair is always matched internally or to two hubs.
        for(int x: core){
            for(int j = off[x]; j < off[x+1] && mate[x] < 0; ++j){
                int y = adj[j];
                if(id[y] >= 0 && mate[y] < 0){
                    match(x,y);
                    ++count;
                }
            }
        }
        for(auto [u,v]: pairs){
            match(u,v);
            for(int i = off[u]; i < off[u+1] && mate[u] == v; ++i){
                int x = adj[i];
                if(mate[x] >= 0) continue;
                for(int j = off[v]; j < off[v+1]; ++j){
                    int y = adj[j];
                    if(x == y || mate[y] >= 0) continue;
                    match(x,u);
                    match(v,y);
                    ++count;
                    break;
                }
            }
        }
        if(count == active/2) return count;
        return finish_core(core, h, id, pairs, count);
    }

    int finish_core(const Vec& core, int h, const Vec& id, const Edges& pairs, int count){
        // Index x-u-v-y by the unordered pair of hubs x,y. Store u on
        // the side of the smaller id. Even pairs currently matched to
        // hubs may become internal again after a later augmentation.
        struct Link{ int endpoint, next; };
        Vec head(h*h, -1);
        std::vector<Link> links;
        // For a,b <= 3 hub incidences per end, ab <= 3(a+b)/2.
        std::size_t incidences = 0;
        for(int i = 0; i < h; ++i) incidences += off[core[i]+1] - off[core[i]];
        links.reserve(std::min(9*pairs.size(), 3*incidences/2));
        for(auto [u,v]: pairs){
            for(int i = off[u]; i < off[u+1]; ++i){
                int a = id[adj[i]];
                if(a < 0) continue;
                for(int j = off[v]; j < off[v+1]; ++j){
                    int b = id[adj[j]];
                    if(b < 0 || a == b) continue;
                    int& first = head[std::min(a,b)*h + std::max(a,b)];
                    links.push_back({a < b ? u : v, first});
                    first = int(links.size())-1;
                }
            }
        }

        label.resize(n); parent.resize(n); pred.resize(n);
        bridge.resize(n); queue.resize(n);
        // Only hub rows need filtering. Low-degree rows use the original CSR.
        std::vector<Vec> row(h);
        Vec fixed(h);
        for(int i = 0; i < h; ++i){
            int x = core[i];
            for(int j = off[x]; j < off[x+1]; ++j){
                int y = adj[j];
                if(id[y] >= 0 && label[y] != i+1){
                    label[y] = i+1;
                    row[i].push_back(y);
                }
            }
            fixed[i] = int(row[i].size());
        }
        for(int x: core) label[x] = 0;
        auto attach = [&](int u){
            for(int j = off[u]; j < off[u+1]; ++j){
                int i = id[adj[j]];
                if(i >= 0) row[i].push_back(u);
            }
        };
        while(count < active/2){
            tail = 0;
            for(int x: core) if(mate[x] < 0) push(x,x+1);
            for(int i = 0; i < h; ++i) row[i].resize(fixed[i]);
            for(int i = 0; i < h; ++i){
                int u = mate[core[i]];
                if(u >= 0 && id[u] < 0) attach(u);
            }
            int left = -1, right = -1;
            auto scan = [&](int x, int y){
                if(label[y] < 0) return;
                if(!label[y]) grow(x,y,label[x]);
                else if(label[y] == label[x]) shrink(x,y);
                else{ left = x; right = y; }
            };
            for(int pos = 0; pos < tail && left < 0; ++pos){
                int x = queue[pos], a = id[x];
                if(a < 0 || a >= h){
                    for(int j = off[x]; j < off[x+1] && left < 0; ++j)
                        scan(x,adj[j]);
                    continue;
                }
                for(int y: row[a]){
                    scan(x,y);
                    if(left >= 0) break;
                }
                for(int b = 0; b < h && left < 0; ++b){
                    int y = core[b];
                    int k = head[std::min(a,b)*h + std::max(a,b)];
                    if(k < 0 || label[y] < 0) continue;
                    if(label[y] > 0 && base(x) == base(y)) continue;
                    for(; k >= 0; k = links[k].next){
                        int u = links[k].endpoint, v = mate[u];
                        if(id[v] >= 0 || label[u]) continue;
                        if(a > b) std::swap(u,v);
                        // Expose the entire pair, not an independent edge
                        // per choice. Process v-y now: discover a hub, merge
                        // two hub bases, or join two trees immediately.
                        attach(u);
                        attach(v);
                        grow(x,u,label[x]);
                        scan(v,y);
                        break;
                    }
                }
            }
            // At exhaustion, opposite neighbors of every hidden pair
            // reached from an outer vertex are inner or in its blossom.
            // Restoring the hidden pairs cannot join distinct trees.
            if(left < 0) break;
            // Every inner vertex is the mate of a queued vertex. Clear
            // just the visited forest before changing the matching.
            for(int i = 0; i < tail; ++i){
                int x = queue[i];
                label[x] = 0;
                if(mate[x] >= 0) label[mate[x]] = 0;
            }
            flip(left,right);
            flip(right,left);
            ++count;
        }
        return count;
    }

    void prepare(){
        std::fill(used.begin(), used.end(), 0);
        std::fill(label.begin(), label.end(), 0);
        roots.erase(std::remove_if(roots.begin(), roots.end(),
            [&](int x){ return mate[x] >= 0; }), roots.end());
        random.shuffle(roots, 0, int(roots.size()));
    }

    // Count distinct incoming neighbors along alternating walks. A matched
    // vertex is queued at most once, when its mate is first reached.
    // Ignore pairs reached from many directions for this pass only.
    bool mask_bottlenecks(int cutoff){
        int end = 0;
        for(int x: roots) queue[end++] = x;
        for(int i = 0; i < end; ++i){
            int x = queue[i];
            for(int j = off[x]; j < off[x+1]; ++j){
                int y = adj[j];
                if(mate[y] < 0 || mate[y] == x || label[y] == x+1) continue;
                label[y] = x+1;
                if(!used[y]) queue[end++] = mate[y];
                if(used[y] < 255) ++used[y];
            }
        }
        // On dense paths the ordinary interior vertices can also have
        // many incoming neighbors. Mask at most the top eighth, keeping
        // ties together. Only count pairs reachable from both sides.
        int histogram[256] = {}, total = 0;
        for(int x = 0; x < n; ++x){
            int y = mate[x];
            if(x < y && used[x] && used[y]){
                ++histogram[std::min(used[x],used[y])];
                ++total;
            }
        }
        int above = 0;
        for(int d = 255; d > cutoff; --d){
            if(above+histogram[d] > total/8){
                // A tied top group can leave no selective cutoff.
                // Skip this pass. An unrestricted pass follows.
                if(!above) return false;
                cutoff = d;
                break;
            }
            above += histogram[d];
        }
        for(int x = 0; x < n; ++x){
            int y = mate[x];
            if(x < y) used[x] = used[y] = used[x] > cutoff && used[y] > cutoff;
        }
        std::fill(label.begin(), label.end(), 0);
        return true;
    }

    // Normally an outer vertex lends its row to just one tree. Only
    // the final cleanup may revisit rows under a shared scan budget.
    template<bool revisit = false>
    int local(int cutoff, bool cut_edges, std::int64_t budget = 0){
        prepare();
        if(!cut_edges && cutoff < n && !mask_bottlenecks(cutoff)) return 0;
        int gain = 0;
        for(int root: roots){
            if(mate[root] >= 0 || used[root]) continue;
            int tree = root + 1;
            tail = 0;
            push(root, tree);
            int end = -1, last = -1;
            for(int h = 0; h < tail && end < 0; ++h){
                int x = queue[h];
                if constexpr(revisit){
                    budget -= off[x+1]-off[x];
                    if(budget < 0) return gain;
                }
                for(int i = off[x]; i < off[x+1]; ++i){
                    int y = adj[i];
                    if(cut_edges && off[x+1] - off[x] > cutoff && off[y+1] - off[y] > cutoff) continue;
                    if(label[y] == -tree || used[y]) continue;
                    if(label[y] == tree) shrink(x, y);
                    else if(mate[y] < 0){ end = y; last = x; break; }
                    else if(!used[mate[y]]) grow(x, y, tree);
                }
            }
            if constexpr(!revisit){
                for(int i = 0; i < tail; ++i) used[queue[i]] = 1;
            }
            if(end >= 0){
                flip(last, end);
                mate[end] = last;
                ++gain;
            }
        }
        return gain;
    }

    // Grow all trees concurrently. A bridge between different trees
    // retires both owners. Thus all recorded augmentations are disjoint.
    int simultaneous(int cutoff){
        prepare();
        tail = 0;
        for(int x: roots) push(x, x+1);
        joins.clear();
        for(int h = 0; h < tail; ++h){
            int x = queue[h], tree = label[x];
            if(used[tree-1]) continue;
            for(int i = off[x]; i < off[x+1]; ++i){
                int y = adj[i], other = label[y];
                // Parallel edges can make both degrees exceed n.
                if(cutoff < n && off[x+1]-off[x] > cutoff && off[y+1]-off[y] > cutoff) continue;
                if(other < 0) continue;
                if(!other) grow(x, y, tree);
                else if(other == tree) shrink(x, y);
                else if(!used[other-1]){
                    used[tree-1] = used[other-1] = 1;
                    joins.emplace_back(x, y);
                    break;
                }
            }
        }
        for(auto [x,y]: joins){
            flip(x,y);
            flip(y,x);
        }
        return int(joins.size());
    }

    static constexpr int dense_threshold = 24;

    // A greedy matching often saturates the nonisolated vertices before
    // we even need adjacency. -2 denotes a seen, still exposed endpoint.
    int input_seed(const Edges& edges){
        int count = 0;
        for(auto [x,y]: edges){
            if(mate[x] == -1){ mate[x] = -2; ++active; }
            if(mate[y] == -1){ mate[y] = -2; ++active; }
            if(mate[x] < 0 && mate[y] < 0){
                mate[x] = y;
                mate[y] = x;
                if(++count == n/2) break;
            }
        }
        // A second sequential scan repairs x-u-v-y. An augmentation
        // only consumes free endpoints, so stale contacts are easy to test.
        int gap = active/2-count;
        if(gap && (8LL*gap <= active || edges.size() >= std::size_t(dense_threshold)*active)){
            Vec contact(n, -1);
            for(auto [x,u]: edges){
                if(mate[x] >= 0) std::swap(x,u);
                if(mate[x] >= 0) continue;
                // The first pass is maximal: u is matched whenever x is free.
                int v = mate[u], y = contact[v];
                if(y < 0 || x == y || mate[y] >= 0){
                    contact[u] = x;
                    continue;
                }
                mate[x] = u;
                mate[u] = x;
                mate[y] = v;
                mate[v] = y;
                if(++count == active/2) break;
            }
        }
        if(2*count != active) std::replace(mate.begin(), mate.end(), -2, -1);
        return count;
    }

    // Bound work per component, never the length of an augmenting path.
    static constexpr int phase_limit = 16;

    Vec component_rows(int size, std::size_t entries) const{
        Vec neighbors;
        neighbors.reserve(entries);
        for(int i = 0; i < size; ++i){
            int x = queue[i];
            for(int j = off[x]; j < off[x+1]; ++j)
                neighbors.push_back(label[adj[j]]);
        }
        return neighbors;
    }

    // Only components that could need more phases get another seed.
    // Deduplicate even on the dense and light paths, then try cycle
    // covers and degree-two suppression on this component in isolation.
    int reseed(Vec& best){
        const int size = int(best.size());
        Solver other(size, random.below(std::numeric_limits<int>::max()));
        other.active = size;
        other.off.resize(size+1);
        for(int i = 0; i < size; ++i){
            int x = queue[i];
            other.off[i+1] = other.off[i] + (off[x+1]-off[x]);
        }
        other.adj = component_rows(size, other.off.back());
        other.normalize();
        const bool sparse = other.off[size] <= 4LL*size;
        if(sparse) other.strip_bridges();
        if(2*other.seed_cycles() < size){
            if(sparse){
                other.seed_paths();
                other.augment();
            }else{
                other.suppress();
                if(other.compact_exact() < 0){
                    other.seed();
                    other.augment();
                }
                other.lift();
            }
        }
        // In the symmetric difference, flip every path with one extra
        // edge of the alternative. Each such path consumes both ends.
        int added = 0;
        const Vec& alt = other.mate;
        for(int root = 0; root < size; ++root){
            if(best[root] >= 0) continue;
            int x = root;
            while(x >= 0 && alt[x] >= 0) x = best[alt[x]];
            if(x >= 0) continue;
            for(x = root; x >= 0; ){
                int y = alt[x], next = best[y];
                best[x] = y;
                best[y] = x;
                x = next;
            }
            ++added;
        }
        return added;
    }

    // The last unrestricted forest started at every free vertex. In any
    // component without a join no tree was retired, hence no augmenting
    // path exists. Revisit just the components that made progress.
    int improve_components(){
        // Drop the scratch arrays before allocating a second CSR.
        Vec().swap(parent);
        Vec().swap(pred);
        Vec().swap(bridge);
        Vec().swap(roots);
        Edges().swap(pending);
        std::vector<unsigned char>().swap(used);
        std::fill(label.begin(), label.end(), -1);
        int gain = 0;
        std::int64_t budget = 0;
        for(const auto& join: joins){
            int root = join.first;
            if(label[root] >= 0) continue;
            int size = 1, free = 0;
            label[root] = 0;
            queue[0] = root;
            for(int i = 0; i < size; ++i){
                int x = queue[i];
                free += mate[x] < 0;
                for(int j = off[x]; j < off[x+1]; ++j){
                    int y = adj[j];
                    if(label[y] >= 0) continue;
                    label[y] = size;
                    queue[size++] = y;
                }
            }
            if(free < 2) continue;
            // Number vertices in BFS order and preserve the matching
            // already found by the fast passes, including blossom lifts.
            std::vector<std::size_t> offset(size+1);
            Vec initial(size);
            for(int i = 0; i < size; ++i){
                int x = queue[i], y = mate[x];
                offset[i+1] = offset[i] + (off[x+1]-off[x]);
                initial[i] = y < 0 ? -1 : label[y];
            }
            Vec neighbors = component_rows(size,offset.back());
            using gabow_matching_detail::unlimited;
            gabow_matching_detail::Solver solver(
                std::move(offset), std::move(neighbors), std::move(initial)
            );
            int count = (size-free)/2;
            constexpr int first = 4;
            constexpr int rest = phase_limit-first;
            // A successful phase adds at least one edge. Only build an
            // alternative if the remaining phases might not suffice.
            bool capped = false;
            if(free/2 <= phase_limit){
                solver.advance(count,unlimited,phase_limit);
            }else if(solver.advance(count,unlimited,first)){
                if(size/2-count > rest) count += reseed(solver.matching());
                capped = solver.advance(count,unlimited,rest);
            }
            gain += count-(size-free)/2;
            for(int i = 0; i < size; ++i){
                int y = solver.matching()[i];
                mate[queue[i]] = y < 0 ? -1 : queue[y];
                if(capped){
                    if(y < 0) roots.push_back(queue[i]);
                    budget += off[queue[i]+1]-off[queue[i]];
                }
            }
        }
        if(budget){
            parent.resize(n);
            pred.resize(n);
            bridge.resize(n);
            used.resize(n);
            gain += local<true>(n,false,12*budget);
        }
        return gain;
    }

    // The streaming pass may have saved the same endpoint for many
    // pairs. Use the rows to find distinct free neighbors on both sides.
    // In a maximal seed no two free vertices are adjacent. After an
    // augmentation neither new edge can be the middle of another one.
    int repair(int& count, int hubs){
        auto available = [&](int u, int skip){
            for(int i = off[u]; i < off[u+1]; ++i){
                int x = adj[i];
                if(mate[x] < 0 && x != skip) return x;
            }
            return -1;
        };
        for(int u = 0; u < n; ++u){
            int v = mate[u];
            if(v < u) continue;
            int x = available(u,-1);
            if(x < 0) continue;
            int y = available(v,-1);
            if(y < 0) continue;
            if(x == y){
                y = available(v,x);
                if(y < 0){
                    y = x;
                    x = available(u,y);
                    if(x < 0) continue;
                }
            }
            mate[u] = x;
            mate[x] = u;
            mate[v] = y;
            mate[y] = v;
            if(++count == active/2) return count;
        }
        // If the hubs cover all edges, their number bounds the answer.
        if(count == hubs){
            for(int x = 0; x < n; ++x){
                if(off[x+1]-off[x] > degree_limit) continue;
                for(int i = off[x]; i < off[x+1]; ++i){
                    int y = adj[i];
                    if(off[y+1]-off[y] <= degree_limit) return -1;
                }
            }
            return count;
        }
        return -1;
    }

    int initialize(int& greedy){
        const std::size_t m = adj.size()/2;
        int high = 0, hubs = 0;
        bool leaf = false, two = false, three = false;
        for(int x = 0; x < n; ++x){
            int d = off[x+1]-off[x];
            hubs += d > degree_limit;
            high = std::max(high, d);
            leaf |= d == 1;
            two |= d == 2;
            three |= d == 3;
        }
        // Keep good dense seeds and highly unbalanced instances.
        direct = hubs > hub_limit && active > exact_limit &&
                 (m >= std::size_t(dense_threshold)*active || 4LL*greedy < active);
        if(direct) return repair(greedy,hubs);
        std::fill(mate.begin(), mate.end(), -1);
        if(high <= 2){
            // Paths and cycles (including parallel pairs). A leaf is
            // safe; any edge of a remaining cycle can be chosen.
            int upper;
            return light_seed(upper);
        }
        if(hubs <= hub_limit){
            int count = small_core();
            if(count >= 0) return count;
        }
        try_cycles = two && three && !leaf && 2*m <= 3ULL*active;
        if(active > exact_limit && (n >= 65536 || leaf) && m <= 5ULL*n && high <= 127){
            light = true;
            return -1;
        }
        normalize();
        return -1;
    }

    void normalize(){
        // Collapse repeated edges while compacting the rows in place.
        int end = 0;
        for(int x = 0; x < n; ++x){
            int start = off[x];
            off[x] = end;
            for(int i = start; i < off[x+1]; ++i){
                int y = adj[i];
                if(mate[y] == x) continue;
                mate[y] = x;
                adj[end++] = y;
            }
            random.shuffle(adj, off[x], end);
        }
        off[n] = end;
        std::fill(mate.begin(), mate.end(), -1);
    }

    int augment(){
        int count = 0;
        for(int v = 0; v < n; ++v)
            if(mate[v] < 0 && off[v] != off[v+1]) roots.push_back(v);
        if(roots.size() > 1){
            label.resize(n); parent.resize(n); pred.resize(n);
            bridge.resize(n); queue.resize(n); used.resize(n);
            const int upper = int(roots.size()/2);
            // A zero-gain unrestricted pass exhausts every alternating
            // tree. A positive final pass leaves work only in joined
            // components. Limit subsequent shortest-path phases there.
            const int rounds = direct ? 2 : 4;
            for(int i = 0; i < rounds && count < upper; ++i){
                int cutoff = 7 + random.below(4);
                if(i == 0 && !light && !direct) count += simultaneous(cutoff);
                if(count == upper) break;
                if(direct && i == 0){
                    if(upper-count > phase_limit) count += local(cutoff,false);
                }else count += local(i+1 == rounds ? n : cutoff, i%2 == 0);
                if(count == upper) break;
                int gain = simultaneous(n);
                if(!gain) break;
                count += gain;
            }
            if(count == upper) joins.clear();
        }
        return count;
    }

public:
    Solver(int size, std::uint64_t seed): n(size), random(seed), mate(n,-1){}

    RandomizedGeneralMatchingResult run(const Edges& edges){
        int greedy = input_seed(edges);
        if(greedy == active/2) return {greedy, std::move(mate)};
        off.resize(std::size_t(n)+1);
        adj.resize(2*edges.size());
        for(auto [x,y]: edges){ ++off[x]; ++off[y]; }
        for(int x = 0; x < n; ++x) off[x+1] += off[x];
        for(auto [x,y]: edges){
            adj[--off[x]] = y;
            adj[--off[y]] = x;
        }
        int count = initialize(greedy);
        if(count >= 0) return {count, std::move(mate)};
        if(direct) count = greedy;
        else{
            count = try_cycles ? seed_cycles() : 0;
            active -= 2*count;
            if(!active) return {count, std::move(mate)};
            if(!light){
                suppress();
                if(active <= exact_limit || !chains.empty()){
                    int added = compact_exact();
                    if(added >= 0) return {count + added + lift(), std::move(mate)};
                }
            }
            int upper_bound = n/2;
            int added = light ? light_seed(upper_bound) : seed();
            count += added;
            if(light && added == upper_bound) return {count, std::move(mate)};
        }
        count += augment();
        if(!joins.empty()) count += improve_components();
        count += lift();
        return {count, std::move(mate)};
    }
};

}  // namespace randomized_matching_detail

class RandomizedGeneralMatching{
    int n_;
    randomized_matching_detail::Edges edges_;

    RandomizedGeneralMatchingResult exact() const{
        GabowMatching solver(n_);
        for(auto [u, v]: edges_) solver.add_edge(u, v);
        auto result = solver.solve();
        return {result.cardinality, std::move(result.mate)};
    }

public:
    static constexpr int exact_limit = randomized_matching_detail::exact_limit;

    explicit RandomizedGeneralMatching(int n): n_(n){
        if(n < 0) throw std::runtime_error("RandomizedGeneralMatching: negative vertex count");
    }
    int vertex_count() const noexcept{ return n_; }
    std::size_t edge_count() const noexcept{ return edges_.size(); }
    void add_edge(int u, int v){
        if(u < 0 || v < 0 || u >= n_ || v >= n_){
            throw std::runtime_error("RandomizedGeneralMatching::add_edge: vertex out of range");
        }
        if(u == v) return;
        if(edges_.size() >= std::size_t(std::numeric_limits<int>::max()/2))
            throw std::length_error("RandomizedGeneralMatching: too many edges");
        edges_.emplace_back(u, v);
    }
    RandomizedGeneralMatchingResult solve(std::uint64_t seed) const{
        using namespace randomized_matching_detail;
        if(n_ <= exact_limit) return exact();
        if(edges_.empty()) return {0, std::vector<int>(n_, -1)};
        return Solver(n_, seed).run(edges_);
    }
    RandomizedGeneralMatchingResult solve() const{
        if(n_ <= exact_limit) return exact();
        return solve(randomized_matching_detail::fresh_seed());
    }
};

}  // namespace approximate::graph

#endif  // CPPLIB_SRC_APPROXIMATE_GRAPH_RANDOMIZED_GENERAL_MATCHING_HPP_INCLUDED
