#ifndef CPPLIB_SRC_APPROXIMATE_GRAPH_RANDOMIZED_MAXIMUM_WEIGHT_GENERAL_MATCHING_HPP_INCLUDED
#define CPPLIB_SRC_APPROXIMATE_GRAPH_RANDOMIZED_MAXIMUM_WEIGHT_GENERAL_MATCHING_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../../algorithm/matching/general/maximum_weight_general_matching.hpp"
#include "randomized_general_matching.hpp"

namespace approximate::graph{

struct RandomizedMaximumWeightGeneralMatchingResult{
    int cardinality;
    long long weight;
    std::vector<int> mate;
};

namespace randomized_weighted_matching_detail{

using Edge = MaximumWeightGeneralMatchingEdge<long long>;
using Edges = std::vector<Edge>;
using Vec = std::vector<int>;
using Wide = __int128_t;
inline constexpr int small_limit = 512;
inline constexpr int sparse_limit = 2048;
inline constexpr int thin_limit = 1024;
inline constexpr int keep = 12;

class Solver{
    const int n;
    const Edges& edges;
    randomized_matching_detail::Random rng;
    Vec off, adj, chosen, index, active;

    int other(int id, int x) const{
        return edges[id].from ^ edges[id].to ^ x;
    }
    void take(Vec& matching, int id) const{
        matching[edges[id].from] = matching[edges[id].to] = id;
    }

    // Keep the heaviest copy in both rows, breaking ties by input order.
    void build(){
        for(const auto& e: edges){ ++off[e.from]; ++off[e.to]; }
        for(int x = 0; x < n; ++x) off[x+1] += off[x];
        for(int i = int(edges.size()); i-- > 0; ){
            adj[--off[edges[i].from]] = i;
            adj[--off[edges[i].to]] = i;
        }
        int end = 0;
        for(int x = 0; x < n; ++x){
            int start = off[x];
            off[x] = end;
            for(int i = start; i < off[x+1]; ++i){
                int id = adj[i], y = other(id,x);
                if(index[y] < off[x]){
                    index[y] = end;
                    adj[end++] = id;
                }else if(edges[adj[index[y]]].weight < edges[id].weight){
                    adj[index[y]] = id;
                }
            }
        }
        off[n] = end;
        std::fill(index.begin(), index.end(), -1);
    }

    std::vector<unsigned char> preferred;

    // The matching is stored as edge IDs so that a local solution can
    // be combined with a different matching using the original weights.
    void blossom(const Vec& block, Vec& output, bool thin = false){
        using namespace minimum_weight_general_matching_internal;
        int k = int(block.size());
        for(int i = 0; i < k; ++i) index[block[i]] = i;
        std::vector<WeightedEdge> local;
        for(int x: block){
            for(int j = off[x]; j < off[x+1]; ++j){
                int id = adj[j], y = other(id,x);
                if(index[y] <= index[x]) continue;
                if(thin && !preferred[id]) continue;
                local.push_back({index[x], index[y], edges[id].weight});
            }
        }
        auto match = WeightedBlossom(k, std::move(local)).solve(false);
        for(int x: block){
            int p = match[index[x]];
            output[x] = -1;
            if(p >= 0){
                for(int j = off[x]; j < off[x+1]; ++j){
                    if(other(adj[j],x) == block[p]){ output[x] = adj[j]; break; }
                }
            }
            index[x] = -1;
        }
    }

    // Maximum weight independent set on a sequence of edge IDs.
    std::vector<Wide> dp;
    Vec first, second;
    Wide path(const Vec& ids, int l, int r, Vec& result){
        dp.resize(r-l+2);
        dp[0] = dp[1] = 0;
        for(int i = 0; i < r-l; ++i)
            dp[i+2] = std::max(dp[i+1], dp[i]+edges[ids[l+i]].weight);
        result.clear();
        for(int i = r-l; i > 0; ){
            if(dp[i+1] == dp[i]) --i;
            else{ result.push_back(ids[l+i-1]); i -= 2; }
        }
        return dp.back();
    }
    void optimize_chain(const Vec& ids, bool cycle){
        int k = int(ids.size());
        Wide best = path(ids, 0, k-int(cycle), first);
        if(cycle && path(ids, 1, k, second) > best) first.swap(second);
        for(int id: first) take(chosen,id);
    }

    // The union of two matchings splits into paths, even cycles and
    // shared edges. DP may switch only part of an alternating component.
    void merge(const Vec& candidate){
        std::vector<unsigned char> seen(n);
        Vec ids;
        for(int phase = 0; phase < 2; ++phase){
            for(int start: active){
                if(seen[start] || chosen[start] == candidate[start]) continue;
                if(!phase && chosen[start] >= 0 && candidate[start] >= 0) continue;
                ids.clear();
                int x = start, prev = -1;
                do{
                    int id = chosen[x] >= 0 && chosen[x] != prev ? chosen[x] : candidate[x];
                    seen[x] = 1;
                    chosen[x] = -1;
                    if(id < 0 || id == prev) break;
                    ids.push_back(id);
                    x = other(id,x);
                    prev = id;
                }while(x != start);
                optimize_chain(ids, x == start);
            }
        }
    }

    // In a rooted tree, gain[x] is the extra weight available if x
    // can be matched to a child. Only one child can be selected.
    void components(){
        Vec parent(n,-1), block, ids;
        std::vector<long long> gain(n);
        for(int root = 0; root < n; ++root){
            if(parent[root] >= 0 || off[root] == off[root+1]) continue;
            parent[root] = root;
            block.assign(1, root);
            int incidences = 0;
            bool cycle = true;
            for(std::size_t i = 0; i < block.size(); ++i){
                int x = block[i], degree = off[x+1]-off[x];
                incidences += degree;
                cycle &= degree == 2;
                for(int j = off[x]; j < off[x+1]; ++j){
                    int y = other(adj[j],x);
                    if(parent[y] < 0){
                        parent[y] = x;
                        block.push_back(y);
                    }
                }
            }
            if(incidences/2 == int(block.size())-1){
                for(int i = int(block.size())-1; i >= 0; --i){
                    int x = block[i];
                    for(int j = off[x]; j < off[x+1]; ++j){
                        int id = adj[j], y = other(id,x);
                        if(parent[y] == x && edges[id].weight-gain[y] > gain[x]){
                            gain[x] = edges[id].weight-gain[y];
                            chosen[x] = id;
                        }
                    }
                }
                for(int x: block) if(chosen[x] >= 0) take(chosen,chosen[x]);
            }else if(cycle){
                ids.clear();
                int x = root, id = -1;
                do{
                    id = adj[off[x]+int(adj[off[x]] == id)];
                    ids.push_back(id);
                    x = other(id,x);
                }while(x != root);
                optimize_chain(ids,true);
            }else if(int(block.size()) <= small_limit ||
                     (int(block.size()) <= sparse_limit && incidences <= 2*keep*int(block.size()))){
                blossom(block,chosen);
            }else if(int(block.size()) <= thin_limit){
                // Bound the blossom input on medium-sized dense components.
                // Keep an edge if either endpoint ranks it in its top list.
                if(preferred.empty()) preferred.resize(edges.size());
                for(int x: block){
                    int end = off[x]+std::min(keep,off[x+1]-off[x]);
                    rng.shuffle(adj,off[x],off[x+1]);
                    std::partial_sort(adj.begin()+off[x],adj.begin()+end,adj.begin()+off[x+1],
                        [&](int a, int b){ return edges[a].weight > edges[b].weight; });
                    for(int j = off[x]; j < end; ++j) preferred[adj[j]] = 1;
                }
                blossom(block,chosen,true);
                active.insert(active.end(), block.begin(), block.end());
            }else{
                active.insert(active.end(), block.begin(), block.end());
            }
        }
    }

    // Each vertex quotes the value of its best alternative to the
    // requesting neighbor. Two maxima suffice for all outgoing quotes.
    struct Offers{
        long long best = 0, next = 0;
        int edge = -1;
        long long excluding(int id) const{ return edge == id ? next : best; }
        void add(long long value, int id){
            if(value > best){ next = best; best = value; edge = id; }
            else if(value > next) next = value;
        }
    };
    std::vector<Offers> offer;
    struct Arc{ int to, id; long long weight; };
    std::vector<Arc> arc;

    void update(int x){
        Offers row;
        for(int j = off[x]; j < off[x+1]; ++j){
            auto [y,id,w] = arc[j];
            row.add(w-offer[y].excluding(id), id);
        }
        offer[x] = row;
    }

    void propose(const Vec& order, bool alternate){
        Vec candidate(n,-1);
        if(!alternate){
            for(int x: order){
                int id = offer[x].edge;
                if(id >= 0 && offer[other(id,x)].edge == id) take(candidate,id);
            }
        }
        for(int x: order){
            if(candidate[x] >= 0) continue;
            int best = -1;
            long long value = std::numeric_limits<long long>::lowest();
            for(int j = off[x]; j < off[x+1]; ++j){
                auto [y,id,w] = arc[j];
                if(candidate[y] >= 0 || (alternate && id == chosen[x])) continue;
                long long score = w - offer[y].excluding(id);
                if(score > value){ best = id; value = score; }
            }
            if(best >= 0) take(candidate,best);
        }
        merge(candidate);
    }

    // A weight-based partition may cut pairs and needs a merge.
    // The price-based partition keeps pairs together and can update in place.
    void refine(const Vec& ids, bool tight){
        Vec parent(n,-1);
        auto root = [&](int x){
            while(parent[x] >= 0){
                int p = parent[x];
                if(parent[p] < 0) return p;
                x = parent[x] = parent[p];
            }
            return x;
        };
        constexpr int limit = 24;
        auto join = [&](int x, int y){
            x = root(x);
            y = root(y);
            if(x == y || -parent[x]-parent[y] > limit) return;
            if(parent[x] > parent[y]) std::swap(x,y);
            parent[x] += parent[y];
            parent[y] = x;
        };
        if(tight){
            // Keep incumbent edges and collect competitors whose weight
            // covers both endpoint prices. Prices only guide the partition.
            for(int x: active) if(chosen[x] >= 0) join(x,other(chosen[x],x));
            for(int id: ids){
                auto [x,y,w] = edges[id];
                Wide cost = Wide(offer[x].best)+offer[x].next+offer[y].best+offer[y].next;
                if(cost <= 2*Wide(w)) join(x,y);
            }
        }else{
            std::vector<long long> high(n);
            for(int id: ids){
                auto [x,y,w] = edges[id];
                if(!high[x]) high[x] = w;
                if(!high[y]) high[y] = w;
                if(2*Wide(w) >= std::min(high[x],high[y])) join(x,y);
            }
        }
        Vec head(n,-1), next(n), block, candidate;
        if(!tight) candidate.assign(n,-1);
        for(int x: active){
            int p = root(x);
            next[x] = head[p];
            head[p] = x;
        }
        for(int x: active){
            if(parent[x] > -3) continue;
            block.clear();
            for(int y = head[x]; y >= 0; y = next[y]) block.push_back(y);
            if(tight) blossom(block,chosen);
            else blossom(block,candidate);
        }
        if(!tight) merge(candidate);
    }

    // Stable LSD radix sort. Input order breaks ties even for parallel
    // edges. A signed positive weight needs at most eight byte passes.
    Vec descending(){
        std::vector<unsigned char> live(edges.size());
        for(int x: active)
            for(int j = off[x]; j < off[x+1]; ++j) live[adj[j]] = 1;
        Vec ids;
        long long high = 0;
        for(int i = 0; i < int(edges.size()); ++i) if(live[i]){
            ids.push_back(i);
            high = std::max(high,edges[i].weight);
        }
        Vec tmp(ids.size());
        for(int shift = 0; shift < 64 && (high >> shift); shift += 8){
            auto digit = [&](int i){ return int((edges[i].weight >> shift) & 255); };
            int count[256] = {};
            for(int id: ids) ++count[digit(id)];
            int begin = 0;
            for(int i = 255; i >= 0; --i){
                int size = count[i];
                count[i] = begin;
                begin += size;
            }
            for(int id: ids) tmp[count[digit(id)]++] = id;
            ids.swap(tmp);
        }
        return ids;
    }

    void search(){
        Vec ids = descending();
        auto fill = [&]{
            for(int id: ids){
                const auto& e = edges[id];
                if(chosen[e.from] < 0 && chosen[e.to] < 0) take(chosen,id);
            }
        };
        // Start from the descending greedy lower bound even when an
        // initial solution was computed on a sparsified component.
        if(!preferred.empty()){
            Vec old = chosen;
            for(int x: active) chosen[x] = -1;
            fill();
            merge(old);
        }else fill();
        const long long high = edges[ids.front()].weight, low = edges[ids.back()].weight;
        if(4*Wide(low) >= 3*Wide(high)){
            RandomizedGeneralMatching graph(n);
            for(int id: ids) graph.add_edge(edges[id].from,edges[id].to);
            auto result = graph.solve(rng.below(std::numeric_limits<int>::max()));
            Vec candidate(n,-1);
            for(int id: ids){
                const auto& e = edges[id];
                if(result.mate[e.from] == e.to) take(candidate,id);
            }
            merge(candidate);
            fill();
            if(low == high) return;
        }
        // Visit the CSR rows in memory order between randomized sweeps.
        for(int x: active) index[x] = 1;
        active.clear();
        for(int x = 0; x < n; ++x) if(index[x] == 1){
            active.push_back(x);
            index[x] = -1;
        }
        arc.resize(off[n]);
        for(int x: active){
            for(int j = off[x]; j < off[x+1]; ++j){
                int id = adj[j];
                arc[j] = {other(id,x),id,edges[id].weight};
            }
        }
        offer.resize(n);
        Vec order = active;
        int sweeps = ids.size() <= 24*active.size() ? 8 : 2;
        for(int round = 0; round < 2; ++round){
            rng.shuffle(order,0,int(order.size()));
            for(int x: order) update(x);
            for(int step = 0; step < sweeps; ++step)
                for(int x: active) update(x);
            propose(order,false);
            propose(order,true);
        }
        std::vector<Arc>().swap(arc);
        fill();
        if(active.size() <= 4096 && ids.size() <= keep*active.size()){
            // A sparse residual can be optimized in a single block.
            // Keep every incumbent pair and edges close to the price
            // threshold. No optimality assumption about prices is needed.
            preferred.assign(edges.size(),0);
            Wide margin = 2 + high/8;
            for(int id: ids){
                auto [x,y,w] = edges[id];
                Wide cost = Wide(offer[x].best)+offer[x].next+offer[y].best+offer[y].next;
                preferred[id] = chosen[x] == id || 4*Wide(low) >= 3*Wide(high) ||
                                cost <= 2*Wide(w)+margin;
            }
            blossom(active,chosen,true);
        }else{
            refine(ids,false);
            fill();
            refine(ids,true);
        }
        fill();
    }

public:
    Solver(int size, const Edges& input, std::uint64_t seed)
        : n(size), edges(input), rng(seed), off(std::size_t(n)+1), adj(2*edges.size()),
          chosen(n,-1), index(n,-1){}

    RandomizedMaximumWeightGeneralMatchingResult run(){
        build();
        components();
        if(!active.empty()) search();
        int count = 0;
        Wide weight = 0;
        for(int x = 0; x < n; ++x){
            int id = chosen[x];
            if(id < 0) continue;
            chosen[x] = other(id,x);
            if(x < chosen[x]){
                ++count;
                weight += edges[id].weight;
            }
        }
        if(weight > std::numeric_limits<long long>::max())
            throw std::overflow_error("RandomizedMaximumWeightGeneralMatching: weight overflow");
        return {count,static_cast<long long>(weight),std::move(chosen)};
    }
};

}  // namespace randomized_weighted_matching_detail

class RandomizedMaximumWeightGeneralMatching{
    int n_;
    std::size_t count_ = 0;
    randomized_weighted_matching_detail::Edges edges_;
public:
    static constexpr int exact_limit = randomized_weighted_matching_detail::small_limit;

    explicit RandomizedMaximumWeightGeneralMatching(int n): n_(n){
        if(n < 0) throw std::runtime_error("RandomizedMaximumWeightGeneralMatching: negative size");
    }
    int vertex_count() const noexcept{ return n_; }
    std::size_t edge_count() const noexcept{ return count_; }
    void add_edge(int u, int v, long long weight){
        if(u < 0 || v < 0 || u >= n_ || v >= n_)
            throw std::runtime_error("RandomizedMaximumWeightGeneralMatching: vertex out of range");
        if(u == v) return;
        if(count_ >= std::size_t(std::numeric_limits<int>::max()/2))
            throw std::length_error("RandomizedMaximumWeightGeneralMatching: too many edges");
        if(weight > 0) edges_.push_back({u,v,weight});
        ++count_;
    }
    RandomizedMaximumWeightGeneralMatchingResult solve(std::uint64_t seed) const{
        if(edges_.empty()) return {0,0,std::vector<int>(n_,-1)};
        if(n_ <= exact_limit){
            auto result = maximum_weight_general_matching(n_,edges_);
            return {result.size,result.weight,std::move(result.match)};
        }
        return randomized_weighted_matching_detail::Solver(n_,edges_,seed).run();
    }
    RandomizedMaximumWeightGeneralMatchingResult solve() const{
        return solve(n_ <= exact_limit ? 0 : randomized_matching_detail::fresh_seed());
    }
};

}  // namespace approximate::graph

#endif  // CPPLIB_SRC_APPROXIMATE_GRAPH_RANDOMIZED_MAXIMUM_WEIGHT_GENERAL_MATCHING_HPP_INCLUDED
