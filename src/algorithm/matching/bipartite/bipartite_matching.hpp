#ifndef CPPLIB_SRC_ALGORITHM_MATCHING_BIPARTITE_BIPARTITE_MATCHING_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATCHING_BIPARTITE_BIPARTITE_MATCHING_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <vector>

struct BipartiteMatchingResult{
    int size;
    std::vector<int> left_match;
    std::vector<int> right_match;
};

struct BipartiteMatching{
    int left_size;
    int right_size;
    std::vector<std::vector<int>> graph;
    std::vector<int> left_match;
    std::vector<int> right_match;
    std::vector<int> dist;

private:
    struct Frame{
        int left;
        std::size_t next_edge;
    };

    std::vector<int> queue;
    std::size_t free_left_count = 0;
    std::vector<Frame> path;

public:
    BipartiteMatching(int left_size_, int right_size_)
        : left_size(left_size_ < 0
            ? throw std::runtime_error(
                "library assertion fault: range violation (BipartiteMatching)."
            )
            : left_size_),
          right_size(right_size_ < 0
            ? throw std::runtime_error(
                "library assertion fault: range violation (BipartiteMatching)."
            )
            : right_size_),
          graph(static_cast<std::size_t>(left_size)),
          left_match(static_cast<std::size_t>(left_size), -1),
          right_match(static_cast<std::size_t>(right_size), -1),
          dist(static_cast<std::size_t>(left_size), -1){}

    void add_edge(int left, int right){
        if(left < 0 || left_size <= left || right < 0 || right_size <= right)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (BipartiteMatching::add_edge).");
        }
        graph[static_cast<std::size_t>(left)].push_back(right);
    }

private:
    template<bool SkipIsolated>
    void seed_layers(){
        queue.clear();
        queue.reserve(static_cast<std::size_t>(left_size));
        for(int v = 0; v < left_size; v++){
            if(left_match[v] == -1){
                dist[v] = 0;
                if constexpr(SkipIsolated){
                    if(graph[v].empty()) continue;
                }
                queue.push_back(v);
            }else{
                dist[v] = -1;
            }
        }
        free_left_count = queue.size();
    }

    bool build_layers(){
        bool found = false;
        for(std::size_t head = 0; head < queue.size(); ++head){
            const int v = queue[head];
            for(int to: graph[v]){
                const int next = right_match[to];
                if(next == -1){
                    found = true;
                }else if(dist[next] == -1){
                    dist[next] = dist[v] + 1;
                    queue.push_back(next);
                }
            }
        }
        return found;
    }

    bool augment_one(){
        if(queue.empty()) return false;
        std::vector<int> predecessor;
        predecessor.reserve(static_cast<std::size_t>(left_size));
        predecessor.resize(free_left_count, -1);
        for(int head = 0; head < static_cast<int>(queue.size()); ++head){
            const int left = queue[head];
            for(int right: graph[left]){
                const int next = right_match[right];
                if(next == -1){
                    for(int at = head; at != -1; at = predecessor[at]){
                        const int from = queue[at];
                        right_match[right] = from;
                        std::swap(left_match[from], right);
                    }
                    return true;
                }
                if(dist[next] == -1){
                    dist[next] = dist[left] + 1;
                    queue.push_back(next);
                    predecessor.push_back(head);
                }
            }
        }
        return false;
    }

public:
    bool bfs(){
        seed_layers<false>();
        return build_layers();
    }

    bool dfs(int v){
        if(dist[v] != 0 || left_match[v] != -1) return false;
        path.clear();
        std::size_t edge = 0;
        while(true){
            const auto& neighbors = graph[v];
            const int next_layer = dist[v] + 1;
            int child = -1;
            for(; edge < neighbors.size(); ++edge){
                int to = neighbors[edge];
                const int next = right_match[to];
                if(next == -1){
                    while(true){
                        const int previous = left_match[v];
                        left_match[v] = to;
                        right_match[to] = v;
                        if(path.empty()) return true;
                        to = previous;
                        v = path.back().left;
                        path.pop_back();
                    }
                }
                if(dist[next] == next_layer){
                    child = next;
                    break;
                }
            }
            if(child != -1){
                path.push_back({v, edge + 1});
                v = child;
                edge = 0;
            }else{
                dist[v] = -1;
                if(path.empty()) return false;
                v = path.back().left;
                edge = path.back().next_edge;
                path.pop_back();
            }
        }
    }

    BipartiteMatchingResult solve(){
        int result = 0;
        const int limit = std::min(left_size, right_size);
        for(int left = 0; left < left_size && result < limit; ++left){
            if(left_match[left] != -1){
                ++result;
                continue;
            }
            // 長さ 1 の増加路からなる最初のフェーズ。
            for(int right: graph[left]){
                if(right_match[right] != -1) continue;
                left_match[left] = right;
                right_match[right] = left;
                ++result;
                break;
            }
        }
        while(result < limit){
            seed_layers<true>();
            if(free_left_count == 1 || limit - result == 1){
                // 増加路が 1 本あれば十分な場合は、幅優先探索中に確定する。
                if(augment_one()) ++result;
                break;
            }
            if(!build_layers()) break;
            for(std::size_t i = 0; i < free_left_count; ++i){
                if(dfs(queue[i])){
                    result++;
                }
            }
        }
        return {result, left_match, right_match};
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_MATCHING_BIPARTITE_BIPARTITE_MATCHING_HPP_INCLUDED
