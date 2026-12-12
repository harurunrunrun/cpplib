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

    // I = strict local minima of the input degrees is independent.
    // Try matching its neighbors into I. Propagate any
    // unsaturated neighbor back through these pairs, deleting from I
    // until its whole neighborhood is matched into the remaining I.
    int crown(const Vec& degree, const Vec& order, int high){
        Vec head(high+1, -1), next(n), bad, bucket(n), size(n);
        std::vector<unsigned char> side(n);
        // Equal open neighborhoods receive the same priority. Hash
        // collisions can only affect the order of attempted pairs.
        const std::uint64_t salt = random.below(std::numeric_limits<int>::max()) + 1ULL;
        for(int x: order){
            if(!degree[x]) continue;
            bool least = true;
            std::uint64_t signature = 0;
            for(int i = off[x]; i < off[x+1]; ++i){
                std::uint64_t t = (salt + std::uint64_t(adj[i])) * 0x9e3779b97f4a7c15ULL;
                signature += (t ^ (t >> 27)) * 0x94d049bb133111ebULL;
                if(degree[x] >= degree[adj[i]]){ least = false; break; }
            }
            if(!least) continue;
            side[x] = 1;
            bucket[x] = int(signature % n);
            ++size[bucket[x]];
        }
        for(int x: order){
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
    int light_seed(){
        std::vector<unsigned char> degree(n);
        Vec stack(n);
        int top = 0, next = random.below(n);
        for(int x = 0; x < n; ++x){
            degree[x] = static_cast<unsigned char>(off[x+1] - off[x]);
            stack[top] = x;
            top += degree[x] == 1;
        }
        auto erase = [&](int x){
            for(int i = off[x]; i < off[x+1]; ++i){
                int v = adj[i];
                if(degree[v] && --degree[v] == 1) stack[top++] = v;
            }
        };
        int count = 0, left = n;
        while(top || left){
            int x;
            if(top) x = stack[--top];
            else{
                x = next;
                if(++next == n) next = 0;
                --left;
            }
            if(!degree[x]) continue;
            int j = off[x];
            while(!degree[adj[j]]) ++j;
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
    bool exhausted = false, light = false;
    const bool second_trial;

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
    void prepare(){
        std::fill(used.begin(), used.end(), 0);
        std::fill(label.begin(), label.end(), 0);
        roots.erase(std::remove_if(roots.begin(), roots.end(),
            [&](int x){ return mate[x] >= 0; }), roots.end());
        random.shuffle(roots, 0, int(roots.size()));
    }
    // Each outer vertex lends its row to just one tree, even when the
    // search fails. Later roots can route around congested vertices.
    // The final pass permits revisits and instead caps the total number
    // of scanned incidences. Interrupting a search never changes mate.
    template<bool reuse = false>
    int local(int cutoff, bool cut_edges = false){
        // A repeat is rare. Reserve more room for successive long
        // augmentations when a tight cut forces substantial backtracking.
        std::int64_t budget = (second_trial ? 8LL : 4LL) * off[n];
        prepare();
        if(!cut_edges && cutoff < n){
            for(int v = 0; v < n; ++v)
                used[v] = off[v+1] - off[v] > cutoff && mate[v] >= 0 &&
                          off[mate[v]+1] - off[mate[v]] > cutoff;
        }
        int gain = 0;
        for(int root: roots){
            if(mate[root] >= 0 || used[root]) continue;
            int tree = root + 1;
            tail = 0;
            push(root, tree);
            int end = -1, last = -1;
            for(int h = 0; h < tail && end < 0; ++h){
                int x = queue[h];
                if constexpr(reuse){
                    budget -= off[x+1] - off[x];
                    if(budget < 0){
                        exhausted = true;
                        return gain;
                    }
                }
                for(int i = off[x]; i < off[x+1]; ++i){
                    int y = adj[i];
                    if(cut_edges && off[x+1] - off[x] > cutoff && off[y+1] - off[y] > cutoff) continue;
                    if(label[y] == -tree || (!reuse && used[y])) continue;
                    if(label[y] == tree) shrink(x, y);
                    else if(mate[y] < 0){ end = y; last = x; break; }
                    else if(reuse || !used[mate[y]]) grow(x, y, tree);
                }
            }
            if constexpr(!reuse){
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
                if(off[x+1]-off[x] > cutoff && off[y+1]-off[y] > cutoff) continue;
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
public:
    Solver(int size, const Edges& edges, std::uint64_t seed, bool repeat)
        : n(size), random(seed), off(std::size_t(n)+1), adj(2*edges.size()), mate(n, -1),
          second_trial(repeat){
        for(auto [x,y]: edges){ ++off[x]; ++off[y]; }
        for(int x = 0; x < n; ++x) off[x+1] += off[x];
        for(auto [x,y]: edges){
            adj[--off[x]] = y;
            adj[--off[y]] = x;
        }
        // In a sparse first trial, choose one random neighbor per row
        // instead of shuffling all occurrences. A retry always uses the
        // full preprocessing below, even for an identical degree profile.
        if(!second_trial && n >= 65536 && edges.size() >= std::size_t(n)
                && edges.size() <= 5ULL*n){
            int high = 0;
            for(int x = 0; x < n; ++x) high = std::max(high, off[x+1]-off[x]);
            if(high <= 127){
                light = true;
                for(int x = 0; x < n; ++x){
                    int d = off[x+1]-off[x];
                    if(d >= 2) std::swap(adj[off[x]], adj[off[x]+random.below(d)]);
                }
                return;
            }
        }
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
    RandomizedGeneralMatchingResult run(bool& retry){
        constexpr int rounds = 4;
        if(!light) suppress();
        int count = light ? light_seed() : seed();
        for(int v = 0; v < n; ++v)
            if(mate[v] < 0 && off[v] != off[v+1]) roots.push_back(v);
        if(roots.size() > 1){
            label.resize(n); parent.resize(n); pred.resize(n);
            bridge.resize(n); queue.resize(n); used.resize(n);
            const int upper = count + int(roots.size()/2);
            for(int i = 0; i < rounds && count < upper; ++i){
                int cutoff = 7 + random.below(4);
                if(i == 0 && !light) count += simultaneous(cutoff);
                if(count == upper) break;
                count += local(i+1 == rounds ? n : cutoff, i % 2 == 0);
                if(count == upper) break;
                int gain = simultaneous(n);
                if(!gain) break;
                count += gain;
                if(i+1 == rounds && count < upper) count += local<true>(n);
            }
        }
        retry = exhausted;
        count += lift();
        return {count, std::move(mate)};
    }
};

// The union of two matchings consists of alternating cycles and paths.
// Switch every path with one more edge of other. These paths are disjoint.
// An equal path is visited just once, starting at its unique exposed end
// in best. A strict improvement matches both of its former exposed ends.
inline void combine(RandomizedGeneralMatchingResult& best,
                    const RandomizedGeneralMatchingResult& other){
    auto& a = best.mate;
    const auto& b = other.mate;
    for(int root = 0; root < int(a.size()); ++root){
        if(a[root] >= 0) continue;
        int x = root;
        while(x >= 0 && b[x] >= 0) x = a[b[x]];
        if(x >= 0) continue;
        for(x = root; x >= 0; ){
            int y = b[x], next = a[y];
            a[x] = y;
            a[y] = x;
            x = next;
        }
        ++best.cardinality;
    }
}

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
    static constexpr int exact_limit = 4096;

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
        bool retry = false;
        auto best = Solver(n_, edges_, seed, false).run(retry);
        // Spend a second trial only on inputs that ran out of scan budget.
        if(retry){
            auto other = Solver(n_, edges_, seed ^ 0xd1b54a32d192ed03ULL, true).run(retry);
            combine(best, other);
        }
        return best;
    }
    RandomizedGeneralMatchingResult solve() const{
        if(n_ <= exact_limit) return exact();
        return solve(randomized_matching_detail::fresh_seed());
    }
};

}  // namespace approximate::graph

#endif  // CPPLIB_SRC_APPROXIMATE_GRAPH_RANDOMIZED_GENERAL_MATCHING_HPP_INCLUDED
