#ifndef CPPLIB_SRC_ALGORITHM_MATCHING_GENERAL_GENERAL_MATCHING_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATCHING_GENERAL_GENERAL_MATCHING_HPP_INCLUDED

#include <algorithm>
#include <numeric>
#include <queue>
#include <stdexcept>
#include <vector>

struct GeneralMatchingResult{
    int size;
    std::vector<int> match;
};

struct GeneralMatching{
    int n;
    std::vector<std::vector<int>> graph;
    std::vector<int> match;
    std::vector<int> parent;
    std::vector<int> base;
    std::vector<char> used;
    std::vector<char> blossom;
    std::queue<int> que;

private:
    std::vector<int> forest;
    std::vector<char> in_forest;
    std::vector<int> blossom_bases;
    std::vector<unsigned int> ancestor_at;
    unsigned int ancestor_epoch = 0;

    void enter_forest(int vertex){
        if(in_forest[vertex]) return;
        forest.push_back(vertex);
        in_forest[vertex] = 1;
    }

    void mark_base(int vertex){
        const int root = base[vertex];
        if(blossom[root]) return;
        blossom_bases.push_back(root);
        blossom[root] = 1;
    }

    void clear_blossom(){
        for(int root: blossom_bases) blossom[root] = 0;
        blossom_bases.clear();
    }

public:
    explicit GeneralMatching(int n_)
        : n(n_ < 0
            ? throw std::runtime_error(
                "library assertion fault: range violation (GeneralMatching)."
            )
            : n_),
          graph(static_cast<std::size_t>(n)),
          match(static_cast<std::size_t>(n), -1),
          parent(static_cast<std::size_t>(n), -1),
          base(static_cast<std::size_t>(n)),
          used(static_cast<std::size_t>(n)),
          blossom(static_cast<std::size_t>(n)),
          in_forest(static_cast<std::size_t>(n)),
          ancestor_at(static_cast<std::size_t>(n)){
        std::iota(base.begin(), base.end(), 0);
    }

    void add_edge(int u, int v){
        if(u < 0 || n <= u || v < 0 || n <= v)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (GeneralMatching::add_edge).");
        }
        if(u == v) return;
        graph[static_cast<std::size_t>(u)].push_back(v);
        graph[static_cast<std::size_t>(v)].push_back(u);
    }

    int lca(int a, int b){
        if(++ancestor_epoch == 0){
            std::fill(ancestor_at.begin(), ancestor_at.end(), 0);
            ++ancestor_epoch;
        }
        while(true){
            a = base[static_cast<std::size_t>(a)];
            ancestor_at[static_cast<std::size_t>(a)] = ancestor_epoch;
            if(match[static_cast<std::size_t>(a)] == -1) break;
            a = parent[static_cast<std::size_t>(match[static_cast<std::size_t>(a)])];
        }
        while(true){
            b = base[static_cast<std::size_t>(b)];
            if(ancestor_at[static_cast<std::size_t>(b)] == ancestor_epoch) return b;
            b = parent[static_cast<std::size_t>(match[static_cast<std::size_t>(b)])];
        }
    }

    void mark_path(int v, int b, int child){
        while(base[static_cast<std::size_t>(v)] != b){
            mark_base(v);
            mark_base(match[static_cast<std::size_t>(v)]);
            parent[static_cast<std::size_t>(v)] = child;
            child = match[static_cast<std::size_t>(v)];
            v = parent[static_cast<std::size_t>(match[static_cast<std::size_t>(v)])];
        }
    }

    int find_path(int root){
        clear_blossom();
        for(int vertex: forest){
            used[vertex] = in_forest[vertex] = 0;
            parent[vertex] = -1;
            base[vertex] = vertex;
        }
        forest.clear();
        while(!que.empty()) que.pop();
        que.push(root);
        used[static_cast<std::size_t>(root)] = 1;
        enter_forest(root);
        while(!que.empty()){
            int v = que.front();
            que.pop();
            for(int to: graph[static_cast<std::size_t>(v)]){
                if(base[static_cast<std::size_t>(v)] == base[static_cast<std::size_t>(to)] ||
                   match[static_cast<std::size_t>(v)] == to){
                    continue;
                }
                if(to == root ||
                   (match[static_cast<std::size_t>(to)] != -1 &&
                    parent[static_cast<std::size_t>(match[static_cast<std::size_t>(to)])] != -1)){
                    int curbase = lca(v, to);
                    clear_blossom();
                    mark_path(v, curbase, to);
                    mark_path(to, curbase, v);
                    for(int i: forest){
                        if(blossom[static_cast<std::size_t>(base[static_cast<std::size_t>(i)])]){
                            base[static_cast<std::size_t>(i)] = curbase;
                            if(!used[static_cast<std::size_t>(i)]){
                                used[static_cast<std::size_t>(i)] = 1;
                                que.push(i);
                            }
                        }
                    }
                }else if(parent[static_cast<std::size_t>(to)] == -1){
                    parent[static_cast<std::size_t>(to)] = v;
                    enter_forest(to);
                    if(match[static_cast<std::size_t>(to)] == -1){
                        return to;
                    }
                    int next = match[static_cast<std::size_t>(to)];
                    used[static_cast<std::size_t>(next)] = 1;
                    enter_forest(next);
                    que.push(next);
                }
            }
        }
        return -1;
    }

    GeneralMatchingResult solve(){
        int result = 0;
        for(int v = 0; v < n; v++){
            if(v < match[static_cast<std::size_t>(v)]) ++result;
        }
        // A maximal initial matching reduces the number of blossom searches.
        for(int v = 0; v < n && result < n / 2; ++v){
            if(match[v] != -1) continue;
            for(int to: graph[v]){
                if(match[to] != -1) continue;
                match[v] = to;
                match[to] = v;
                ++result;
                break;
            }
        }
        for(int i = 0; i < n && result < n / 2; i++){
            if(match[static_cast<std::size_t>(i)] != -1 || graph[i].empty()) continue;
            int v = find_path(i);
            if(v == -1) continue;
            while(v != -1){
                int pv = parent[static_cast<std::size_t>(v)];
                int nv = match[static_cast<std::size_t>(pv)];
                match[static_cast<std::size_t>(v)] = pv;
                match[static_cast<std::size_t>(pv)] = v;
                v = nv;
            }
            result++;
        }
        return {result, match};
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_MATCHING_GENERAL_GENERAL_MATCHING_HPP_INCLUDED
