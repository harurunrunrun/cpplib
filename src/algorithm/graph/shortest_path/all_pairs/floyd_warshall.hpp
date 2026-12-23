#ifndef CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_ALL_PAIRS_FLOYD_WARSHALL_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_ALL_PAIRS_FLOYD_WARSHALL_HPP_INCLUDED

#include <algorithm>
#include <stdexcept>
#include <vector>

template<class T>
struct FloydWarshallResult{
    std::vector<std::vector<T>> dist;
    std::vector<std::vector<int>> next;
    std::vector<std::vector<char>> reachable;
    std::vector<char> negative;
    bool has_negative_cycle = false;

    std::vector<int> path(int from, int to) const{
        const int n = static_cast<int>(dist.size());
        if(from < 0 || n <= from || to < 0 || n <= to)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (FloydWarshallResult::path).");
        }
        if(next[static_cast<std::size_t>(from)][static_cast<std::size_t>(to)] == -1) return {};
        std::vector<int> result{from};
        for(int step = 0; from != to; step++){
            if(step == n) return {};
            from = next[static_cast<std::size_t>(from)][static_cast<std::size_t>(to)];
            if(from == -1) return {};
            result.push_back(from);
        }
        return result;
    }
};

template<class T>
FloydWarshallResult<T> floyd_warshall(std::vector<std::vector<T>> dist, T inf){
    const int n = static_cast<int>(dist.size());
    for(const auto& row: dist){
        if(static_cast<int>(row.size()) != n)[[unlikely]]{
            throw std::runtime_error("library assertion fault: matrix must be square (floyd_warshall).");
        }
    }

    FloydWarshallResult<T> result;
    result.dist = std::move(dist);
    result.next.assign(static_cast<std::size_t>(n), std::vector<int>(static_cast<std::size_t>(n), -1));
    result.reachable.assign(
        static_cast<std::size_t>(n),
        std::vector<char>(static_cast<std::size_t>(n), 0));
    bool complete = true;
    for(int i = 0; i < n; i++){
        for(int j = 0; j < n; j++){
            if(result.dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] != inf){
                result.next[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] = j;
                result.reachable[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] = 1;
            }else if(i != j){
                complete = false;
            }
        }
        if(T(0) < result.dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)]){
            result.dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)] = T(0);
        }
        result.next[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)] = i;
        result.reachable[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)] = 1;
    }

    const auto relax = [&]<bool CheckReachability>(){
        for(int k = 0; k < n; ++k){
            auto& pivot_dist = result.dist[k];
            const auto& pivot_reachable = result.reachable[k];
            for(int i = 0; i < n; ++i){
                auto& reachable_row = result.reachable[i];
                if constexpr(CheckReachability){
                    if(!reachable_row[k]) continue;
                }
                auto& dist_row = result.dist[i];
                auto& next_row = result.next[i];
                const int first_step = next_row[k];
                for(int j = 0; j < n; ++j){
                    if constexpr(CheckReachability){
                        if(!pivot_reachable[j]) continue;
                    }
                    T candidate = dist_row[k] + pivot_dist[j];
                    if((CheckReachability && !reachable_row[j]) || candidate < dist_row[j]){
                        dist_row[j] = candidate;
                        next_row[j] = first_step;
                        if constexpr(CheckReachability) reachable_row[j] = 1;
                    }
                }
            }
        }
    };
    if(complete) relax.template operator()<false>();
    else relax.template operator()<true>();

    result.negative.assign(static_cast<std::size_t>(n), 0);
    for(int v = 0; v < n; v++){
        if(result.dist[static_cast<std::size_t>(v)][static_cast<std::size_t>(v)] < T(0)){
            result.negative[static_cast<std::size_t>(v)] = 1;
            result.has_negative_cycle = true;
            // A previously marked diagonal means this entire SCC was processed.
            if(result.next[v][v] == -1) continue;
            const auto& targets = result.reachable[v];
            for(int i = 0; i < n; ++i){
                if(!result.reachable[i][v]) continue;
                auto& next_row = result.next[i];
                for(int j = 0; j < n; ++j){
                    if(targets[j]) next_row[j] = -1;
                }
            }
        }
    }
    return result;
}

#endif  // CPPLIB_SRC_ALGORITHM_GRAPH_SHORTEST_PATH_ALL_PAIRS_FLOYD_WARSHALL_HPP_INCLUDED
