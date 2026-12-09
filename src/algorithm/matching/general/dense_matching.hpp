#ifndef CPPLIB_SRC_ALGORITHM_MATCHING_GENERAL_DENSE_MATCHING_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATCHING_GENERAL_DENSE_MATCHING_HPP_INCLUDED

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

struct DenseMatchingResult{
    int cardinality;
    std::vector<int> mate;
};

class DenseMatching{
    using Word = std::uint64_t;
    int n_, words_;
    std::vector<Word> adjacency_;

    static int checked_count(int n){
        if(n < 0) throw std::runtime_error("DenseMatching: negative vertex count");
        return n;
    }
    static Word bit(int v){ return Word(1) << (v & 63); }
    static int first_bit(Word x){ return __builtin_ctzll(x); }

    class Search{
        const int n, words;
        const std::vector<Word>& adj;
        std::vector<int> mate, state, root, depth, pre, bridge;
        std::vector<int> group, base, size, tail, next, stack, cursor;
        std::vector<std::vector<Word>> masks;
        std::vector<Word> eligible, exposed;
        std::vector<int> live_words, word_pos;
        std::vector<std::pair<int, int>> lift;

        const Word* row(int v) const{ return adj.data() + std::size_t(v) * words; }
        int b(int v) const{ return base[group[v]]; }
        int parent(int v) const{ return b(pre[v]); }
        int first(int v, int except = -1) const{
            const Word* r = row(v);
            for(int j: live_words){
                Word z = r[j] & exposed[j];
                if(except >= 0 && j == (except >> 6)) z &= ~bit(except);
                if(z) return 64 * j + first_bit(z);
            }
            return -1;
        }
        void remove_exposed(int v){
            const int j = v >> 6;
            exposed[j] &= ~bit(v);
            if(exposed[j]) return;
            const int k = word_pos[j], last = live_words.back();
            live_words[k] = last;
            word_pos[last] = k;
            live_words.pop_back();
        }
        // The physical representative is chosen by size; the logical base
        // is the ancestor at which the blossom was contracted.
        void merge(int x, int y, int anchor){
            int a = group[x], c = group[y];
            if(a == c) return;
            if(size[a] < size[c]) std::swap(a, c);
            auto& mask = masks[a];
            if(size[a] == 1){
                mask.assign(words, 0);
                mask[a >> 6] |= bit(a);
            }
            for(int v = c; v != -1; v = next[v]){
                group[v] = a;
                mask[v >> 6] |= bit(v);
            }
            next[tail[a]] = c;
            tail[a] = tail[c];
            size[a] += size[c];
            base[a] = anchor;
        }
        // Iterative lifting of the even alternating path to an exposed root.
        void rematch(int v, int w){
            lift.emplace_back(v, w);
            while(!lift.empty()){
                auto [x, y] = lift.back();
                lift.pop_back();
                const int t = mate[x];
                mate[x] = y;
                if(t < 0 || mate[t] != x) continue;
                const int p = pre[x], q = bridge[x];
                if(q < 0){
                    mate[t] = p;
                    lift.emplace_back(p, t);
                }else{
                    lift.emplace_back(q, p);
                    lift.emplace_back(p, q);
                }
            }
        }
        void contract(int x, int y){
            int a = b(x), c = b(y);
            while(a != c){
                if(depth[a] < depth[c]) std::swap(a, c);
                a = parent(a);
            }
            const int lca = a;
            for(int s: {x, y}){
                for(int v = b(s); v != lca;){
                    const int t = mate[v], p = parent(v);
                    assert(t >= 0 && state[t] == 1);
                    state[t] = 2;
                    pre[t] = x;
                    bridge[t] = y;
                    root[t] = root[x];
                    eligible[t >> 6] |= bit(t);
                    stack.push_back(t);
                    merge(lca, v, lca);
                    merge(lca, t, lca);
                    v = p;
                }
            }
        }
        bool augment(){
            state.assign(n, 0);
            root.resize(n); depth.resize(n); pre.resize(n); bridge.resize(n);
            group.resize(n); base.resize(n); size.assign(n, 1);
            tail.resize(n); next.assign(n, -1); cursor.assign(n, 0);
            std::iota(group.begin(), group.end(), 0);
            std::iota(base.begin(), base.end(), 0);
            std::iota(tail.begin(), tail.end(), 0);
            eligible.assign(words, ~Word(0));
            stack.clear();
            for(int v = n - 1; v >= 0; --v){
                if(mate[v] != -1) continue;
                state[v] = 2;
                root[v] = v;
                depth[v] = 0;
                pre[v] = bridge[v] = -1;
                stack.push_back(v);
            }
            // Each outer vertex scans its row at most once. An omitted inner
            // vertex that becomes outer later scans its own row instead.
            while(!stack.empty()){
                const int x = stack.back(), j = cursor[x], g = group[x];
                if(j == words){ stack.pop_back(); continue; }
                Word z = row(x)[j] & eligible[j];
                if(size[g] > 1) z &= ~masks[g][j];
                if(!z){ ++cursor[x]; continue; }
                const int y = 64 * j + first_bit(z);
                if(state[y] == 0){
                    const int v = mate[y];
                    assert(v >= 0 && state[v] == 0);
                    state[y] = 1;
                    eligible[y >> 6] &= ~bit(y);
                    state[v] = 2;
                    root[v] = root[x];
                    depth[v] = depth[b(x)] + 1;
                    pre[v] = x;
                    bridge[v] = -1;
                    stack.push_back(v);
                }else if(root[x] != root[y]){
                    rematch(x, y);
                    rematch(y, x);
                    return true;
                }else{
                    contract(x, y);
                }
            }
            return false;
        }

        void reset_exposed(){
            exposed.assign(words, 0);
            live_words.clear();
            word_pos.resize(words);
            for(int v = 0; v < n; ++v){
                if(mate[v] == -1) exposed[v >> 6] |= bit(v);
            }
            for(int j = 0; j < words; ++j){
                if(exposed[j]){
                    word_pos[j] = static_cast<int>(live_words.size());
                    live_words.push_back(j);
                }
            }
        }
        int greedy(const std::vector<int>& order, int upper){
            reset_exposed();
            int count = 0;
            for(int u: order){
                if(mate[u] != -1) continue;
                const int v = first(u);
                if(v == -1) continue;
                mate[u] = v; mate[v] = u;
                remove_exposed(u); remove_exposed(v);
                if(++count == upper) break;
            }
            return count;
        }
        int repair(int count, int upper){
            // Repair length-three augmenting paths without enumerating edges.
            // Only words still containing an exposed vertex are examined.
            for(int u = 0; u < n && count < upper; ++u){
                const int v = mate[u];
                if(v <= u) continue;
                int a = first(u);
                if(a < 0) continue;
                int c = first(v, a);
                if(c < 0){
                    c = a;
                    if(!(row(v)[c >> 6] & bit(c))) continue;
                    a = first(u, c);
                    if(a < 0) continue;
                }
                mate[u] = a; mate[a] = u;
                mate[v] = c; mate[c] = v;
                remove_exposed(a); remove_exposed(c);
                ++count;
            }
            return count;
        }

    public:
        Search(int n_, int words_, const std::vector<Word>& adj_)
            : n(n_), words(words_), adj(adj_), mate(n, -1){}

        DenseMatchingResult solve(){
            std::vector<int> order(n);
            std::iota(order.begin(), order.end(), 0);
            int upper = n / 2;
            int count = greedy(order, upper);
            if(count == upper) return {count, std::move(mate)};
            // An isolated vertex need not be an exposed root of the forest.
            int active = n;
            for(int v = 0; v < n; ++v){
                if(mate[v] != -1) continue;
                const Word* r = row(v);
                if(std::all_of(r, r + words, [](Word x){ return x == 0; })){
                    mate[v] = -2;
                    remove_exposed(v);
                    --active;
                }
            }
            upper = active / 2;
            count = repair(count, upper);
            // Static degree ordering is a second, cheap seed on structured
            // dense inputs. Keep the better of the two valid matchings.
            if(count < upper){
                auto saved = mate;
                std::vector<int> degree(n, 0);
                for(int v = 0; v < n; ++v){
                    if(mate[v] == -2) continue;
                    mate[v] = -1;
                    const Word* r = row(v);
                    for(int j = 0; j < words; ++j) degree[v] += __builtin_popcountll(r[j]);
                }
                std::sort(order.begin(), order.end(), [&](int u, int v){
                    return degree[u] != degree[v] ? degree[u] < degree[v] : u < v;
                });
                const int alternative = repair(greedy(order, upper), upper);
                if(alternative > count) count = alternative;
                else mate.swap(saved);
            }
            if(count < upper){
                masks.resize(n);
                stack.reserve(n);
                lift.reserve(n);
                while(count < upper && augment()) ++count;
            }
            std::replace(mate.begin(), mate.end(), -2, -1);
            return {count, std::move(mate)};
        }
    };

public:
    explicit DenseMatching(int n): n_(checked_count(n)), words_(n_ / 64 + (n_ % 64 != 0)){
        if(words_ && std::size_t(n_) > adjacency_.max_size() / std::size_t(words_)){
            throw std::length_error("DenseMatching: adjacency is too large");
        }
        adjacency_.resize(std::size_t(n_) * words_);
    }

    int vertex_count() const noexcept{ return n_; }

    void add_edge(int u, int v){
        if(u < 0 || u >= n_ || v < 0 || v >= n_){
            throw std::runtime_error("DenseMatching::add_edge: vertex out of range");
        }
        if(u == v) return;
        adjacency_[std::size_t(u) * words_ + (v >> 6)] |= bit(v);
        adjacency_[std::size_t(v) * words_ + (u >> 6)] |= bit(u);
    }

    DenseMatchingResult solve() const{
        return Search(n_, words_, adjacency_).solve();
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_MATCHING_GENERAL_DENSE_MATCHING_HPP_INCLUDED
