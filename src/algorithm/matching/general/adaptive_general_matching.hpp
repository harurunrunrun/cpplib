#ifndef CPPLIB_SRC_ALGORITHM_MATCHING_GENERAL_ADAPTIVE_GENERAL_MATCHING_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATCHING_GENERAL_ADAPTIVE_GENERAL_MATCHING_HPP_INCLUDED

#ifdef _OPENMP
#include <omp.h>
#endif
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstddef>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

struct AdaptiveGeneralMatchingResult{
    int cardinality;
    std::vector<int> mate;
};

namespace adaptive_general_matching_detail{

using Edges = std::vector<std::pair<int, int>>;
using Barrier = std::vector<unsigned char>;
using Vec = std::vector<int>;
inline constexpr int peeled = std::numeric_limits<int>::min() / 2;
inline constexpr int dead = std::numeric_limits<int>::min();

// A CSR row is [off[v],off[v+1]). cursor[v] moves only to the right:
// exposed vertices can disappear, but are never created by augmentation.
struct Forest {
    int *mate, *tag;
    const int *off, *adj;
    int *cursor;
    unsigned char *barrier;
    std::unique_ptr<int[]> q, pred, across, uf;
    int root, epoch, tail;
    std::int64_t work = 0;

    Forest(int n, int *m, int *labels, const int *o, const int *a,
           int *current, unsigned char *s)
        : mate(m), tag(labels), off(o), adj(a), cursor(current), barrier(s),
          q(new int[n]), pred(new int[n]), across(new int[n]), uf(new int[n]){}

    // Roots store negative discovery numbers. Other entries link to a
    // containing blossom. Only outer vertices have meaningful uf entries.
    int base(int v){
        while(uf[v] >= 0){
            const int w = uf[v];
            if(uf[w] < 0) return w;
            v = uf[v] = uf[w];
        }
        return v;
    }
    void push(int v){
        tag[v] = epoch;
        uf[v] = -1-tail;
        q[tail++] = v;
    }

    // Each parent precedes its child even after contractions. Climb the
    // later side and rewire it immediately. The first common base is the LCA.
    void shrink(int x, int y){
        int a = base(x), b = base(y);
        while(a != b){
            if(uf[a] > uf[b]){
                std::swap(a, b);
                std::swap(x, y);
            }
            const int i = mate[a];
            assert(i >= 0 && tag[i] == -epoch);
            const int parent = base(pred[a]);
            pred[i] = ~x;  // This outer was promoted by the oriented bridge x-y.
            across[i] = y;
            tag[i] = epoch;
            q[tail++] = i;
            uf[i] = uf[a] = parent;
            a = parent;
        }
    }

    // pred[x] >= 0 is the previous outer on the path. A negative value
    // encodes the first endpoint of a bridge via bitwise complement.
    void flip(int x, int y){
        mate[y] = x;
        int top = 0;
        for(;;){
            const int old = mate[x];
            mate[x] = y;
            if(old < 0 || mate[old] != x){
                if(!top) return;
                y = q[--top]; x = q[--top];
            }else if(pred[x] >= 0){
                x = pred[x];
                y = old;
                mate[y] = x;
            }else{
                // Expand a blossom bottom-up. Save the far half of the
                // bridge on the now unused queue, then flip the near half.
                int a = ~pred[x], b = across[x];
                assert(top+2 <= tail);
                q[top++] = b; q[top++] = a;
                x = a; y = b;
            }
        }
    }
    bool finish(int x){
        const int stop = off[x+1];
        for(int j = cursor[x]; j < stop; ++j){
            int w = adj[j];
            if(mate[w] < 0 && w != root && tag[w] != dead){
                cursor[x] = j+1;
                flip(x, w);
                return true;
            }
        }
        cursor[x] = stop;
        return false;
    }
    // No boundary edge can leave an outer blossom except via an inner
    // singleton. Its mate already uses one unit of that singleton's capacity.
    void freeze(){
        for(int j = 0; j < tail; ++j){
            int v = q[j], w = mate[v];
            if(w >= 0 && tag[w] == -epoch){
                if(barrier) barrier[w] = 1;
                tag[w] = dead;
            }
            tag[v] = dead;
        }
    }
    // Multi-source search without contraction, used near the end. Expand
    // each matched pair in only one orientation. Cross-tree edges between
    // outers are safe augmentations; missing such an edge proves nothing.
    // All tags from this probe are discarded before exact search resumes.
    int probe(int start, int n, int remaining){
        const int stamp = start+1; // prior single-root epochs are smaller
        int last = 0;
        for(int v = start; v < n && last < remaining; ++v){
            if(mate[v] < 0 && off[v] != off[v+1] && tag[v] != dead){
                q[last++] = v;
                tag[v] = stamp;
                across[v] = v; // temporarily used for tree ownership
            }
        }
        assert(last == remaining);
        auto reverse = [&](int x, int y){
            for(;;){
                int old = mate[x];
                mate[x] = y;
                if(old < 0) return;
                x = pred[x];
                y = old;
                mate[y] = x;
            }
        };
        int gain = 0;
        int budget = off[n] > 8LL*n ? n : off[n];
        for(int h = 0; h < last && remaining-2*gain >= 2; ++h){
            const int x = q[h], owner = across[x];
            if(mate[owner] >= 0) continue;
            budget -= off[x+1] - off[x];
            if(budget < 0) break;
            for(int j = off[x]; j < off[x+1]; ++j){
                const int y = adj[j], t = tag[y];
                if(t == -stamp || t == dead) continue;
                if(t == stamp){
                    if(across[y] == owner || mate[across[y]] >= 0) continue;
                    reverse(x, y);
                    reverse(y, x);
                    ++gain;
                    break;
                }
                const int z = mate[y];
                assert(z >= 0);
                tag[y] = -stamp;
                tag[z] = stamp;
                pred[z] = x;
                across[z] = owner;
                q[last++] = z;
            }
        }
        // A changed partner still belongs to one of the two visited trees.
        for(int j = 0; j < last; ++j){
            int x = q[j];
            tag[x] = 0;
            if(mate[x] >= 0) tag[mate[x]] = 0;
        }
        return gain;
    }
    template<bool metered> bool grow(int source){
        root = source;
        epoch = source+1;
        tail = 0;
        push(root);
        for(int h = 0; h < tail; ++h){
            const int x = q[h];
            if constexpr (metered) work += off[x+1]-off[x];
            for(int j = off[x], stop = off[x+1]; j < stop; ++j){
                const int y = adj[j], t = tag[y];
                if(t == -epoch || t == dead) continue;
                if(t == epoch){
                    shrink(x, y);
                }else{
                    const int z = mate[y];
                    if(z < 0){ flip(x, y); return true; }
                    tag[y] = -epoch;
                    pred[z] = x;
                    if(finish(z)) return true;
                    push(z);
                }
            }
        }
        freeze();
        return false;
    }
};

inline void hint(const void *p){
#if defined(__GNUC__) || defined(__clang__)
    __builtin_prefetch(p, 0);
#else
    (void)p;
#endif
}

// Mark both endpoints as matched immediately. Delay updates to the neighbors
// of the second endpoint so the prefetched CSR row can arrive. A positive
// degree may be stale: check for a live neighbor before matching. The exact
// search can revise every pair from this phase. No peeling is certified here.
// The maximum initial degree is 127, so all decrements fit a signed byte.
template<int depth>
inline int batched_seed(int n, int *mate, signed char *deg, const int *off, const int *adj){
    std::unique_ptr<int[]> queue(new int[n]);
    int top = 0;
    for(int x = 0; x < n; ++x){
        queue[top] = x;
        top += deg[x] == 1;
    }
    auto remove = [&](int v){
        for(int j = off[v]; j < off[v+1]; ++j){
            int w = adj[j];
            if(--deg[w] == 1) queue[top++] = w;
        }
    };
    int count = 0, next = 0, head = 0;
    int pending[depth] = {};
    for(;;){
        if(count >= depth) remove(pending[count%depth]);
        int w = -1, v = -1;
        while(w < 0){
            if(top > head){
                v = queue[head++];
                if(top - head > 10){
                    hint(off+queue[head+10]);
                    hint(deg+queue[head+8]);
                    hint(adj+off[queue[head+5]]);
                }
                if(deg[v] <= 0) continue;
            }else{
                while(next < n && deg[next] <= 0) ++next;
                if(next == n) return count;
                v = next++;
            }
            for(int j = off[v]; j < off[v+1]; ++j){
                if(deg[adj[j]] > 0){w = adj[j]; break; }
            }
        }
        mate[v] = w;
        mate[w] = v;
        pending[count%depth] = w;
        ++count;
        hint(adj+off[w]);
        if(deg[v] > 1) remove(v);
        deg[v] = deg[w] = 0;
    }
}

// Residual degree-one priority (Karp-Sipser). If the stack alone solves
// the entire instance, the selected leaf partners form a vertex cover.
// At the first non-leaf decision we may also keep the whole peeled prefix.
// Its deleted neighbors form the first part of the optimality certificate.
// A frozen counter starts at peeled and is decremented at most m more times.
inline int seed(int n, int *mate, int *deg, const int *off, const int *adj,
                Barrier *barrier, int& gone){
    std::unique_ptr<int[]> stack(new int[n]);
    int top = 0;
    for(int x = 0; x < n; ++x){
        stack[top] = x;
        top += deg[x] == 1;
    }
    auto remove = [&](int v){
        for(int j = off[v]; j < off[v+1]; ++j){
            int w = adj[j];
            // Inactive counts can go negative. A vertex reaches 1 only once.
            if(--deg[w] == 1) stack[top++] = w;
        }
    };
    int count = 0, next = 0;
    bool pure = true;
    for(;;){
        int v;
        if(top){
            v = stack[--top];
            if(deg[v] <= 0) continue;
        }else{
            while(next < n && deg[next] <= 0) ++next;
            if(next == n) break;
            v = next++;
            if(pure && count > n/40){
                for(int i = 0; i < n; ++i) if(deg[i] <= 0){
                    deg[i] = peeled;
                    gone += mate[i] < 0 && off[i] != off[i+1];
                }
            }
            pure = false;
        }
        int j = off[v];
        while(deg[adj[j]] <= 0) ++j;
        const int w = adj[j];
        if(pure && barrier) (*barrier)[w] = 1;
        mate[v] = w;
        mate[w] = v;
        ++count;
        if(deg[v] > 1) remove(v); // A leaf has no other live neighbor.
        deg[v] = deg[w] = 0;
        remove(w);
    }
    if(pure) return -1;
    if(barrier && !gone) std::fill(barrier->begin(), barrier->end(), 0);
    return count;
}

// Maximum degree two: start at path ends before processing remaining cycles.
// Each component attains the floor of half its order, including a 2-cycle.
inline void chains(int n, int *mate, const int *off, const int *adj){
    auto walk = [&](int x){
        for(;;){
            int k = off[x];
            if(mate[adj[k]] >= 0) ++k;
            if(k == off[x+1] || mate[adj[k]] >= 0) return;
            const int w = adj[k];
            mate[x] = w;
            mate[w] = x;
            if(off[w+1] == off[w]+1) return;
            x = adj[off[w]] ^ adj[off[w]+1] ^ x; // other neighbor of w
            if(mate[x] >= 0) return;
        }
    };
    for(int v = 0; v < n; ++v)
        if(off[v+1]-off[v] == 1 && mate[v] < 0) walk(v);
    for(int v = 0; v < n; ++v)
        if(off[v+1] != off[v] && mate[v] < 0) walk(v);
}

// For any nonzero mask, v -> v XOR mask is a fixed-point-free involution.
// Validate all selected edges and accept only if the vertex bound is tight.
inline bool structured(const Edges& e, Vec& mate){
    const int n = int(mate.size());
    constexpr int sample_size = 128;
    int freq[64] = {}, key[64] = {}, mask = 0, best = 0;
    for(int i = 0; i < sample_size; ++i){
        auto [v, w] = e[std::size_t(i)*(e.size()/sample_size)];
        const int d = v ^ w;
        if(!d) continue;
        const auto slot = (std::uint32_t(d)*2654435761U)>>26;
        if(key[slot] == d) ++freq[slot];
        else if(!freq[slot]){ key[slot] = d; freq[slot] = 1; }
        else{ --freq[slot]; continue; }
        if(freq[slot] > best){mask = d; best = freq[slot]; }
    }
    if(best < 7 || std::uint64_t(best)*e.size()*4 < std::uint64_t(n)*sample_size)
        return false;
    int count = 0;
    for(auto [v, w] : e){
        if((v^w) == mask && mate[v] < 0){
            mate[v] = w;
            mate[w] = v;
            ++count;
        }
    }
    if(count == n/2) return true;
    std::fill(mate.begin(), mate.end(), -1);
    return false;
}

using Edge = std::pair<int, int>;

// Fill each row backwards to retain input order. This path is shared by the
// full graph and dense samples. off initially holds end positions.
inline void fill_rows(const Edge* edges, std::size_t m, int* off, int* adj,
                      bool loop_free, bool grouped){
    if(grouped){
        for(std::size_t j = m; j; ){
            const int x = edges[j-1].first;
            int pos = off[x];
            do{
                const int y = edges[--j].second;
                if(x != y){
                    adj[--pos] = y;
                    adj[--off[y]] = x;
                }
            }while(j && edges[j-1].first == x);
            off[x] = pos;
        }
    }else if(loop_free){
        for(std::size_t j = m; j; ){
            const auto [x, y] = edges[--j];
            adj[--off[x]] = y;
            adj[--off[y]] = x;
        }
    }else{
        for(std::size_t j = m; j; ){
            const auto [x, y] = edges[--j];
            if(x == y) continue;
            adj[--off[x]] = y;
            adj[--off[y]] = x;
        }
    }
}

struct Rows{
    Vec off;
    std::unique_ptr<int[]> adj;
    int active = 0, sum = 0, max_degree = 0;

    explicit Rows(int n): off(std::size_t(n) + 1, 0){}

    void prefix(int n){
        for(int v = 0; v < n; ++v){
            max_degree = std::max(max_degree, off[v]);
            active += off[v] != 0;
            sum += off[v];
            off[v] = sum;
        }
        off[n] = sum;
    }

    void build(const Edge* edges, std::size_t m, bool grouped = false){
        adj.reset(new int[sum]);
        fill_rows(edges, m, off.data(), adj.get(), std::size_t(sum) == 2ULL*m, grouped);
    }

#ifdef _OPENMP
    // Each chunk owns a disjoint slice of every row. Exclusive boundaries
    // are computed once between the parallel count and scatter passes.
    void parallel_build(int n, const Edges& edges){
        const int nt = std::min(omp_get_max_threads(), 4);
        const std::size_t stride = (std::size_t(n) + 15) & ~std::size_t(15);
        std::unique_ptr<int[]> local(new int[(nt-1)*stride]);
        auto row = [&](int t){ return t == 0 ? off.data() : local.get() + (t-1)*stride; };
        auto split = [&](int t){ return edges.size()*t/nt; };
#pragma omp parallel for num_threads(nt) schedule(static)
        for(int t = 0; t < nt; ++t){
            auto* c = row(t);
            if(t) std::fill_n(c, n, 0);
            for(std::size_t j = split(t); j < split(t+1); ++j){
                auto [v, w] = edges[j];
                if(v != w){ ++c[v]; ++c[w]; }
            }
        }
        for(int v = 0; v < n; ++v){
            const int before = sum;
            for(int t = 0; t < nt; ++t){
                int& x = row(t)[v];
                sum += x;
                x = sum;
            }
            max_degree = std::max(max_degree, sum-before);
            active += sum != before;
        }
        off[n] = sum;
        adj.reset(new int[sum]);
#pragma omp parallel for num_threads(nt) schedule(static)
        for(int t = 0; t < nt; ++t){
            fill_rows(edges.data() + split(t), split(t+1)-split(t),
                      row(t), adj.get(), std::size_t(sum) == 2ULL*edges.size(), false);
        }
    }
#endif

    int greedy(Vec& mate, const int* order = nullptr) const{
        int count = 0;
        for(int i = 0; i < int(mate.size()); ++i){
            const int v = order ? order[i] : i;
            if(mate[v] >= 0) continue;
            for(int j = off[v]; j < off[v+1]; ++j){
                int w = adj[j];
                if(mate[w] >= 0) continue;
                mate[v] = w;
                mate[w] = v;
                ++count;
                break;
            }
        }
        return count;
    }

    int by_degree(int n, Vec& mate, Vec& order) const{
        const int cap = sum > 32LL*active ? 8 : 32;
        int cnt[33] = {};
        auto bucket = [&](int v){ return std::min(off[v+1]-off[v], cap); };
        for(int v = 0; v < n; ++v) ++cnt[bucket(v)];
        for(int d = 1; d <= cap; ++d) cnt[d] += cnt[d-1];
        for(int v = n; v-- > 0; ) order[--cnt[bucket(v)]] = v;
        const int count = greedy(mate, order.data());
        std::fill(order.begin(), order.end(), 0);
        return count;
    }
};

// Given components of the sample minus S, check the same partition in G.
// If no input edge merges components, the same Tutte-Berge bound applies.
inline bool certifies(const Rows& g, const Edges& edges, const Barrier& s, int pairs){
    const int n = int(s.size());
    int upper = int(std::count(s.begin(), s.end(), 1));
    if(upper > pairs) return false;
    if(upper == pairs){
        for(auto [v, w]: edges)
            if(v != w && !(s[v] | s[w])) return false;
        return true;
    }
    Vec component(n, -1), queue;
    for(int v = 0; v < n; ++v){
        if(s[v] || component[v] >= 0) continue;
        component[v] = v;
        queue.assign(1, v);
        for(std::size_t i = 0; i < queue.size(); ++i){
            int x = queue[i];
            for(int j = g.off[x]; j < g.off[x+1]; ++j){
                int y = g.adj[j];
                if(s[y] || component[y] >= 0) continue;
                component[y] = v;
                queue.push_back(y);
            }
        }
        upper += int(queue.size()) / 2;
    }
    if(upper != pairs) return false;
    for(auto [x, y]: edges)
        if(component[x] != component[y] && !s[x] && !s[y]) return false;
    return true;
}

// A mixed prefix is cheap. If consecutive edges tend to share an endpoint,
// take one edge per stratum instead, spreading the sample across the input.
inline bool try_sample(int n, const Edges& edges, Vec& mate, Barrier* barrier){
    unsigned lg = 0;
    for(unsigned a = unsigned(n)-1; a; a >>= 1) ++lg;
    unsigned shared = 0;
    for(unsigned i = 0; i < 32; ++i){
        const std::size_t j = i*((edges.size()-1)/32);
        auto [x, y] = edges[j];
        auto [a, b] = edges[j+1];
        shared += (x == a) | (x == b) | (y == a) | (y == b);
    }
    const bool grouped = shared >= 16;
    const std::size_t k = std::size_t(n)*((lg+1)/2 + (grouped ? 0 : 2));
    const Edge* sample = edges.data();
    Edges sub;
    if(grouped){
        sub.reserve(k);
        const std::uint64_t step = (std::uint64_t(edges.size()) << 32)/k;
        const std::uint64_t width = step >> 32;
        std::uint32_t rnd = 34532531;
        for(std::size_t i = 0; i < k; ++i){
            rnd = rnd*1664525u + 1013904223u;
            sub.push_back(edges[((i*step) >> 32) + ((rnd*width) >> 32)]);
        }
        sample = sub.data();
    }
    Rows g(n);
    for(std::size_t j = 0; j < k; ++j){
        auto [x, y] = sample[j];
        if(x != y){ ++g.off[x]; ++g.off[y]; }
    }
    g.prefix(n);
    g.build(sample, k);
    Vec candidate(n, -1);
    int pairs = g.greedy(candidate);
    Barrier s(n, 0);
    if(pairs < n/2){
        Vec labels(n), cursor(g.off.begin(), g.off.end()-1);
        Forest forest(n, candidate.data(), labels.data(), g.off.data(),
                      g.adj.get(), cursor.data(), s.data());
        for(int v = 0; v < n && pairs < n/2; ++v){
            if(candidate[v] >= 0 || g.off[v] == g.off[v+1]) continue;
            if(forest.work > 3LL*g.sum) return false;
            if(forest.grow<true>(v)) ++pairs;
        }
    }
    if(pairs < n/2){
        if(!certifies(g, edges, s, pairs)) return false;
        if(barrier) barrier->swap(s);
    }
    mate.swap(candidate);
    return true;
}

inline bool disjoint_prefix(int n, const Edges& edges, Vec& mate){
    int i = 0;
    for(; i < n/2; ++i){
        auto [v, w] = edges[i];
        if(v == w || mate[v] >= 0 || mate[w] >= 0) break;
        mate[v] = w;
        mate[w] = v;
    }
    if(i == n/2) return true;
    while(i){
        auto [v, w] = edges[--i];
        mate[v] = mate[w] = -1;
    }
    return false;
}

// Inputs have already been range-checked by add_edge.
inline Vec run(int n, const Edges& edges, Barrier* barrier){
    if(barrier) barrier->assign(n, 0);
    Vec mate(n, -1);
    const std::size_t m = edges.size();
    if(n <= 1 || !m) return mate;
    if(m >= std::size_t(n/2) && disjoint_prefix(n, edges, mate)) return mate;
    if(n >= 20000 && m > std::size_t(n) && m <= 16ULL*n && structured(edges, mate))
        return mate;
    if(m > 32ULL*n && try_sample(n, edges, mate, barrier)) return mate;

    bool grouped = false;
    if(m > 256 && m > 8ULL*n && m <= 32ULL*n){
        int shared = 0;
        for(std::size_t i = 0; i < 64; ++i){
            const std::size_t j = i*((m-1)/64);
            shared += edges[j].first == edges[j+1].first;
        }
        grouped = shared >= 50;
    }
    Rows g(n);
    auto& off = g.off;
    int count = 0;
#ifdef _OPENMP
    if(!grouped && n >= 150000 && n <= 4000000 && m >= 2ULL*n &&
       !omp_in_parallel() && omp_get_max_threads() >= 2){
        g.parallel_build(n, edges);
        if(!g.sum) return mate;
    }else
#endif
    {
        if(grouped){
            for(std::size_t j = 0; j < m; ){
                const int x = edges[j].first;
                int d = 0, partner = mate[x];
                do{
                    const int y = edges[j++].second;
                    if(y == x) continue;
                    ++d; ++off[y];
                    if(partner < 0 && mate[y] < 0){
                        mate[y] = x;
                        partner = y;
                        ++count;
                    }
                }while(j < m && edges[j].first == x);
                mate[x] = partner;
                off[x] += d;
            }
        }else if(m <= std::size_t(n) && (m < 64 || m <= std::size_t(n)/2 ||
                 edges[0].second == edges[1].first || edges[0].first == edges[1].second)){
            for(auto [v, w]: edges){
                if(v == w) continue;
                ++off[v]; ++off[w];
                if(mate[v] < 0 && mate[w] < 0){
                    mate[v] = w; mate[w] = v;
                    if(++count == n/2) return mate;
                }
            }
        }else{
            for(auto [v, w]: edges)
                if(v != w){ ++off[v]; ++off[w]; }
        }
        g.prefix(n);
        if(count == g.active/2) return mate;
        g.build(edges.data(), m, grouped);
    }
    int active = g.active;
    const int* adj = g.adj.get();
    const bool skew = !grouped && 2ULL*m >= 3ULL*n && g.max_degree < active/2 &&
                      std::int64_t(g.max_degree)*active > 8LL*g.sum;
    Vec labels;
    if(!grouped){
        if(count) std::fill(mate.begin(), mate.end(), -1);
        if(g.max_degree <= 2){
            chains(n, mate.data(), off.data(), adj);
            return mate;
        }
        if(skew){
            labels.resize(n);
            count = g.by_degree(n, mate, labels);
        }else if(g.sum >= 8LL*active){
            count = g.greedy(mate);
        }else if(n >= 32768 && g.max_degree <= 127 && g.sum >= 3LL*active){
            std::unique_ptr<signed char[]> deg(new signed char[n]);
            for(int v = 0; v < n; ++v) deg[v] = off[v+1]-off[v];
            count = batched_seed<12>(n, mate.data(), deg.get(), off.data(), adj);
        }else{
            labels.resize(n);
            for(int v = 0; v < n; ++v) labels[v] = off[v+1]-off[v];
            int gone = 0;
            count = seed(n, mate.data(), labels.data(), off.data(), adj, barrier, gone);
            if(count < 0) return mate;
            active -= gone;
            for(int& t: labels) t = gone && t <= peeled ? dead : 0;
        }
        if(count == active/2) return mate;
    }

    labels.resize(n);
    Vec cursor(off.begin(), off.end()-1);
    Forest forest(n, mate.data(), labels.data(), off.data(), adj, cursor.data(),
                  barrier ? barrier->data() : nullptr);
    int remaining = active - 2*count;
    bool tried = grouped || skew;
    for(int v = 0; v < n && remaining > 1; ++v){
        if(mate[v] >= 0 || off[v] == off[v+1] || labels[v] == dead) continue;
        if(!tried && remaining <= 1024 && active >= 1024){
            tried = true;
            for(int k = 0; k < 3 && remaining > 1; ++k){
                const int gain = forest.probe(v, n, remaining);
                if(!gain) break;
                remaining -= 2*gain;
            }
            if(remaining <= 1) break;
            if(mate[v] >= 0) continue;
        }
        remaining -= forest.grow<false>(v) ? 2 : 1;
    }
    return mate;
}

}  // namespace adaptive_general_matching_detail

class AdaptiveGeneralMatching{
    int n_;
    std::vector<std::pair<int, int>> edges_;
    static constexpr std::size_t max_edges = std::numeric_limits<int>::max()/2;

public:
    explicit AdaptiveGeneralMatching(int vertex_count): n_(vertex_count){
        if(n_ < 0) throw std::runtime_error("AdaptiveGeneralMatching: negative vertex count");
    }

    int vertex_count() const noexcept{ return n_; }
    std::size_t edge_count() const noexcept{ return edges_.size(); }

    void reserve_edges(std::size_t m){
        if(m > max_edges) throw std::length_error("AdaptiveGeneralMatching: too many edges");
        edges_.reserve(m);
    }

    void add_edge(int u, int v){
        if(u < 0 || v < 0 || u >= n_ || v >= n_)
            throw std::runtime_error("AdaptiveGeneralMatching::add_edge: vertex out of range");
        if(u == v) return;
        if(edges_.size() == max_edges)
            throw std::length_error("AdaptiveGeneralMatching: too many edges");
        edges_.emplace_back(u, v);
    }

    // Optional output: a byte mask of a Tutte-Berge barrier.
    AdaptiveGeneralMatchingResult solve(std::vector<unsigned char>* barrier = nullptr) const{
        auto mate = adaptive_general_matching_detail::run(n_, edges_, barrier);
        const int free_count = int(std::count(mate.begin(), mate.end(), -1));
        return {(n_ - free_count)/2, std::move(mate)};
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_MATCHING_GENERAL_ADAPTIVE_GENERAL_MATCHING_HPP_INCLUDED
