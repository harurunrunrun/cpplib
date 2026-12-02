#ifndef CPPLIB_SRC_ALGORITHM_MATCHING_FLOW_DINIC_HPP_INCLUDED
#define CPPLIB_SRC_ALGORITHM_MATCHING_FLOW_DINIC_HPP_INCLUDED

#include <algorithm>
#include <limits>
#include <queue>
#include <stdexcept>
#include <vector>

template<class T>
struct DinicEdge{
    int from;
    int to;
    T cap;
    T flow;
};

template<class T>
struct Dinic{
    int n;
    std::vector<DinicEdge<T>> edges;
    std::vector<std::vector<int>> graph;
    std::vector<int> level;
    std::vector<int> iter;

    explicit Dinic(int n_)
        : n(n_ < 0
            ? throw std::runtime_error(
                "library assertion fault: range violation (Dinic)."
            )
            : n_),
          graph(static_cast<std::size_t>(n)),
          level(static_cast<std::size_t>(n)),
          iter(static_cast<std::size_t>(n)){}

    int add_edge(int from, int to, T cap){
        if(from < 0 || n <= from || to < 0 || n <= to)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (Dinic::add_edge).");
        }
        if(cap < T(0))[[unlikely]]{
            throw std::runtime_error("library assertion fault: negative capacity (Dinic::add_edge).");
        }
        int id = static_cast<int>(edges.size());
        graph[static_cast<std::size_t>(from)].push_back(id);
        edges.push_back({from, to, cap, T(0)});
        graph[static_cast<std::size_t>(to)].push_back(id ^ 1);
        edges.push_back({to, from, T(0), T(0)});
        return id;
    }

private:
    bool build_levels(int s, int t, bool stop_at_sink){
        std::fill(level.begin(), level.end(), -1);
        std::queue<int> que;
        level[static_cast<std::size_t>(s)] = 0;
        que.push(s);
        while(!que.empty()){
            int v = que.front();
            que.pop();
            for(int id: graph[static_cast<std::size_t>(v)]){
                const auto& e = edges[static_cast<std::size_t>(id)];
                if(e.cap - e.flow <= T(0) || level[static_cast<std::size_t>(e.to)] != -1) continue;
                level[static_cast<std::size_t>(e.to)] = level[static_cast<std::size_t>(v)] + 1;
                // All vertices on earlier levels already have labels.
                if(stop_at_sink && e.to == t) return true;
                que.push(e.to);
            }
        }
        return level[static_cast<std::size_t>(t)] != -1;
    }

    template<bool Blocking>
    T send_flow(int v, int t, T limit){
        if(v == t) return limit;
        if constexpr(Blocking){
            if(level[static_cast<std::size_t>(v)] >= level[static_cast<std::size_t>(t)]) return T(0);
        }
        T total = T(0);
        for(int& i = iter[static_cast<std::size_t>(v)]; i < static_cast<int>(graph[static_cast<std::size_t>(v)].size()); i++){
            int id = graph[static_cast<std::size_t>(v)][static_cast<std::size_t>(i)];
            auto& e = edges[static_cast<std::size_t>(id)];
            const T residual = e.cap - e.flow;
            if(residual <= T(0) || level[static_cast<std::size_t>(v)] >= level[static_cast<std::size_t>(e.to)]) continue;
            const T available = Blocking ? limit - total : limit;
            const T pushed = send_flow<Blocking>(e.to, t, std::min(available, residual));
            if(pushed > T(0)){
                e.flow += pushed;
                edges[static_cast<std::size_t>(id ^ 1)].flow -= pushed;
                if constexpr(!Blocking) return pushed;
                total += pushed;
                if(!(total < limit)) return total;
            }
        }
        return total;
    }

public:
    bool bfs(int s, int t){
        return build_levels(s, t, false);
    }

    T dfs(int v, int t, T f){
        return send_flow<false>(v, t, f);
    }

    T max_flow(int s, int t, T flow_limit = std::numeric_limits<T>::max() / 4){
        if(s < 0 || n <= s || t < 0 || n <= t || flow_limit < T(0))[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (Dinic::max_flow).");
        }
        if(s == t) return T(0);
        T flow = T(0);
        while(flow < flow_limit && build_levels(s, t, true)){
            std::fill(iter.begin(), iter.end(), 0);
            flow += send_flow<true>(s, t, flow_limit - flow);
        }
        return flow;
    }

    std::vector<char> min_cut(int s) const{
        if(s < 0 || n <= s)[[unlikely]]{
            throw std::runtime_error("library assertion fault: range violation (Dinic::min_cut).");
        }
        std::vector<char> visited(static_cast<std::size_t>(n), 0);
        std::vector<int> stack{s};
        visited[static_cast<std::size_t>(s)] = 1;
        while(!stack.empty()){
            int v = stack.back();
            stack.pop_back();
            for(int id: graph[static_cast<std::size_t>(v)]){
                const auto& e = edges[static_cast<std::size_t>(id)];
                if(e.cap - e.flow <= T(0) || visited[static_cast<std::size_t>(e.to)]) continue;
                visited[static_cast<std::size_t>(e.to)] = 1;
                stack.push_back(e.to);
            }
        }
        return visited;
    }
};

#endif  // CPPLIB_SRC_ALGORITHM_MATCHING_FLOW_DINIC_HPP_INCLUDED
